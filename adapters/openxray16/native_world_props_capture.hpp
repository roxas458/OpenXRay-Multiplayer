#pragma once
#include "host_agent_source.hpp"
#include "corpse_capture_native.hpp"
#include "PhysicObject.h"
#include "InventoryBox.h"
#include "oxrmp/native_world_props.hpp"
namespace oxrmp::native_world_props {
// Value-only stock source identity. Never serialize a native ID or retain a
// pointer for a later dereference. The net_Destroy hook retires recycled IDs.
struct Birth {
    std::uintptr_t body{},cse{};std::uint64_t cls{},section{},model{};std::uint32_t spawned{};Kind kind{};
    bool operator==(const Birth& b)const{return std::tie(body,cse,cls,section,model,spawned,kind)==std::tie(b.body,b.cse,b.cls,b.section,b.model,b.spawned,b.kind);}
};
struct Slot{Birth birth;std::uint64_t id{};};
struct State{std::uint64_t epoch{},issued{};std::uint32_t world{};std::map<u16,Slot> slots;};
inline State& state(){static State s;return s;}
inline void forget(u16 local)noexcept{state().slots.erase(local);}
inline std::optional<Kind> kind(CGameObject& obj){
    if(smart_cast<CInventoryBox*>(&obj))return Kind::container;
    if(smart_cast<CPhysicObject*>(&obj))return Kind::physical;
    return {};
}
inline std::optional<Birth> prove(const campaign_native::HostAgentSource& s,CGameObject& obj,Kind kind){
    const auto id=obj.ID();if(id==UINT16_MAX||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.H_Parent()||Level().Objects.net_Find(id)!=&obj)return {};
    const auto* cse=dynamic_cast<const CSE_ALifeDynamicObject*>(s.host.ID_to_entity(id));
    if(!cse||cse->m_tClassID!=obj.GetClassId()||
       (kind==Kind::physical?!dynamic_cast<const CSE_ALifeObjectPhysic*>(cse):!dynamic_cast<const CSE_ALifeInventoryBox*>(cse))||
       !campaign_native::host_world_row(cse,&s.local,s.sim.objects().object(id,true),s.graph,id,obj.cNameSect().c_str(),obj.story_id(),Level().name().c_str()))return {};
    if(cse->m_story_id!=INVALID_STORY_ID&&s.sim.story_objects().object(cse->m_story_id,true)!=cse)return {};
    const auto section=section_id(obj.cNameSect().c_str());const auto visual=obj.cNameVisual();
    const auto mesh=model(visual.c_str()?visual.c_str():"");const auto hash=model_id(mesh);
    if(!section||mesh.empty()||!hash)return {};
    return Birth{reinterpret_cast<std::uintptr_t>(&obj),reinterpret_cast<std::uintptr_t>(cse),static_cast<std::uint64_t>(obj.GetClassId()),section,hash,obj.spawn_time(),kind};
}
inline std::optional<corpse_pose::Position> root(const CGameObject& object){
    const auto& p=object.XFORM().c;if(!Level().ObjectSpace.GetBoundingVolume().contains(p)||p.distance_to_sqr(object.Position())>1e-6f)return {};
    const float xyz[]={p.x,p.y,p.z};corpse_pose::Position result{};
    for(unsigned i=0;i<3;++i){if(!std::isfinite(xyz[i])||std::abs(xyz[i])>1000000.f)return {};result[i]=static_cast<std::int32_t>(std::llround(double(xyz[i])*100.));}return result;
}
// Current actual host visual palette, not a local fake door/state animation.
// Read the already-calculated stock bone transforms, with matching native
// renderer matrices. Never step the shell or advance any host animation.
inline std::optional<Row> observe(CGameObject& obj,const Slot& slot,const corpse_pose::Position& expected){
    using namespace corpse_pose;
    if(!obj.getVisible()||!obj.Visual()||root(obj)!=std::optional<Position>(expected))return {};
    auto* visual=obj.Visual();auto* k=visual->dcast_PKinematics();
    // IKinematics is a visual interface, not a CForm: the pinned stock
    // renderer exposes no Owner() here. Prove the same actual visual via
    // its native reverse cast instead of inferring an unrelated owner.
    if(!k||k->dcast_RenderVisual()!=visual||obj.Visual()!=visual)return {};
    Snapshot row;row.id=slot.id;row.model=slot.birth.model;row.rig=native_rig::signature(*k);
    const auto count=k->LL_BoneCount();const auto bone_root=k->LL_GetBoneRoot();
    if(!row.rig||!count||count>max_bones||bone_root>=count)return {};
    row.visible=k->LL_GetBonesVisible();row.bones=static_cast<std::uint8_t>(count);row.root=static_cast<std::uint8_t>(bone_root);
    if(!row.visible||!(row.visible&(UINT64_C(1)<<bone_root))||(count<64&&(row.visible>>count)))return {};
    const auto rotation=native_rig::orientation(obj.XFORM());if(!rotation)return {};
    row.root_cm=expected;row.root_rotation=*rotation;
    for(u16 i=0;i<count;++i)if(row.visible&(UINT64_C(1)<<i)){
        const auto& bone=static_cast<const IKinematics&>(*k).LL_GetTransform(i);
        const auto value=native_rig::capture(bone);if(!value)return {};
        Fmatrix rendered;rendered.mul_43(bone,k->LL_GetData(i).m2b_transform);
        if(!close_matrix(rendered,k->LL_GetTransform_R(i),.001f,.002f))return {};
        row.pose.push_back(*value);
    }
    Row result{slot.birth.kind,std::move(row)};return valid(result)?std::optional<Row>(std::move(result)):std::nullopt;
}
// The scene evidence is local and bounded. Rank cheap roots for the exact
// current guest bodies first, then read the genuine palette only for their
// nearby union. Unsupported, missing or hidden render sources are omitted;
// no substitute mesh or gameplay authority is derived from the visual lane.
inline std::optional<Rows> collect(CActor& actor,std::uint64_t epoch,std::uint32_t world,const std::vector<corpse_pose::Position>& interests){
    auto& owner=state();if(owner.epoch!=epoch||owner.world!=world)owner=State{epoch,0,world,{}};
    if(!epoch||!world||interests.empty()||interests.size()>bootstrap::max_guests)return {};
    const auto source=campaign_native::HostAgentSource::bind(actor);if(!source)return {};
    auto& objects=Level().Objects;const auto count=objects.o_count();if(count>8192)return {};
    struct Candidate{u16 local;Slot slot;corpse_pose::Position cm;};
    std::map<u16,Slot> next;std::vector<Candidate> candidates;auto issued=owner.issued;
    for(u32 n=0;n<count;++n){
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(n));if(!obj||obj->getDestroy())continue;
        const auto k=kind(*obj);if(!k)continue;
        const auto birth=prove(*source,*obj,*k);if(!birth)continue;
        const auto local=obj->ID();const auto prior=owner.slots.find(local);
        std::uint64_t id{};if(prior!=owner.slots.end()&&prior->second.birth==*birth)id=prior->second.id;
        else{if(issued==UINT64_MAX)return {};id=++issued;}
        const Slot slot{*birth,id};if(!next.emplace(local,slot).second)return {};
        if(!obj->getVisible()||!obj->Visual()||!obj->Visual()->dcast_PKinematics())continue;
        if(const auto cm=root(*obj))candidates.push_back({local,slot,*cm});
    }
    std::set<std::uint64_t> selected;
    constexpr std::size_t per_guest=16;static_assert(per_guest*bootstrap::max_guests<=max_source_rows,"bounded native prop union");
    for(const auto& center:interests){if(!corpse_pose::valid_position(center))return {};
        std::vector<std::pair<double,std::uint64_t>> ranked;
        for(const auto& row:candidates){const auto d=corpse_pose::distance_cm2(center,row.cm);if(d<=16000.*16000.)ranked.emplace_back(d,row.slot.id);}
        std::sort(ranked.begin(),ranked.end());if(ranked.size()>per_guest)ranked.resize(per_guest);
        for(const auto& row:ranked)selected.insert(row.second);
    }
    Rows result;result.reserve(selected.size());
    for(const auto& candidate:candidates)if(selected.count(candidate.slot.id)){
        auto* obj=smart_cast<CGameObject*>(objects.net_Find(candidate.local));if(!obj)continue;
        const auto actual=prove(*source,*obj,candidate.slot.birth.kind);if(!actual||!(*actual==candidate.slot.birth))continue;
        if(auto row=observe(*obj,candidate.slot,candidate.cm))result.push_back(std::move(*row));
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.pose.id<b.pose.id;});
    if(!valid(result))return {};owner.issued=issued;owner.slots=std::move(next);return result;
}
}

#pragma once
#include "host_agent_source.hpp"
#include "corpse_capture_native.hpp"
#include "PhysicObject.h"
#include "InventoryBox.h"
#include "Artefact.h"
#include "Weapon.h"
#include "StalkerOutfit.h"
#include "SimpleDetector.h"
#include "object_factory.h"
#include "HairsZone.h"
#include "AmebaZone.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "managed_jacket_recipe.hpp"
#include "managed_echo_recipe.hpp"
#include "ground_loot_hooks.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "oxrmp/native_world_props.hpp"
namespace oxrmp::native_world_props {
// SourceKind is owner-local. Artefacts, exact loose jackets and Echo detectors,
// and ordinary stock visual anomalies reuse the physical visual wire row;
// it never grants new interaction, native collision or scripted action.
enum class SourceKind {physical,container,artefact,jacket,echo,visual_zone,loose_weapon,retail_jacket,retail_echo};
inline Kind wire_kind(SourceKind kind)noexcept{return kind==SourceKind::container?Kind::container:Kind::physical;}
// Value-only stock source identity. Never serialize a native ID or retain a
// pointer for a later dereference. The net_Destroy hook retires recycled IDs.
struct Birth {
    std::uintptr_t body{},cse{};std::uint64_t cls{},section{},model{};std::uint32_t spawned{};SourceKind kind{};
    bool operator==(const Birth& b)const{return std::tie(body,cse,cls,section,model,spawned,kind)==std::tie(b.body,b.cse,b.cls,b.section,b.model,b.spawned,b.kind);}
};
struct Slot{Birth birth;std::uint64_t id{};};
struct State{std::uint64_t epoch{},issued{};std::uint32_t world{};std::map<u16,Slot> slots;};
inline State& state(){static State s;return s;}
inline void forget(u16 local)noexcept{state().slots.erase(local);}
// Actual pinned stock world artefact factory classes, including the native
// SCRPTART alias. CTA is a different multiplayer artifact lifecycle. This
// is read-only presentation, not permission for any script-side mutation.
inline bool artefact_class(CLASS_ID cls)noexcept{
    switch(cls){
    case CLSID_AF_MERCURY_BALL:case CLSID_AF_BLACKDROPS:case CLSID_AF_NEEDLES:case CLSID_AF_BAST:
    case CLSID_AF_BLACK_GRAVI:case CLSID_AF_DUMMY:case CLSID_AF_ZUDA:case CLSID_AF_THORN:
    case CLSID_AF_FADED_BALL:case CLSID_AF_ELECTRIC_BALL:case CLSID_AF_RUSTY_HAIR:case CLSID_AF_GALANTINE:
    case CLSID_AF_GRAVI:case CLSID_ARTEFACT:case xray::make_clsid("SCRPTART"):return true;
    default:return false;
    }
}
inline bool jacket_section(CGameObject& obj){
    const auto section=obj.cNameSect();return obj.GetClassId()==CLSID_EQUIPMENT_STALKER&&section.c_str()&&
        (!std::strcmp(section.c_str(),managed_supply::jacket_recipe::section)||!std::strcmp(section.c_str(),managed_supply::jacket_recipe::sunrise_section));
}
inline bool echo_section(CGameObject& obj){
    const auto section=obj.cNameSect();return obj.GetClassId()==CLSID_DETECTOR_SIMPLE&&section.c_str()&&
        !std::strcmp(section.c_str(),managed_supply::echo_recipe::section);
}
// The pinned factory binds CHairsZone and CAmebaZone (including the
// scripted server aliases) to CSE_ALifeZoneVisual. These are actual
// native CVisualZone animated meshes; other anomalies may have only a
// CForm/particles and must not invent a model from their section name.
inline bool world_visual_zone(CGameObject& obj){
    auto* zone=obj.cast_custom_zone();
    if(!zone||static_cast<CGameObject*>(zone)!=&obj||!zone->GetCForm()||obj.H_Parent())return false;
    switch(obj.GetClassId()){
    case CLSID_Z_BFUZZ:case CLSID_Z_RUSTYH:case xray::make_clsid("ZS_BFUZZ"):
        return dynamic_cast<CHairsZone*>(zone)!=nullptr;
    case CLSID_Z_AMEBA:case xray::make_clsid("ZS_AMEBA"):
        return dynamic_cast<CAmebaZone*>(zone)!=nullptr;
    default:return false;
    }
}
// Loose stock firearms use their actual CWeapon model and registered CSE.
// This is read-only visual evidence, not an item transfer or shot capability.
inline bool weapon_object(CGameObject& obj){
    const auto* weapon=obj.cast_weapon();const auto* item=obj.cast_inventory_item();
    return weapon&&static_cast<const CGameObject*>(weapon)==&obj&&item==static_cast<const CInventoryItem*>(weapon)&&&item->object()==&obj;
}
inline bool loose_weapon_source(CGameObject& obj){
    if(!weapon_object(obj)||obj.H_Parent()||obj.object_removed()||!obj.getReady()||obj.getDestroy()||
       !obj.getEnabled()||!obj.getVisible()||!obj.Visual())return false;
    const auto* item=obj.cast_inventory_item();return item&&!item->m_pInventory;
}
// Source-only original CoP script aliases. Distinct from the current
// direct-class public pickup predicates: these may only supply an existing
// visible native mesh, never promote/copy/transfer the scripted CSE.
inline std::optional<SourceKind> retail_gear_object(CGameObject& obj){
    const auto section=obj.cNameSect();if(!section.c_str())return {};
    if(obj.GetClassId()==xray::make_clsid("E_STLK  ")&&(!std::strcmp(section.c_str(),managed_supply::jacket_recipe::section)||!std::strcmp(section.c_str(),managed_supply::jacket_recipe::sunrise_section))&&
       dynamic_cast<CStalkerOutfit*>(&obj))return SourceKind::retail_jacket;
    if(obj.GetClassId()==xray::make_clsid("DET_SIMP")&&!std::strcmp(section.c_str(),managed_supply::echo_recipe::section)&&
       dynamic_cast<CSimpleDetector*>(&obj))return SourceKind::retail_echo;
    return {};
}
inline bool retail_gear_source(CGameObject& obj,SourceKind kind){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    if(retail_gear_object(obj)!=kind||!g_object_factory||!pSettings||!pSettings->section_exist(obj.cNameSect().c_str())||
       !pSettings->line_exist(obj.cNameSect().c_str(),"class")||pSettings->r_clsid(obj.cNameSect().c_str(),"class")!=obj.GetClassId()||
       obj.H_Parent()||obj.object_removed()||!obj.getReady()||obj.getDestroy()||!obj.getEnabled()||!obj.getVisible()||!obj.Visual())return false;
    const auto* item=obj.cast_inventory_item();if(!item||&item->object()!=&obj||item->m_pInventory)return false;
    if(kind==SourceKind::retail_jacket)return g_object_factory->OXRMP_MatchesScriptPair(obj.GetClassId(),"CStalkerOutfit","se_item.se_outfit","equ_stalker_s");
    if(kind==SourceKind::retail_echo)return g_object_factory->OXRMP_MatchesScriptPair(obj.GetClassId(),"CSimpleDetector","se_item.se_detector","detector_simple_s");
#endif
    return false;
}
inline std::optional<SourceKind> source_kind(CGameObject& obj){
    if(jacket_section(obj))return SourceKind::jacket;
    if(echo_section(obj))return SourceKind::echo;
    if(const auto gear=retail_gear_object(obj))return retail_gear_source(obj,*gear)?gear:std::nullopt;
    if(obj.cast_artefact())return artefact_class(obj.GetClassId())?std::optional<SourceKind>{SourceKind::artefact}:std::nullopt;
    if(obj.cast_custom_zone())return world_visual_zone(obj)?std::optional<SourceKind>{SourceKind::visual_zone}:std::nullopt;
    if(obj.cast_weapon())return loose_weapon_source(obj)?std::optional<SourceKind>{SourceKind::loose_weapon}:std::nullopt;
    if(smart_cast<CInventoryBox*>(&obj))return SourceKind::container;
    if(smart_cast<CPhysicObject*>(&obj))return SourceKind::physical;
    return {};
}
inline bool world_artefact(CGameObject& obj){
    auto* artifact=obj.cast_artefact();auto* item=obj.cast_inventory_item();
    return artifact&&static_cast<CGameObject*>(artifact)==&obj&&item==static_cast<CInventoryItem*>(artifact)&&
        &item->object()==&obj&&!obj.H_Parent()&&!item->m_pInventory&&artefact_class(obj.GetClassId());
}
inline bool visual_current(CGameObject& obj,SourceKind kind){
    // SArtefactDetectorsSupport::SetVisible writes this real stock flag.
    // CArtefact::IsHidden refers to HUD animation and is NOT its actual
    // unparented world visibility. No computation from detector rank/range,
    // no SwitchVisibility, no fake reveal or private guest target here.
    if(kind==SourceKind::jacket){
        auto* item=obj.cast_inventory_item();return jacket_section(obj)&&item&&&item->object()==&obj&&
            !obj.H_Parent()&&!item->m_pInventory&&!obj.object_removed()&&obj.getReady()&&!obj.getDestroy()&&obj.getEnabled()&&obj.getVisible()&&obj.Visual();
    }
    if(kind==SourceKind::echo){
        auto* item=obj.cast_inventory_item();return echo_section(obj)&&item&&&item->object()==&obj&&
            !obj.H_Parent()&&!item->m_pInventory&&!obj.object_removed()&&obj.getReady()&&!obj.getDestroy()&&obj.getEnabled()&&obj.getVisible()&&obj.Visual();
    }
    if(kind==SourceKind::loose_weapon)return loose_weapon_source(obj);
    if(kind==SourceKind::retail_jacket||kind==SourceKind::retail_echo)return retail_gear_source(obj,kind);
    if(kind==SourceKind::visual_zone){
        auto* visual=obj.Visual();auto* animated=visual?visual->dcast_PKinematicsAnimated():nullptr;
        // Actual native visibility and animated visual only. Zone phase is
        // deliberately NOT a mesh-visibility or animation-cycle substitute.
        return world_visual_zone(obj)&&obj.getVisible()&&animated&&animated->dcast_RenderVisual()==visual&&
            animated->dcast_PKinematics()==visual->dcast_PKinematics();
    }
    return obj.getVisible()&&obj.Visual()&&(kind!=SourceKind::artefact||world_artefact(obj));
}
inline std::optional<Birth> prove(const campaign_native::HostAgentSource& s,CGameObject& obj,SourceKind kind){
    const auto id=obj.ID();if(id==UINT16_MAX||!obj.Local()||!obj.is_spawned()||!obj.getReady()||obj.getDestroy()||obj.H_Parent()||Level().Objects.net_Find(id)!=&obj||source_kind(obj)!=kind)return {};
    const auto* cse=dynamic_cast<const CSE_ALifeDynamicObject*>(s.host.ID_to_entity(id));
    if(!cse||cse->m_tClassID!=obj.GetClassId()||
       !campaign_native::host_world_row(cse,&s.local,s.sim.objects().object(id,true),s.graph,id,obj.cNameSect().c_str(),obj.story_id(),Level().name().c_str()))return {};
    if(cse->m_story_id!=INVALID_STORY_ID&&s.sim.story_objects().object(cse->m_story_id,true)!=cse)return {};
    const auto* artifact=kind==SourceKind::artefact?dynamic_cast<const CSE_ALifeItemArtefact*>(cse):nullptr;
    const auto* weapon=kind==SourceKind::loose_weapon?dynamic_cast<const CSE_ALifeItemWeapon*>(cse):nullptr;
    const auto* retail_jacket=kind==SourceKind::retail_jacket?dynamic_cast<const CSE_ALifeItemCustomOutfit*>(cse):nullptr;
    const auto* retail_echo=kind==SourceKind::retail_echo?dynamic_cast<const CSE_ALifeItemDetector*>(cse):nullptr;
    const auto* visual_zone=kind==SourceKind::visual_zone?dynamic_cast<const CSE_ALifeZoneVisual*>(cse):nullptr;
    if(kind==SourceKind::jacket){
        // Full existing stock pickup predicate, including exact CStalkerOutfit
        // and CSE type, pristine weight/protection/condition and installed model.
        // No public row while parented, private, stale, scripted or removed.
        if(!visual_current(obj,kind)||!ground_native::visible_jacket(obj,*cse))return {};
    }else if(kind==SourceKind::echo){
        // Read actual original ordinary visible off detector only. No
        // detector scanning, signal, activation or revealed artefact row.
        if(!visual_current(obj,kind)||!ground_native::visible_echo(obj,*cse))return {};
    }else if(kind==SourceKind::visual_zone){
        // Unlike transient visual objects, this lane requires actual online
        // original A-Life zone custody and the matching registered world row.
        if(!visual_zone||!world_visual_zone(obj)||!cse->m_bALifeControl||!cse->m_bOnline||
           cse->ID_Phantom!=UINT16_MAX||s.sim.objects().object(id,true)!=cse)return {};
    }else if(kind==SourceKind::loose_weapon){
        if(!weapon||!loose_weapon_source(obj)||!cse->m_bALifeControl||!cse->m_bOnline||
           cse->ID_Phantom!=UINT16_MAX||s.sim.objects().object(id,true)!=cse)return {};
    }else if(kind==SourceKind::retail_jacket||kind==SourceKind::retail_echo){
        if((kind==SourceKind::retail_jacket?!retail_jacket:!retail_echo)||!retail_gear_source(obj,kind)||
           !cse->m_bALifeControl||!cse->m_bOnline||cse->ID_Phantom!=UINT16_MAX||s.sim.objects().object(id,true)!=cse)return {};
    }else if(kind==SourceKind::artefact?(!artifact||!world_artefact(obj)):
       (kind==SourceKind::physical?!dynamic_cast<const CSE_ALifeObjectPhysic*>(cse):!dynamic_cast<const CSE_ALifeInventoryBox*>(cse)))return {};
    const auto sect=obj.cNameSect();const auto* name=sect.c_str();if(!name||!*name)return {};
    const auto section=section_id(name);const auto visual=obj.cNameVisual();
    const auto mesh=model(visual.c_str()?visual.c_str():"");const auto hash=model_id(mesh);
    if(!section||mesh.empty()||!hash)return {};
    if(retail_jacket||retail_echo){
        const auto* stock=retail_jacket?retail_jacket->get_visual():retail_echo->get_visual();
        if(!stock||model(stock)!=mesh||!pSettings||!pSettings->section_exist(name)||!pSettings->line_exist(name,"visual")||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
        const auto* installed=pSettings->r_string(name,"visual");
        string_path file;if(!installed||model(installed)!=mesh||!FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str()))return {};
    }
    if(weapon){
        // Match actual mounted original model with the real world CSE and
        // current visible CWeapon. Unknown/modded replacement visuals are
        // withheld; the wire still carries only the existing physical palette.
        const auto* stock=weapon->get_visual();
        if(!stock||model(stock)!=mesh||!pSettings||!pSettings->section_exist(name)||!pSettings->line_exist(name,"visual")||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
        const auto* installed=pSettings->r_string(name,"visual");
        string_path file;if(!installed||model(installed)!=mesh||!FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str()))return {};
    }
    if(artifact){
        // Independent source checks: the actual stock artefact world model,
        // canonical server visual and this installation's section agree.
        // No guessed icon, remote model string or arbitrary substitute.
        const auto* stock=artifact->get_visual();
        if(!stock||model(stock)!=mesh||!pSettings||!pSettings->section_exist(name)||!pSettings->line_exist(name,"visual")||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
        const auto* installed=pSettings->r_string(name,"visual");
        string_path file;if(!installed||model(installed)!=mesh||!FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str()))return {};
    }
    if(visual_zone){
        // CVisualZone::net_Spawn binds exactly these stock CSE model and
        // startup/attack cycles. The actual current palette is sampled by
        // observe(), never reconstructed by running either animation here.
        const auto* stock=visual_zone->get_visual();auto* actual=obj.Visual();
        auto* animated=actual?actual->dcast_PKinematicsAnimated():nullptr;
        if(!stock||model(stock)!=mesh||!animated||animated->dcast_RenderVisual()!=actual||
           animated->dcast_PKinematics()!=actual->dcast_PKinematics()||
           !visual_zone->startup_animation.size()||!visual_zone->attack_animation.size()||
           !animated->ID_Cycle_Safe(visual_zone->startup_animation).valid()||
           !animated->ID_Cycle_Safe(visual_zone->attack_animation).valid()||
           !pSettings||!pSettings->section_exist(name)||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
        // The serialized stock CSE can deliberately override its LTX visual.
        // Match that actual value and installed original mesh, not a guessed
        // default section texture or a peer-supplied path.
        string_path file;if(!FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str()))return {};
    }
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
    if(!visual_current(obj,slot.birth.kind)||root(obj)!=std::optional<Position>(expected))return {};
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
    // A real visibility withdrawal must not leave the previous mesh in
    // the new complete observation, even if the cached rig still exists.
    if(!visual_current(obj,slot.birth.kind)||obj.Visual()!=visual||root(obj)!=std::optional<Position>(expected))return {};
    Row result{wire_kind(slot.birth.kind),std::move(row)};return valid(result)?std::optional<Row>(std::move(result)):std::nullopt;
}
// A native passive gear promotion may acknowledge only an actual public stock
// renderer row. Admit its real placement ID in the same canonical source
// state used by collect; do not manufacture a six-supply ground token or
// a synthetic skeletal palette. This creates no gameplay object or packet.
inline bool confirm_loose_gear(CActor& actor,CGameObject& obj,const CSE_Abstract& expected,std::uint64_t epoch,std::uint32_t world,SourceKind kind){
    if(!epoch||!world||(kind!=SourceKind::jacket&&kind!=SourceKind::echo&&kind!=SourceKind::retail_jacket&&kind!=SourceKind::retail_echo))return false;
    const auto source=campaign_native::HostAgentSource::bind(actor);if(!source||source->host.ID_to_entity(obj.ID())!=&expected)return false;
    const auto birth=prove(*source,obj,kind);const auto cm=root(obj);if(!birth||!cm)return false;
    auto& owner=state();if(owner.epoch!=epoch||owner.world!=world)owner=State{epoch,0,world,{}};
    const auto prior=owner.slots.find(obj.ID());const bool same=prior!=owner.slots.end()&&prior->second.birth==*birth;
    if(!same&&owner.issued==UINT64_MAX)return false;
    const Slot slot{*birth,same?prior->second.id:owner.issued+1};
    const auto row=observe(obj,slot,*cm);if(!row||row->kind!=Kind::physical)return false;
    owner.slots.insert_or_assign(obj.ID(),slot);if(!same)owner.issued=slot.id;return true;
}
inline bool confirm_loose_jacket(CActor& actor,CGameObject& obj,const CSE_Abstract& expected,std::uint64_t epoch,std::uint32_t world){
    return confirm_loose_gear(actor,obj,expected,epoch,world,SourceKind::jacket);
}
inline bool confirm_loose_echo(CActor& actor,CGameObject& obj,const CSE_Abstract& expected,std::uint64_t epoch,std::uint32_t world){
    return confirm_loose_gear(actor,obj,expected,epoch,world,SourceKind::echo);
}
// The scene evidence is local and bounded. Rank cheap roots for the exact
// current guest bodies first, then read the genuine palette only for their
// nearby union. Unsupported, missing or hidden render sources are omitted;
// no substitute mesh or gameplay authority is derived from the visual lane.
inline std::optional<Rows> collect(CActor& actor,std::uint64_t epoch,std::uint32_t world,const std::vector<corpse_pose::Position>& interests,VisibleIds& visible,bool artifact_and_echo=false){
    visible.clear();
    auto& owner=state();if(owner.epoch!=epoch||owner.world!=world)owner=State{epoch,0,world,{}};
    if(!epoch||!world||interests.empty()||interests.size()>bootstrap::max_guests)return {};
    const auto source=campaign_native::HostAgentSource::bind(actor);if(!source)return {};
    auto& objects=Level().Objects;const auto count=objects.o_count();if(count>max_visible_ids)return {};
    struct Candidate{u16 local;Slot slot;corpse_pose::Position cm;};
    std::map<u16,Slot> next;std::vector<Candidate> candidates;auto issued=owner.issued;
    for(u32 n=0;n<count;++n){
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(n));if(!obj||obj->getDestroy())continue;
        const auto k=source_kind(*obj);if(!k)continue;
        const auto local=obj->ID();const auto prior=owner.slots.find(local);
        // Do not allocate an ID or sample coordinates for an unseen hidden
        // artefact. A previously observed exact birth can retain only its
        // private slot while hidden; there is no outgoing hidden row.
        if(*k==SourceKind::artefact&&!visual_current(*obj,*k)&&prior==owner.slots.end())continue;
        const auto birth=prove(*source,*obj,*k);if(!birth)continue;
        const bool same=prior!=owner.slots.end()&&prior->second.birth==*birth;
        const auto admission=source_admission(*k==SourceKind::artefact,visual_current(*obj,*k),same);
        if(admission==SlotAdmission::withhold)continue;
        std::uint64_t id{};if(admission==SlotAdmission::retain)id=prior->second.id;
        else{if(issued==UINT64_MAX)return {};id=++issued;}
        const Slot slot{*birth,id};if(!next.emplace(local,slot).second)return {};
        // Include actual visible loose stock Echo meshes in the same
        // narrow discovery scene. The private detector's slot and hidden
        // artifact policy are unchanged. Neither mesh grants pickup.
        if(artifact_and_echo&&*k!=SourceKind::artefact&&*k!=SourceKind::echo&&*k!=SourceKind::retail_echo&&
           *k!=SourceKind::jacket&&*k!=SourceKind::retail_jacket)continue;
        if(!visual_current(*obj,*k)||!obj->Visual()->dcast_PKinematics())continue;
        if(const auto cm=root(*obj))candidates.push_back({local,slot,*cm});
    }
    std::set<std::uint64_t> selected;
    constexpr std::size_t per_guest=16;static_assert(per_guest*bootstrap::max_guests<=max_source_rows,"bounded native prop union");
    for(const auto& center:interests){if(!corpse_pose::valid_position(center))return {};
        std::vector<std::pair<double,std::uint64_t>> ranked;
        for(const auto& row:candidates){const auto d=corpse_pose::distance_cm2(center,row.cm);if(d<=16000.*16000.)ranked.emplace_back(d,row.slot.id);}
        keep_nearest(ranked,per_guest,[](const auto& a,const auto& b){return a<b;});
        for(const auto& row:ranked)selected.insert(row.second);
    }
    Rows result;result.reserve(selected.size());VisibleIds present;present.reserve(candidates.size());
    for(const auto& candidate:candidates){
        // Every cheap root above already proved actual visible stock birth.
        // Only selected candidates read the more expensive bone palette.
        // Losing rank does not mean that previously visible birth vanished.
        if(!selected.count(candidate.slot.id)){present.push_back(candidate.slot.id);continue;}
        auto* obj=smart_cast<CGameObject*>(objects.net_Find(candidate.local));if(!obj)continue;
        const auto actual=prove(*source,*obj,candidate.slot.birth.kind);if(!actual||!(*actual==candidate.slot.birth))continue;
        if(auto row=observe(*obj,candidate.slot,candidate.cm)){present.push_back(candidate.slot.id);result.push_back(std::move(*row));}
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.pose.id<b.pose.id;});
    std::sort(present.begin(),present.end());
    if(!valid(result)||!valid_visible_ids(present,result))return {};
    visible=std::move(present);owner.issued=issued;owner.slots=std::move(next);return result;
}
}

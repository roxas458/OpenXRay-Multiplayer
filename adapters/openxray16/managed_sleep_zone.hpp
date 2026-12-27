#pragma once
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/observer_control.hpp"
#include "managed_scripted_emission.hpp"
#include "managed_zone_geometry.hpp"
#include <array>
#include <cstring>
#include <optional>
#include <string_view>
#include <vector>

#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "checkpoint_hooks.hpp"
#include "party_rollback_hooks.hpp"
#include "private_route_hooks.hpp"
#include "space_restrictor.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrEngine/xr_collide_form.h"
#include "alife_graph_registry.h"
#include "actor_defs.h"
#include <typeinfo>
#endif

namespace oxrmp::managed_sleep_zone {
namespace geo=managed_zone_geometry;
// Names from the original CoP sleep effect (owner-provided source audit).
// Match the installed live stock restrictor NAME, not a section/near radius
// or a remotely supplied arbitrary ID. Do not fetch/package retail scripts.
inline constexpr std::array<std::string_view,4> names{
    "zat_a2_sr_sleep","jup_a6_sr_sleep","pri_a16_sr_sleep","actor_surge_hide_2"};
inline std::optional<std::uint8_t> name_index(std::string_view name)noexcept{
    for(std::uint8_t i=0;i<names.size();++i)if(names[i]==name)return i;
    return {};
}
struct Restrictor {
    std::uint16_t id{},spawn{};std::uint32_t spawned{};std::uint8_t name{};
    std::uint64_t factory{},revision{};std::uintptr_t object{},entity{};
    geo::Geometry shape{};
    bool same(const Restrictor& b)const noexcept{
        return id==b.id&&spawn==b.spawn&&spawned==b.spawned&&name==b.name&&factory==b.factory&&revision==b.revision&&
            object==b.object&&entity==b.entity&&shape==b.shape;
    }
};
struct Membership {
    observer_control::Lease lease;
    native_guest_actor::Observation guest;
    std::uint64_t step{};
    managed_scripted_emission::World world;
    Restrictor zone;
    // The genuine solved step may advance while consent is pending. Recheck
    // all actual geometry/condition gates at each stage; require same exact
    // world, participant and restrictor lifetime, not a stale pose.
    bool same_scope(const Membership& b)const noexcept{
        return lease.same_lifetime(b.lease)&&native_guest_actor::same_identity(guest,b.guest)&&world==b.world&&zone.same(b.zone);
    }
};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace detail {
struct Watch {std::uint16_t id{UINT16_MAX};std::uint64_t revision{};};
inline std::array<Watch,names.size()> watches{};
inline std::uint64_t issued{};
inline bool watch(Restrictor& zone)noexcept{
    if(zone.name>=watches.size()||zone.id==UINT16_MAX)return false;
    auto& w=watches[zone.name];
    if(!w.revision||w.id!=zone.id){if(issued==UINT64_MAX)return false;w={zone.id,++issued};}
    zone.revision=w.revision;return true;
}
inline bool watched(const Restrictor& zone)noexcept{
    return zone.name<watches.size()&&zone.revision&&watches[zone.name].id==zone.id&&watches[zone.name].revision==zone.revision;
}
inline bool stock_class(CLASS_ID cls)noexcept{
    return cls==CLSID_SPACE_RESTRICTOR||cls==xray::make_clsid("SPC_RS_S");
}
inline geo::Matrix matrix_value(const Fmatrix& m)noexcept{
    return {m._11,m._12,m._13,m._14,m._21,m._22,m._23,m._24,m._31,m._32,m._33,m._34,m._41,m._42,m._43,m._44};
}
inline geo::Sphere sphere_value(const Fsphere& s)noexcept{return {s.P.x,s.P.y,s.P.z,s.R};}
inline std::optional<geo::Geometry> geometry(CSpaceRestrictor& target,const CSE_ALifeSpaceRestrictor& cse){
    auto* form=dynamic_cast<CCF_Shape*>(target.GetCForm());
    if(!form||form->Owner()!=&target||form->Shapes().empty()||form->Shapes().size()>geo::max_parts||
       form->Shapes().size()!=cse.shapes.size())return {};
    geo::Geometry out;out.world=matrix_value(target.XFORM());out.bounds=sphere_value(form->getSphere());
    out.radius=target.Radius();out.count=static_cast<std::uint8_t>(form->Shapes().size());
    for(std::size_t n=0;n<out.count;++n){
        const auto& local=form->Shapes()[n];const auto& canonical=cse.shapes[n];
        if(local.type!=canonical.type)return {};
        std::optional<geo::Part> a,b;
        switch(local.type){
        case CShapeData::cfSphere:a=geo::sphere(sphere_value(local.data.sphere));b=geo::sphere(sphere_value(canonical.data.sphere));break;
        case CShapeData::cfBox:a=geo::box(matrix_value(local.data.box));b=geo::box(matrix_value(canonical.data.box));break;
        default:return {};
        }
        if(!a||!b||!(*a==*b))return {};
        out.parts[n]=*a;
    }
    return geo::valid(out)?std::optional<geo::Geometry>(out):std::nullopt;
}
inline std::optional<Restrictor> prove(const campaign_native::HostAgentSource& source,CSpaceRestrictor& target,std::uint8_t index){
    const auto name=target.cName();const auto section=target.cNameSect();const auto cls=target.GetClassId();
    // Original CSpaceRestrictor sets Enabled/Visible false intentionally.
    // These are actual named shapes, not render models or arbitrary zones.
    if(index>=names.size()||!name.c_str()||names[index]!=name.c_str()||!section.c_str()||!stock_class(cls)||
       typeid(target)!=typeid(CSpaceRestrictor)||target.ID()==UINT16_MAX||target.H_Parent()||!target.Local()||!target.is_spawned()||
       !target.getReady()||target.getDestroy()||Level().Objects.net_Find(target.ID())!=&target)return {};
    const auto* cse=dynamic_cast<const CSE_ALifeSpaceRestrictor*>(source.host.ID_to_entity(target.ID()));
    if(!cse||typeid(*cse)!=typeid(CSE_ALifeSpaceRestrictor)||cse->m_tClassID!=cls||cse->ID_Phantom!=UINT16_MAX||
       cse->m_tSpawnID==ALife::_SPAWN_ID(-1)||!cse->m_bALifeControl||!cse->name_replace()||names[index]!=cse->name_replace()||
       cse->m_space_restrictor_type!=target.m_space_restrictor_type||
       !campaign_native::host_world_row(cse,&source.local,source.sim.objects().object(target.ID(),true),source.graph,
           target.ID(),section.c_str(),target.story_id(),Level().name().c_str())||
       (cse->m_story_id!=INVALID_STORY_ID&&source.sim.story_objects().object(cse->m_story_id,true)!=cse))return {};
    const auto shape=geometry(target,*cse);if(!shape)return {};
    return Restrictor{target.ID(),static_cast<std::uint16_t>(cse->m_tSpawnID),target.spawn_time(),index,cls,0,
        reinterpret_cast<std::uintptr_t>(&target),reinterpret_cast<std::uintptr_t>(cse),*shape};
}
inline bool same_position(const Fvector& a,const Fvector& b)noexcept{return _valid(a)&&_valid(b)&&a.x==b.x&&a.y==b.y&&a.z==b.z;}
inline bool stationary(const Fvector& v)noexcept{return _valid(v)&&v.square_magnitude()<.04f;}
inline bool idle_story(CActor& actor){
    if(!actor.g_Alive()||actor.getDestroy()||!actor.getReady()||actor.H_Parent()||
       (actor.MovingState()&(mcAnyMove|mcCrouch|mcJump|mcFall|mcLanding|mcLanding2|mcClimb|mcSprint)))return false;
    auto* support=actor.character_physics_support();
    auto* move=support?support->movement():nullptr;auto* body=move?move->PHCharacter():nullptr;
    if(!body||body->PhysicsRefObject()!=&actor||!body->CastActorCharacter()||!body->b_exist||!body->get_body()||
       body->IsFreezed()||move->BoxID()!=0||body->JumpState()||body->CheckInvironment()!=peOnGround)return false;
    Fvector velocity{};body->GetVelocity(velocity);return stationary(velocity);
}
inline bool inside(CSpaceRestrictor& zone,const Fvector& p){
    if(!_valid(p))return false;
    Fsphere sphere;sphere.P=p;sphere.R=EPS_L;
    return zone.inside(sphere); // exact stock CScriptGameObject::inside(position) geometry
}
inline bool same_solved_position(const Fvector& p,const native_guest_actor::Observation& pose)noexcept{
    if(!_valid(p)||std::abs(p.x)>100000.f||std::abs(p.y)>100000.f||std::abs(p.z)>100000.f)return false;
    // Exactly HostController::observe's native float-to-centimetre conversion.
    return pose.body.position==std::array<std::int32_t,3>{std::int32_t(std::lround(p.x*100.f)),
        std::int32_t(std::lround(p.y*100.f)),std::int32_t(std::lround(p.z*100.f))};
}
inline std::optional<managed_scripted_emission::World> world()noexcept{
    // Do NOT consume the general sleep action fence here: this read-only
    // membership proof is needed during the very same consent/camera phase.
    // The coordinator independently checks all other transaction/write gates.
    if(!native::is_host()||!native::shared_campaign()||!native::session_ready()||!g_pGameLevel||!g_pGamePersistent||
       !Level().Server||!Level().bReady||!g_actor||g_actor->ID()!=0||Level().Objects.net_Find(0)!=g_actor||
       Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||Device.Paused()||g_bRendering||
       native::ordinary_host_pending()||checkpoints::travel_active()||party_rollback::recovery_required())return {};
    managed_scripted_emission::World out{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
        private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial()};
    return out.valid()?std::optional<managed_scripted_emission::World>(out):std::nullopt;
}
}
#endif
// Actual stock destruction notification is called on the same game owner as
// the existing campaign_destroyed census. No pointer is retained or touched.
inline void stock_destroyed(std::uint16_t id)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    for(auto& row:detail::watches)if(row.id==id)row={};
#else
    (void)id;
#endif
}
inline std::optional<std::vector<Membership>> current()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        std::vector<Membership> result;result.reserve(bootstrap::max_managed_guests);
        std::size_t visited=0;
        // Complete current native cohort, not a local first guest. The
        // actual solved owner, zone and host position are independently
        // verified for EACH member and must identify one common shape.
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            ++visited;
            const auto scope=detail::world();if(!scope||!lease.alive()||lease.session()!=scope->epoch||lease.world()!=scope->generation||
               !native_guest_actor::valid(pose)||pose.world!=scope->generation||guest.ID()!=pose.id||entity.ID!=pose.id||
               &guest==g_actor||guest.getDestroy()||!guest.g_Alive()||!entity.g_Alive()||guest.spatial.node_ptr||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||!solved.grounded||solved.jumping||solved.moving||
               solved.stance!=guest_motion::Box::standing||!detail::stationary(Fvector().set(solved.velocity[0],solved.velocity[1],solved.velocity[2]))||
               !detail::same_solved_position(guest.Position(),pose)||!detail::idle_story(*g_actor))return;
            auto* host=g_actor;const auto source=campaign_native::HostAgentSource::bind(*host);
            if(!source||Level().Objects.o_count()>8192||source->sim.objects().objects().size()>=UINT16_MAX)return;
            const auto* story=dynamic_cast<const CSE_ALifeCreatureActor*>(source->host.ID_to_entity(0));
            if(!story||story!=source->sim.graph().actor()||story->owner!=&source->local||!story->m_bALifeControl||
               !story->m_bOnline||!story->g_Alive()||source->sim.objects().object(0,true)!=story)return;
            const auto host_position=host->Position(),guest_position=guest.Position();
            const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
            if(!_valid(host_position)||!_valid(guest_position)||!bounds.contains(host_position)||!bounds.contains(guest_position))return;
            struct Candidate {CSpaceRestrictor* target;Restrictor facts;};
            std::array<std::optional<Candidate>,names.size()> candidates{};
            // Resolve every installed current named zone, reject ambiguous
            // duplicates or missing actual native shape/server identity.
            for(u32 n=0;n<Level().Objects.o_count();++n){
                auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));if(!obj)continue;
                const auto name=obj->cName();const auto index=name.c_str()?name_index(name.c_str()):std::nullopt;if(!index)continue;
                auto* target=dynamic_cast<CSpaceRestrictor*>(obj);
                if(candidates[*index]||!target)return;
                const auto proof=detail::prove(*source,*target,*index);if(!proof)return;
                candidates[*index]=Candidate{target,*proof};
            }
            // Also require every actual online canonical stock sleep zone on
            // THIS level to have the exact local source. No partially streamed
            // duplicate or missing ordinary CSE can select an arbitrary bed.
            for(const auto& [id,row]:source->sim.objects().objects()){
                if(!row||row->ID!=id)return;
                if(!row->m_bOnline||!row->m_bALifeControl||!detail::stock_class(row->m_tClassID))continue;
                const auto index=row->name_replace()?name_index(row->name_replace()):std::nullopt;if(!index)continue;
                if(!source->graph.valid_vertex_id(row->m_tGraphID))return;
                const auto& levels=source->graph.header().levels();
                const auto li=levels.find(source->graph.vertex(row->m_tGraphID)->level_id());
                if(li==levels.end()||!li->second.name().c_str())return;
                if(std::strcmp(li->second.name().c_str(),Level().name().c_str()))continue;
                const auto* canonical=dynamic_cast<const CSE_ALifeSpaceRestrictor*>(row);
                const auto& candidate=candidates[*index];
                if(!canonical||typeid(*canonical)!=typeid(CSE_ALifeSpaceRestrictor)||!candidate||candidate->facts.id!=id||
                   candidate->facts.entity!=reinterpret_cast<std::uintptr_t>(canonical)||source->host.ID_to_entity(id)!=canonical)return;
            }
            std::optional<Restrictor> common;
            for(std::uint8_t index=0;index<candidates.size();++index)if(candidates[index]){
                auto& candidate=*candidates[index];
                if(!detail::inside(*candidate.target,host_position)||!detail::inside(*candidate.target,guest_position))continue;
                // Require a single common actual location, never two
                // different sleep areas or an overlapping ambiguous choice.
                if(common)return;
                const auto rechecked=detail::prove(*source,*candidate.target,index);
                if(!rechecked||!rechecked->same(candidate.facts))return;
                common=*rechecked;
            }
            if(!common||g_actor!=host||!detail::same_position(host->Position(),host_position)||
               !detail::same_position(guest.Position(),guest_position)||!detail::idle_story(*host)||!detail::watch(*common))return;
            const auto after=detail::world();if(!after||!(*after==*scope))return;
            if(!result.empty()&&(!(result.front().world==*scope)||!result.front().zone.same(*common)))return;
            result.push_back(Membership{lease,pose,solved.step,*scope,*common});
        };
        bool present=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(!native_guest_host_runtime::runtime().idle())return {};
            present=native_guest_host_runtime::remote_pending::native_owner().visit_sleep_party(inspect);
        }else
#endif
        present=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        if(!present||result.empty()||result.size()!=visited||result.size()>bootstrap::max_managed_guests)return {};
        const auto after=detail::world();if(!after)return {};
        for(const auto& row:result)if(!detail::watched(row.zone)||!(*after==row.world))return {};
        return result;
    }catch(...){return {};}
#else
    return {};
#endif
}
}

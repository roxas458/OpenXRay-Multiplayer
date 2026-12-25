#pragma once
#include <cstdint>
#include <cmath>
#include "managed_scripted_emission.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "environment_native.hpp"
#include "host_agent_source.hpp"
#include "checkpoint_hooks.hpp"
#include "private_route_hooks.hpp"
#include "xrEngine/xr_collide_form.h"
#include <typeinfo>
#endif
namespace oxrmp::managed_shelter_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool same_vec(const Fvector& a,const Fvector& b){return _valid(a)&&_valid(b)&&a.x==b.x&&a.y==b.y&&a.z==b.z;}
bool real_shape(const CSE_ALifeSpaceRestrictor& entity,CSpaceRestrictor& target){
    auto* form=dynamic_cast<CCF_Shape*>(target.GetCForm());
    if(!form||form->Owner()!=&target||form->Shapes().empty()||form->Shapes().size()>64||entity.shapes.size()!=form->Shapes().size())return false;
    for(std::size_t n=0;n<form->Shapes().size();++n){
        const auto& a=form->Shapes()[n];const auto& b=entity.shapes[n];
        if(a.type!=b.type)return false;
        if(a.type==0){if(!same_vec(a.data.sphere.P,b.data.sphere.P)||!std::isfinite(a.data.sphere.R)||a.data.sphere.R<=0.f||a.data.sphere.R!=b.data.sphere.R)return false;}
        else if(a.type==1){const auto& x=a.data.box;const auto& y=b.data.box;
            if(!same_vec(x.i,y.i)||!same_vec(x.j,y.j)||!same_vec(x.k,y.k)||!same_vec(x.c,y.c)||x.i.square_magnitude()<=EPS_L||x.j.square_magnitude()<=EPS_L||x.k.square_magnitude()<=EPS_L)return false;}
        else return false;
    }
    return true;
}
bool owned(CSpaceRestrictor& target){
    if(typeid(target)!=typeid(CSpaceRestrictor)||target.ID()==UINT16_MAX||target.H_Parent()||!target.getReady()||target.getDestroy()||Level().Objects.net_Find(target.ID())!=&target)return false;
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return false;
    const auto* entity=dynamic_cast<const CSE_ALifeSpaceRestrictor*>(host->host.ID_to_entity(target.ID()));
    return entity&&entity->ID_Phantom==UINT16_MAX&&entity->m_bALifeControl&&campaign_native::host_world_row(entity,&host->local,
       host->sim.objects().object(target.ID(),true),host->graph,target.ID(),target.cNameSect().c_str(),target.story_id(),Level().name().c_str())&&real_shape(*entity,target);
}
#endif
}
// Local Lua modding query. The script provides one ordinary host restrictor
// ID, not a guest position, identity or mutation. Unknown is deliberately -1
// so a solo or stale observation cannot satisfy a cooperative condition.
inline int party_restrictor_status(double id) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Lua's number must name exactly one valid native ID. Do not let
        // the binding narrow a fractional, negative or oversized number
        // into a different stock restrictor (or invoke an invalid cast).
        if(!std::isfinite(id)||id<1||id>=UINT16_MAX||std::floor(id)!=id||!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !g_pGameLevel||!Level().bReady||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->getDestroy()||
           Level().Objects.net_Find(0)!=g_actor||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return -1;
        const auto* scene=g_pGameLevel;auto* story=g_actor;
        auto* target=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(static_cast<u16>(id)));
        if(!target||target->ID()!=id||!owned(*target)||!_valid(story->Position()))return -1;
        Fsphere story_point;story_point.P=story->Position();story_point.R=EPS_L;
        const bool story_inside=target->inside(story_point);
        int result=-1;
        // The visitor retains no pointer after returning, and verifies the
        // actual admitted native body/ACK again after this observation.
        const bool current=native_guest_host_runtime::visit_single_managed_party([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(g_pGameLevel!=scene||g_actor!=story||!lease.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||
               guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            auto* exact=smart_cast<CSpaceRestrictor*>(Level().Objects.net_Find(static_cast<u16>(id)));
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!exact||exact!=target||!owned(*exact)||!point||*point!=pose.body.position)return;
            Fsphere guest_point;guest_point.P=guest.Position();guest_point.R=EPS_L;
            const bool guest_inside=exact->inside(guest_point);
            if(!owned(*exact))return;
            result=story_inside&&guest_inside?1:0;
        });
        if(!current||result<0||g_pGameLevel!=scene||g_actor!=story||!story->g_Alive()||story->getDestroy()||
           Level().Objects.net_Find(0)!=story||Level().Objects.net_Find(static_cast<u16>(id))!=target||!owned(*target)||
           !same_vec(story->Position(),story_point.P)||runtime::campaign_actions_blocked()||checkpoints::travel_active())return -1;
        return result;
    }catch(...){return -1;}
#else
    (void)id;return -1;
#endif
}
// Opt-in local modding hook for an authored emission manager's single
// known stock shelter and explicit direct health-loss pulse. Original
// retail scripts are not replaced or intercepted. The host script is solely
// responsible for its own actual actor effect and true pulse timing.
inline int scripted_emission_health_pulse(double restrictor,double serial,double loss) noexcept{
    namespace se=managed_scripted_emission;
    const auto unavailable=static_cast<int>(se::Result::unavailable);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!std::isfinite(restrictor)||restrictor<1||restrictor>=UINT16_MAX||std::floor(restrictor)!=restrictor||
           !std::isfinite(serial)||serial<1||serial>UINT32_MAX||std::floor(serial)!=serial||
           !std::isfinite(loss)||loss<=0||loss>1||!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !g_pGameLevel||!Level().bReady||!g_pGamePersistent||!g_actor||g_actor->ID()!=0||!g_actor->g_Alive()||g_actor->getDestroy()||
           Level().Objects.net_Find(0)!=g_actor||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return unavailable;
        const auto* scene=g_pGameLevel;auto* story=g_actor;auto& env=g_pGamePersistent->Environment();
        if(!env.bWFX||!env.CurrentWeather||!env.Current[0]||!env.Current[1]||env.CurrentWeatherName.empty()||
           !std::isfinite(env.wfx_time)||env.wfx_time<=0.f||env.wfx_time>86400.f)return unavailable;
        const auto source=environment_native::read_shelter_target();auto* target=source.target;
        if(source.guide.phase!=ShelterPhase::target||!target||target->ID()!=restrictor||!owned(*target))return unavailable;
        const se::Pulse pulse{{native::connection_epoch(),native::campaign_level(),native::ground_generation(),
            private_route_native::scene_serial(scene),se::native_load_serial()},
            static_cast<std::uint32_t>(serial),static_cast<std::uint16_t>(restrictor),env.CurrentWeatherName.c_str(),static_cast<float>(loss)};
        if(!se::valid(pulse))return unavailable;
        // Observe the actual live WFX, not the presentation cache or an
        // inferred host health change. The descriptor/shape are borrowed
        // only on this synchronous local owner-thread stack.
        const auto* weather=env.CurrentWeather;const auto* first=env.Current[0];const auto* second=env.Current[1];const auto remaining=env.wfx_time;
        auto source_current=[&]{
            if(g_pGameLevel!=scene||g_actor!=story||!g_actor->g_Alive()||g_actor->getDestroy()||
               Level().Objects.net_Find(0)!=story||Level().CurrentEntity()!=story||Level().CurrentControlEntity()!=story||
               runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active()||Device.Paused()||g_bRendering||
               !g_pGamePersistent||&g_pGamePersistent->Environment()!=&env||!env.bWFX||env.CurrentWeather!=weather||env.Current[0]!=first||
               env.Current[1]!=second||env.wfx_time!=remaining||env.CurrentWeatherName.empty()||pulse.effect!=env.CurrentWeatherName.c_str()||
               native::connection_epoch()!=pulse.world.epoch||native::campaign_level()!=pulse.world.level||native::ground_generation()!=pulse.world.generation||
               private_route_native::scene_serial(scene)!=pulse.world.scene||se::native_load_serial()!=pulse.world.load)return false;
            const auto checked=environment_native::read_shelter_target();
            return checked.target==target&&checked.guide==source.guide&&owned(*target);
        };
        if(!source_current())return unavailable;
        if(const auto replay=se::ledger().replay(pulse))return static_cast<int>(*replay);
        std::optional<observer_control::Lease> lease;std::optional<native_guest_actor::Observation> observed;
        std::uint64_t step{};bool inside=false;
        const bool current=native_guest_host_runtime::visit_single_managed_party([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& exact,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!source_current()||!exact.alive()||&guest==story||!guest.g_Alive()||guest.getDestroy()||guest.ID()!=pose.id||entity.ID!=pose.id||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            const auto pos=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!pos||*pos!=pose.body.position)return;
            Fsphere point;point.P=guest.Position();point.R=EPS_L;
            inside=target->inside(point);if(!source_current())return;
            lease=exact;observed=pose;step=solved.step;
        });
        if(!current||!lease||!observed||!step||!source_current())return unavailable;
        return static_cast<int>(native_guest_host_runtime::apply_scripted_emission(pulse,*lease,*observed,step,inside,source_current));
    }catch(...){return unavailable;}
#else
    (void)restrictor;(void)serial;(void)loss;return unavailable;
#endif
}
inline void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        native::clear_native_shelter_contacts();
        if(!native::is_host()||!native::shared_campaign()||!native::capture_native_atmosphere()||!g_pGameLevel||!Level().bReady||!g_actor||
           !g_actor->g_Alive()||g_actor->getDestroy()||Level().CurrentEntity()!=g_actor||Level().CurrentControlEntity()!=g_actor||Device.Paused()||
           g_bRendering||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||checkpoints::travel_active())return;
        const auto& cache=environment_native::session();
        if(!cache.accepted||cache.epoch!=native::connection_epoch()||cache.level!=native::campaign_level()||cache.accepted->shelter.phase!=ShelterPhase::target)return;
        const auto expected=cache.accepted->shelter;
        // Synchronous exact live native body, never camera, story actor or a
        // client's claimed position. Restrictor is borrowed only here.
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(&guest==g_actor||!guest.g_Alive()||guest.ID()!=pose.id||entity.ID!=pose.id||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            const auto resolved=environment_native::read_shelter_target();auto* target=resolved.target;
            if(!target||!(resolved.guide==expected)||!owned(*target))return;
            const auto point=shelter_position(guest.Position().x,guest.Position().y,guest.Position().z);
            if(!point||*point!=pose.body.position)return;
            // Exactly the stock CScriptGameObject::inside(position) geometry
            // (default EPS_L), not its script execution nor a safety check.
            Fsphere sphere;sphere.P=guest.Position();sphere.R=EPS_L;
            const bool inside=target->inside(sphere);
            if(!owned(*target))return;
            (void)native::observe_native_shelter_contact(lease,pose,solved.step,expected,inside);
        });
        if(!current)native::clear_native_shelter_contacts();
    }catch(...){native::clear_native_shelter_contacts();}
#endif
}
}

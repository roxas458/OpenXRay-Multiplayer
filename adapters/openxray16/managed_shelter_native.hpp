#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "environment_native.hpp"
#include "host_agent_source.hpp"
#include "checkpoint_hooks.hpp"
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

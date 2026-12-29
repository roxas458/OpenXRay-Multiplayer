#pragma once
#include "managed_artifact_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_artifact_stock_native.hpp"
#include "managed_alife_switch_native.hpp"
#include "native_world_props_capture.hpp"
#include "runtime_api.hpp"
#include "checkpoint_hooks.hpp"
#include "xrPhysics/IPHWorld.h"
#include <limits>
#endif
namespace oxrmp::managed_artifact_world {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool allowed(){
    return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().game&&OnServer()&&IsGameTypeSingle()&&
        Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&g_actor->getReady()&&!g_actor->getDestroy()&&
        Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&
        !Device.dwPrecacheFrame&&!runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending()&&
        physics_world()&&!physics_world()->Processing();
}
std::optional<float> guest_distance(CArtefact& artifact,float limit,bool root_only){
    const auto view=managed_alife_proximity::owner_view;
    if(!view||!std::isfinite(limit)||limit<0.f)return {};
    const auto era=managed_alife_proximity::era().load(std::memory_order_acquire);
    if(view->era!=era||!view->fresh(view->scope,managed_alife_proximity::Clock::now())||
       !artifact.Local()||!artifact.is_spawned()||!artifact.getReady()||artifact.getDestroy()||
       artifact.H_Parent()||artifact.object_removed()||!artifact.getEnabled()||!artifact.Visual())return {};
    // The original rare hidden blink uses the world position, not a
    // radius. Scheduler-only pacing uses the true native physical bound.
    Fvector center=artifact.Position();float radius=0.f;
    if(!root_only){artifact.Center(center);radius=artifact.Radius();}
    if(!_valid(center)||!std::isfinite(radius)||radius<0.f||radius>1000.f)return {};
    float best=std::numeric_limits<float>::max();
    for(std::size_t n=0;n<view->count;++n){
        const auto d=center.distance_to(view->positions[n])-radius;
        if(!std::isfinite(d))return {};
        best=std::min(best,std::max(0.f,d));
    }
    if(best>limit||!allowed())return {};
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);
    if(!host||!(view->scope==managed_alife_proximity::scope(host->sim))||
       Level().Objects.net_Find(artifact.ID())!=&artifact||!native_world_props::world_artefact(artifact))return {};
    const auto* cse=dynamic_cast<const CSE_ALifeItemArtefact*>(host->host.ID_to_entity(artifact.ID()));
    if(!cse||!cse->m_bALifeControl||!cse->m_bOnline||cse->ID_Phantom!=UINT16_MAX||
       cse->m_story_id!=INVALID_STORY_ID||cse->m_spawn_story_id!=INVALID_STORY_ID||
       !campaign_native::host_world_row(cse,&host->local,host->sim.objects().object(artifact.ID(),true),
           host->graph,artifact.ID(),artifact.cNameSect().c_str(),artifact.story_id(),Level().name().c_str())||
       !managed_artifact_stock::entity_matches(artifact,*cse)||!artifact.OXRMP_DetectorRevealOwner())return {};
    Fvector still=artifact.Position();float still_radius=0.f;
    if(!root_only){artifact.Center(still);still_radius=artifact.Radius();}
    // Never preserve a pointer/shape after a stock callback or new epoch.
    if(still.x!=center.x||still.y!=center.y||still.z!=center.z||still_radius!=radius||
       Level().Objects.net_Find(artifact.ID())!=&artifact||host->host.ID_to_entity(artifact.ID())!=cse||
       !allowed()||!(view->scope==managed_alife_proximity::scope(host->sim)))return {};
    return view->era==managed_alife_proximity::era().load(std::memory_order_acquire)&&
        view->fresh(view->scope,managed_alife_proximity::Clock::now())?std::optional<float>(best):std::nullopt;
}
#endif
}
float schedule_scale(const CArtefact& artifact,float stock)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Keep the host camera-only fast/slow decision. CArtefact's stock fast
    // mode does not activate processing outside the host renderer, so it
    // could lose real UpdateWorkload instead of helping a roaming guest.
    if(!std::isfinite(stock)||stock<=0.f)return stock;
    try{
        const auto candidate=guest_distance(const_cast<CArtefact&>(artifact),std::min(stock,1.f)*200.f,false);
        if(candidate){const auto scale=*candidate/200.f;if(scale<stock&&scale<1.f)return scale;}
    }catch(...){}
#else
    (void)artifact;
#endif
    return stock;
}
bool guest_inside_blink_distance(CArtefact& artifact,float stock_limit)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return bool(guest_distance(artifact,stock_limit,true));}catch(...){}
#else
    (void)artifact;(void)stock_limit;
#endif
    return false;
}
}

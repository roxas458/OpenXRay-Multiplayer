#pragma once
#include "managed_stock_echo.hpp"
#include "managed_artifact_stock_native.hpp"
#include "native_world_props_capture.hpp"
#include "oxrmp/native_atmosphere.hpp"
#include "xrPhysics/IPHWorld.h"
#ifndef _WIN32
#include <dlfcn.h>
#endif
namespace oxrmp::managed_supply::echo_scan {
inline bool provider_ready(){
    if(!GEnv.Render||g_bRendering)return false;
    constexpr const char* symbol="oxrmp_detector_particle_v1";
#if defined(_WIN32)
    for(const auto* module:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
        auto handle=GetModuleHandleW(module);if(handle&&GetProcAddress(handle,symbol))return true;
    }
#elif defined(__linux__)
    if(auto* handle=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
        const bool ok=dlsym(handle,symbol)!=nullptr;dlclose(handle);return ok;
    }
#endif
    return false;
}
inline bool particle(const char* local){
    const auto fingerprint=local?native_atmosphere::idle_asset(local):0;
    if(!fingerprint||!GEnv.Render||g_bRendering)return false;
    using Query=bool(*)(IRender*,std::uint64_t,char*,std::size_t);
    const auto check=[&](Query query){
        char observed[161]{};
        return query&&query(GEnv.Render,fingerprint,observed,sizeof(observed))&&!observed[160]&&
            !std::strcmp(observed,local)&&native_atmosphere::idle_asset(observed)==fingerprint;
    };
    constexpr const char* symbol="oxrmp_detector_particle_v1";
#if defined(_WIN32)
    for(const auto* module:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
        auto handle=GetModuleHandleW(module);if(handle&&check(reinterpret_cast<Query>(GetProcAddress(handle,symbol))))return true;
    }
#elif defined(__linux__)
    if(auto* handle=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
        const bool ok=check(reinterpret_cast<Query>(dlsym(handle,symbol)));dlclose(handle);return ok;
    }
#endif
    return false;
}
inline bool reveal_ready(CArtefact& a){
    if(!a.OXRMP_DetectorRevealOwner()||!pSettings||!a.cNameSect().c_str())return false;
    if(a.getVisible())return true; // stock merely refreshes its native visibility timer
    auto* visual=a.Visual();auto* rig=visual?visual->dcast_PKinematics():nullptr;
    const auto* sect=a.cNameSect().c_str();
    if(!rig||!rig->LL_BoneCount()||!a.physics_shell()||!pSettings->section_exist(sect))return false;
    for(const auto* key:{"det_show_particles","particles_bone","det_show_snd"})
        if(!pSettings->line_exist(sect,key))return false;
    const auto* effect=pSettings->r_string(sect,"det_show_particles");
    const auto* bone=pSettings->r_string(sect,"particles_bone");
    const auto* sound=pSettings->r_string(sect,"det_show_snd");
    if(!effect||!bone||!*bone||xr_strlen(bone)>128||!sound||_GetItemCount(sound)!=1||
       !echo_native::stock_sound_value(sound)||!particle(effect))return false;
    const u16 id=rig->LL_BoneID(bone);if(id==BI_NONE||id>=rig->LL_BoneCount())return false;
    const auto idle=a.OXRMP_DetectorIdleParticles();
    return !idle.size()||particle(idle.c_str());
}
struct Target {
    u16 local{UINT16_MAX};CArtefact* object{};native_world_props::Birth birth;
    bool reveal{};
};
inline bool scan(LocalEcho& echo,const CSE_ALifeItem& child,u16 logical,CActor& guest,bool& attempted){
    namespace props=native_world_props;
    if(!g_actor||&guest==g_actor||!guest.g_Alive()||(guest.MovingState()&mcClimb)||Device.Paused()||Device.dwPrecacheFrame||g_bRendering||
       !g_pGameLevel||!Level().bReady||!physics_world()||physics_world()->Processing()||
       !echo.active_exact(child,logical)||!_valid(guest.Position()))return false;
    const auto host=campaign_native::HostAgentSource::bind(*g_actor);if(!host)return false;
    const auto position=guest.Position();
    const float radius=echo.detection_radius(),visible=echo.reveal_radius();
    if(!std::isfinite(radius)||radius<=0.f||radius>100.f||!std::isfinite(visible)||visible<0.f||visible>radius)return false;
    // The pinned stock Feel::Touch uses this same ObjectSpace nearest query
    // around its actual parent actor position, not generated object IDs.
    xr_vector<IGameObject*> nearest;Level().ObjectSpace.GetNearest(nearest,position,radius,nullptr);
    if(nearest.size()>4096)return false;
    std::vector<Target> targets;xr_vector<CArtefact*> cohort;
    for(auto* raw:nearest){
        auto* a=smart_cast<CArtefact*>(raw);if(!a||a->getDestroy()||a->H_Parent()||!echo.stock_contact(*a))continue;
        if(!_valid(a->Position()))continue;
        const auto birth=props::prove(*host,*a,props::SourceKind::artefact);if(!birth)continue;
        const auto* cse=dynamic_cast<const CSE_ALifeItemArtefact*>(host->host.ID_to_entity(a->ID()));
        if(!cse||!managed_artifact_stock::entity_matches(*a,*cse)||!cse->m_bALifeControl||!cse->m_bOnline||cse->m_story_id!=INVALID_STORY_ID||
           cse->m_spawn_story_id!=INVALID_STORY_ID||cse->ID_Phantom!=UINT16_MAX||!a->getEnabled()||
           host->sim.objects().object(a->ID(),true)!=cse)continue;
        const bool reveal=a->CanBeInvisible()&&position.distance_to(a->Position())<visible;
        // Exact actual stock reveal resources before the native mutation.
        // Unsupported hidden effects are omitted, never force visible.
        if(reveal&&!reveal_ready(*a))continue;
        if(std::find(cohort.begin(),cohort.end(),a)!=cohort.end()||cohort.size()>=64)return false;
        targets.push_back({a->ID(),a,*birth,reveal});cohort.push_back(a);
    }
    const auto reborrow=[&](const Target& row)->CArtefact*{
        // Reborrow the actually registered body before dereferencing any
        // earlier pointer, including after the ordinary stock reveal.
        auto* current=smart_cast<CArtefact*>(Level().Objects.net_Find(row.local));
        if(!current||current!=row.object)return nullptr;
        const auto birth=props::prove(*host,*current,props::SourceKind::artefact);
        if(!birth||!(*birth==row.birth))return nullptr;
        const auto* cse=dynamic_cast<const CSE_ALifeItemArtefact*>(host->host.ID_to_entity(row.local));
        if(!cse||!cse->m_bALifeControl||!cse->m_bOnline||cse->m_story_id!=INVALID_STORY_ID||
           cse->m_spawn_story_id!=INVALID_STORY_ID||cse->ID_Phantom!=UINT16_MAX||!current->getEnabled()||
           host->sim.objects().object(row.local,true)!=cse||!managed_artifact_stock::entity_matches(*current,*cse))return nullptr;
        return current;
    };
    for(const auto& row:targets){auto* current=reborrow(row);
        if(!current||!echo.stock_contact(*current)||(row.reveal&&!reveal_ready(*current)))return false;}
    if(!echo.active_exact(child,logical)||guest.Position().distance_to_sqr(position)>EPS_L*EPS_L)return false;
    attempted=true;
    if(!echo.scan_stock(child,logical,position,cohort))return false; // original native CAfList::scan and SwitchVisibility
    for(const auto& row:targets){const auto* current=reborrow(row);
        if(!current||(row.reveal&&!current->getVisible()))return false;}
    return echo.active_exact(child,logical);
}
}

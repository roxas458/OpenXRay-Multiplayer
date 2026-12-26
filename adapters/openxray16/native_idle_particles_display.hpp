#pragma once
#include "oxrmp/native_atmosphere.hpp"
#include "corpse_rig_native.hpp"
#include "ground_loot_spatial.hpp"
#include "prepared_guest_scene_rows.hpp"
#include "xrEngine/Environment.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrCore/FMesh.hpp"
#include "Include/xrRender/EnvironmentRender.h"
#include "Include/xrRender/ParticleCustom.h"
#include "Include/xrRender/RenderVisual.h"
#include "Level.h"
#include <chrono>
#include <map>
#include <memory>
#include <set>
#ifndef _WIN32
#include <dlfcn.h>
#endif

namespace oxrmp::environment_native {
namespace ns=native_atmosphere;
// Renderer-side exact group and dependency preflight. This optional C ABI
// is resolved only in the already-loaded active renderer; no foreign paths
// or backend-dependent CPGDef layout in xrGame. An older renderer without
// this capability cannot prepare an idle mesh.
inline std::string local_idle_group(CEnvironment& environment,std::uint64_t asset){
    if(!asset||!environment.m_pRender||!GEnv.Render)return {};
    using Query=bool(*)(IRender*,std::uint64_t,char*,std::size_t);
    const auto checked=[&](Query query)->std::string{
        char name[161]{};
        if(!query||!query(GEnv.Render,asset,name,sizeof(name))||name[160]||!name[0]||
           ns::idle_asset(name)!=asset)return {};
        return name;
    };
    constexpr const char* symbol="oxrmp_idle_particle_group_v1";
#if defined(_WIN32)
    for(const auto* module:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
        auto handle=GetModuleHandleW(module);if(!handle)continue;
        auto found=checked(reinterpret_cast<Query>(GetProcAddress(handle,symbol)));
        if(!found.empty())return found;
    }
#elif defined(__linux__)
    if(auto* handle=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
        auto query=reinterpret_cast<Query>(dlsym(handle,symbol));
        // The module is already loaded by the current renderer. Hold the
        // temporary reference across the local query, then release it.
        auto found=checked(query);dlclose(handle);return found;
    }
#endif
    return {};
}
inline std::string local_burst_group(CEnvironment& environment,std::uint64_t asset,std::uint32_t duration){
    if(!asset||!duration||duration>5000||!environment.m_pRender||!GEnv.Render)return {};
    using Query=bool(*)(IRender*,std::uint64_t,std::uint32_t,char*,std::size_t);
    const auto checked=[&](Query query)->std::string{
        char name[161]{};
        if(!query||!query(GEnv.Render,asset,duration,name,sizeof(name))||name[160]||!name[0]||
           ns::idle_asset(name)!=asset)return {};
        return name;
    };
    constexpr const char* symbol="oxrmp_burst_particle_group_v1";
#if defined(_WIN32)
    for(const auto* module:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
        auto handle=GetModuleHandleW(module);if(!handle)continue;
        auto found=checked(reinterpret_cast<Query>(GetProcAddress(handle,symbol)));
        if(!found.empty())return found;
    }
#elif defined(__linux__)
    if(auto* handle=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
        auto query=reinterpret_cast<Query>(dlsym(handle,symbol));auto found=checked(query);dlclose(handle);return found;
    }
#endif
    return {};
}
// An ordinary renderer-only visual. CParticlesObject/CPS_Instance would
// register the stock game scheduler and particle owner lists: never create
// either on this guest. Only the local IParticleCustom renderer is advanced.
class IdleMesh final:public SpatialBase,public RenderableBase {
    IParticleCustom* effect_{};bool ready_=false;std::optional<ns::IdleParticle> last_;
    u32 tick_{};
public:
    IdleMesh(const std::string& local,std::uint64_t asset):SpatialBase(g_pGamePersistent->SpatialSpace){
        spatial.type=STYPE_RENDERABLE;renderable.pROS_Allowed=false;
        if(local.empty()||ns::idle_asset(local)!=asset)return;
        renderable.visual=GEnv.Render->model_CreateParticles(local.c_str());
        // model_CreateParticles searches effects first; require actual group
        // type and exact installed Name even after the library lookup.
        auto* v=renderable.visual&&renderable.visual->getType()==MT_PARTICLE_GROUP?
            smart_cast<IParticleCustom*>(renderable.visual):nullptr;
        if(!v||v->GetHudMode()||!std::isfinite(v->GetTimeLimit())||v->GetTimeLimit()>0.f)return;
        const auto actual=v->Name();
        if(!actual.c_str()||local!=actual.c_str())return;
        effect_=v;
    }
    ~IdleMesh()override{
        spatial_unregister();
        if(effect_)effect_->Stop(FALSE);
    }
    bool usable()const noexcept{return effect_!=nullptr;}
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(ready_&&renderable.visual)GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
    }
    bool update(const ns::IdleParticle& source){
        ready_=false;
        if(!effect_||!ns::valid(source)||(last_&&(last_->id!=source.id||last_->asset!=source.asset)))return false;
        const Fvector at=Fvector().set(source.origin_cm[0]*.01f,source.origin_cm[1]*.01f,source.origin_cm[2]*.01f);
        Fmatrix parent;
        if(!corpse_pose::native_rig::matrix(source.rotation,at,parent))return false;
        // Exact stock UpdateParent mode is FALSE: effect bounds/particles
        // are already world-space. Keeping renderable.xform identity avoids
        // applying the source transform twice. Only stationary host parents
        // were admitted; no guessed inherited velocity.
        if(!last_||!(*last_==source)){
            Fvector zero;zero.set(0,0,0);effect_->UpdateParent(parent,zero,FALSE);
        }
        const u32 now=Device.dwTimeGlobal;
        if(!last_){effect_->Play();tick_=now-33u;}
        const auto dt=(std::min)(u32(now-tick_),u32(100));tick_=now;
        if(dt)effect_->OnFrame(dt);
        last_=source;
        if(!effect_->IsPlaying()){spatial_unregister();return false;}
        const auto& vis=renderable.visual->getVisData();
        ready_=ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere,ground_render::BoundsKind::physical_prop)&&spatial.node_ptr;
        // Some authored groups have no particles in their initial frame.
        // Leave unregistered until actual bounds appear, rather than restart.
        return true;
    }
};
class IdleParticles final {
    using Clock=std::chrono::steady_clock;
    struct Entry{std::uint64_t asset{};std::unique_ptr<IdleMesh> mesh;Clock::time_point retry{};bool ended=false;};
    std::map<std::uint64_t,Entry> entries_;std::optional<ns::Scope> owner_;
public:
    void clear(){entries_.clear();owner_.reset();}
    std::optional<std::vector<const ISpatial*>> registered_rows()const{
        namespace sr=guest_actor::scene_rows;
        static_assert(ns::idle_limit==sr::max_idle_particles,"exact idle spatial budget");
        if(entries_.size()>ns::idle_limit||!g_pGamePersistent)return {};
        sr::Inventory<const ISpatial*> owned;
        for(const auto& [id,e]:entries_){
            auto* mesh=e.mesh.get();if(!mesh||!mesh->spatial.node_ptr)continue;
            if(!owner_||!mesh->usable()||mesh->spatial.space!=&g_pGamePersistent->SpatialSpace||mesh->dcast_GameObject()||
               mesh->dcast_FeelSound()||mesh->dcast_Light()||mesh->dcast_Renderable()!=static_cast<IRenderable*>(mesh)||
               !mesh->GetRenderData().visual||mesh->GetRenderData().visual->getType()!=MT_PARTICLE_GROUP||mesh->renderable_Invisible()||
               (mesh->spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_RENDERABLE||
               !owned.add({sr::Kind::particle,id,e.asset,static_cast<const ISpatial*>(mesh)}))return {};
        }
        return owned.pointers();
    }
    void frame(CEnvironment& environment,const std::optional<ns::Presentation>& view){
        if(!view||!view->idle_current||!view->image||!view->image->sample||!view->image->sample->idle_particles||
           !GEnv.Render||!g_pGamePersistent||!g_pGameLevel||!ns::valid_idle(*view->image->sample->idle_particles,ns::idle_limit)){clear();return;}
        if(!owner_||!ns::same_owner(*owner_,view->image->scope)){clear();owner_=view->image->scope;}
        const auto now=Clock::now();std::set<std::uint64_t> seen;unsigned created=0;
        for(const auto& row:*view->image->sample->idle_particles){
            const Fvector at=Fvector().set(row.origin_cm[0]*.01f,row.origin_cm[1]*.01f,row.origin_cm[2]*.01f);
            if(!Level().ObjectSpace.GetBoundingVolume().contains(at)||Device.vCameraPosition.distance_to_sqr(at)>22500.f)continue;
            if(!seen.insert(row.id).second)continue;
            auto& e=entries_[row.id];
            if(e.asset&&e.asset!=row.asset){e.mesh.reset();e.ended=true;}
            e.asset=row.asset;
            if(e.ended)continue;
            if(!e.mesh&&created<2&&now>=e.retry){
                e.retry=now+std::chrono::seconds(2);
                const auto local=local_idle_group(environment,row.asset);
                if(!local.empty()){
                    auto candidate=std::make_unique<IdleMesh>(local,row.asset);++created;
                    if(candidate->usable())e.mesh=std::move(candidate);
                }
            }
            if(e.mesh&&!e.mesh->update(row)){e.mesh.reset();e.ended=true;}
        }
        // Every missing/incomplete/expired observation withdraws the mesh;
        // no local anomaly, guessed phase or delayed stop can preserve it.
        for(auto it=entries_.begin();it!=entries_.end();)if(!seen.count(it->first))it=entries_.erase(it);else ++it;
    }
};
// Finite event visual, not an idle mesh. One accepted real source Play
// is started at most once and advanced by its measured arrival age, then
// by ordinary local renderer frames. No local stock zone or scheduler.
class BurstMesh final:public SpatialBase,public RenderableBase {
    IParticleCustom* effect_{};bool ready_=false,started_=false;u32 tick_{};std::uint16_t duration_{};
    bool bounds(){
        ready_=false;
        if(!effect_||!effect_->IsPlaying()){spatial_unregister();return false;}
        const auto& vis=renderable.visual->getVisData();
        ready_=ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere,ground_render::BoundsKind::physical_prop)&&spatial.node_ptr;
        return true;
    }
public:
    BurstMesh(const std::string& local,std::uint64_t asset,std::uint16_t duration):SpatialBase(g_pGamePersistent->SpatialSpace),duration_(duration){
        spatial.type=STYPE_RENDERABLE;renderable.pROS_Allowed=false;
        if(local.empty()||ns::idle_asset(local)!=asset||!duration||duration>5000)return;
        renderable.visual=GEnv.Render->model_CreateParticles(local.c_str());
        auto* v=renderable.visual&&renderable.visual->getType()==MT_PARTICLE_GROUP?
            smart_cast<IParticleCustom*>(renderable.visual):nullptr;
        if(!v||v->GetHudMode())return;
        const float milliseconds=v->GetTimeLimit()*1000.f;
        if(!std::isfinite(milliseconds)||milliseconds<1.f||milliseconds>5000.f||u32(milliseconds)!=duration)return;
        const auto actual=v->Name();if(!actual.c_str()||local!=actual.c_str())return;
        effect_=v;
    }
    ~BurstMesh()override{spatial_unregister();if(effect_)effect_->Stop(FALSE);}
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(ready_&&renderable.visual)GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
    }
    bool start(const ns::BurstParticle& row,std::uint64_t age){
        if(!effect_||started_||!ns::valid(row)||row.duration_ms!=duration_||age>ns::burst_start_ms||age>=duration_)return false;
        const auto& p=row.particle;Fmatrix parent;const Fvector at=Fvector().set(p.origin_cm[0]*.01f,p.origin_cm[1]*.01f,p.origin_cm[2]*.01f);
        if(!corpse_pose::native_rig::matrix(p.rotation,at,parent))return false;
        Fvector zero;zero.set(0,0,0);effect_->UpdateParent(parent,zero,FALSE);
        effect_->Play();started_=true;tick_=Device.dwTimeGlobal;
        // The original CParticlesObject::Play runs one 33ms visual frame.
        // Catch up at most the verified recent source age, in the stock
        // renderer's <=99ms steps (no new game clock or simulation).
        auto elapsed=u32(age)+33u;
        while(elapsed&&effect_->IsPlaying()){
            const auto dt=(std::min)(elapsed,u32(99));effect_->OnFrame(dt);elapsed-=dt;
        }
        return bounds();
    }
    bool update(){
        if(!effect_||!started_)return false;
        const auto now=Device.dwTimeGlobal;const auto dt=(std::min)(u32(now-tick_),u32(99));tick_=now;
        if(dt)effect_->OnFrame(dt);
        return bounds();
    }
};
class BurstParticles final {
    using Clock=std::chrono::steady_clock;
    struct Entry{ns::BurstParticle source;std::unique_ptr<BurstMesh> mesh;Clock::time_point deadline;};
    std::map<std::uint64_t,Entry> entries_;std::optional<ns::Scope> owner_;ns::BurstEdges edges_;ns::BurstPending pending_;
    static std::uint64_t millis(Clock::time_point now){return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());}
public:
    void discard_visuals(){entries_.clear();pending_.clear();}
    void clear(){discard_visuals();owner_.reset();edges_={};}
    std::optional<std::vector<const ISpatial*>> registered_rows()const{
        namespace sr=guest_actor::scene_rows;
        static_assert(ns::burst_limit==sr::max_burst_particles,"exact burst spatial budget");
        if(entries_.size()>ns::burst_limit||!g_pGamePersistent)return {};
        sr::Inventory<const ISpatial*> owned;
        for(const auto& [id,e]:entries_){
            auto* mesh=e.mesh.get();if(!mesh||!mesh->spatial.node_ptr)continue;
            if(!owner_||mesh->spatial.space!=&g_pGamePersistent->SpatialSpace||mesh->dcast_GameObject()||
               mesh->dcast_FeelSound()||mesh->dcast_Light()||mesh->dcast_Renderable()!=static_cast<IRenderable*>(mesh)||
               !mesh->GetRenderData().visual||mesh->GetRenderData().visual->getType()!=MT_PARTICLE_GROUP||mesh->renderable_Invisible()||
               (mesh->spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_RENDERABLE||
               !owned.add({sr::Kind::particle,id,e.source.particle.asset,static_cast<const ISpatial*>(mesh)}))return {};
        }
        return owned.pointers();
    }
    void frame(CEnvironment& environment,const std::optional<ns::Presentation>& view){
        // A missing projection retires local visuals but never resets the
        // same owner's edge high-water (no replay after packet gaps).
        if(!view||!view->image||!view->image->sample||view->image->op!=ns::Op::burst_snapshot||
           !view->image->sample->bursts||!GEnv.Render||!g_pGameLevel||!g_pGamePersistent||
           !ns::valid_bursts(*view->image->sample->bursts,ns::burst_limit)||view->source_elapsed_ms>=ns::burst_ttl_ms){
            discard_visuals();return;
        }
        if(!owner_||!ns::same_owner(*owner_,view->image->scope)){clear();owner_=view->image->scope;}
        const auto& rows=*view->image->sample->bursts;
        if(edges_.seed(rows))return; // do not replay a pre-join source window
        const auto now=Clock::now();std::set<std::uint64_t> seen,fresh_ids;ns::BurstParticles candidates;
        for(const auto& row:rows){
            const auto& p=row.particle;const auto id=p.id;
            const auto age=view->source_elapsed_ms+row.age_ms;
            const bool fresh=edges_.take(id);
            if(!ns::burst_current(row,view->source_elapsed_ms))continue;
            const Fvector at=Fvector().set(p.origin_cm[0]*.01f,p.origin_cm[1]*.01f,p.origin_cm[2]*.01f);
            if(!Level().ObjectSpace.GetBoundingVolume().contains(at)||Device.vCameraPosition.distance_to_sqr(at)>22500.f)continue;
            const auto expires=now+std::chrono::milliseconds(row.duration_ms-age);
            auto it=entries_.find(id);
            if(it!=entries_.end()){
                auto& e=it->second;e.deadline=(std::min)(e.deadline,expires);
                if(!(e.source.particle==p)||e.source.duration_ms!=row.duration_ms||now>=e.deadline||!e.mesh->update())continue;
                seen.insert(id);
            }else if(age<=ns::burst_start_ms){
                // Record fresh genuine or previously budget-deferred current
                // births. The portable pending gate independently checks
                // immutable identity, age and exact current membership.
                candidates.push_back(row);if(fresh)fresh_ids.insert(id);
            }
        }
        // Free old spatial slots before allocating anything. At most two
        // actual preflight/create attempts per frame; the other observed
        // fresh groups may wait only while their original source stays live.
        for(auto it=entries_.begin();it!=entries_.end();)if(!seen.count(it->first))it=entries_.erase(it);else ++it;
        pending_.frame(candidates,fresh_ids,view->source_elapsed_ms,millis(now));
        for(unsigned attempted=0;attempted<2&&entries_.size()<ns::burst_limit;++attempted){
            auto admission=pending_.take(millis(Clock::now()));if(!admission)break;
            const auto& row=admission->source;const auto& p=row.particle;
            const auto local=local_burst_group(environment,p.asset,row.duration_ms);
            if(local.empty()||!admission->live_age(millis(Clock::now())))continue;
            auto mesh=std::make_unique<BurstMesh>(local,p.asset,row.duration_ms);
            const auto started=Clock::now();const auto age=admission->live_age(millis(started));
            if(!age||!mesh->start(row,*age))continue;
            const auto expires=started+std::chrono::milliseconds(row.duration_ms-*age);
            entries_.emplace(p.id,Entry{row,std::move(mesh),expires});
        }
    }
};

}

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
#include "Include/xrRender/particles_systems_library_interface.hpp"
#include "Include/xrRender/ParticleCustom.h"
#include "Include/xrRender/RenderVisual.h"
#include "Level.h"
#include <chrono>
#include <map>
#include <memory>
#include <set>

namespace oxrmp::environment_native {
namespace ns=native_atmosphere;
// The pinned public library iterator exposes GROUPS only. The last pointer
// is inclusive (PSLibrary::particles_group_end returns &m_PGDs.back()).
// Resolve the exact local group again before creation, no arbitrary path,
// case-folded name, assumed section recipe, or unknown effect fallback.
inline std::string local_idle_group(CEnvironment& environment,std::uint64_t asset){
    if(!asset||!environment.m_pRender)return {};
    const auto& library=environment.m_pRender->particles_systems_library();
    auto it=library.particles_group_begin();const auto end=library.particles_group_end();
    if(!it||!end)return {};
    std::string found;
    for(unsigned n=0;n<32768;++n){
        if(!*it)return {};
        const auto& id=library.particles_group_id(**it);
        const auto* name=id.c_str();
        if(name&&ns::idle_asset(name)==asset){
            if(!found.empty())return {}; // ambiguous installed group fingerprint
            found=name;
        }
        if(it==end)return found;
        library.particles_group_next(it);
    }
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
}

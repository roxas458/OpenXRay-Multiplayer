#pragma once
// Included only in the pinned OpenXRay xrGame translation units.
#include "bridge.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrCDB/ISpatial.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "Include/xrRender/Kinematics.h"
#include <map>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <string>
#include <atomic>
#include <chrono>

namespace oxrmp::visual {
class Proxy final : public SpatialBase, public RenderableBase {
    using Clock=std::chrono::steady_clock;
    bool initialized=false, moving=false;
    float heading=0;
    std::atomic<unsigned> submissions{0};
    Clock::time_point last_report{};
    static bool play(IKinematicsAnimated* anim,const char* cycle,bool mix) {
        if(!cycle || !*cycle) return false;
        const auto motion=anim->ID_Cycle_Safe(cycle);
        if(!motion.valid()) return false;
        anim->PlayCycle(motion,mix?TRUE:FALSE);
        return true;
    }
public:
    explicit Proxy(const char* model):SpatialBase(g_pGamePersistent->SpatialSpace) {
        spatial.type |= STYPE_RENDERABLE;
        // Obtain a separate model-pool instance from the named resource,
        // never clone the live first-person actor's visibility and pose.
        renderable.visual=GEnv.Render->model_Create(model);
        renderable.invisible=false;
        renderable.hud=false;
        if(renderable.visual) {
            if(auto* k=renderable.visual->dcast_PKinematics()) {
                k->Callback(nullptr,nullptr);
                const auto count=k->LL_BoneCount();
                if(count>0 && count<=64) {
                    const u64 mask=count==64?~u64(0):(u64(1)<<count)-1;
                    k->LL_SetBonesVisible(mask);
                }
                k->CalculateBones_Invalidate();
            }
            if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()) {
                anim->SetUpdateTracksCalback(nullptr);
                anim->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~Proxy() override { spatial_unregister(); }
    IRenderable* dcast_Renderable() override { return this; }
    void renderable_Render(u32 context, IRenderable* root) override {
        if(renderable.visual && !renderable.invisible) {
            GEnv.Render->add_Visual(context,root?root:this,renderable.visual,renderable.xform);
            submissions.fetch_add(1,std::memory_order_relaxed);
        }
    }
    bool update(const native::RemoteView& view,const Fvector& observer) {
        if(!renderable.visual) return false;
        const auto& p=view.position; const auto& d=view.look;
        if(d[0]*d[0]+d[2]*d[2]>0.0001f) heading=std::atan2(d[0],d[2]);
        renderable.xform.rotateY(heading);
        renderable.xform.c.set(p[0],p[1],p[2]);
        spatial.sphere.P.set(p[0],p[1]+0.9f,p[2]);
        spatial.sphere.R=2.f;
        if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()) {
            if(!initialized || moving!=view.moving) {
                const char* override_cycle=std::getenv(view.moving?"OXRMP_MOVE_CYCLE":"OXRMP_IDLE_CYCLE");
                const char* standard=view.moving?"norm_walk_fwd_0":"norm_idle_0";
                const bool legs=play(anim,override_cycle,initialized) || play(anim,standard,initialized)
                    || play(anim,"norm_idle_0",initialized);
                const bool torso=play(anim,"norm_torso_0_aim_0",initialized);
                const bool head=play(anim,"head_idle_0",initialized);
                Msg("OXRMP: cycles id=%llu moving=%d legs=%d torso=%d head=%d",
                    static_cast<unsigned long long>(view.id),int(view.moving),int(legs),int(torso),int(head));
            }
            anim->UpdateTracks();
        }
        auto* k=renderable.visual->dcast_PKinematics();
        if(k) k->CalculateBones();
        if(!initialized || !spatial.node_ptr) spatial_register(); else spatial_move();
        // An unsuccessful sector lookup must not permanently hide a stationary model.
        if(spatial.sector_id==IRender_Sector::INVALID_SECTOR_ID)
            spatial.type |= STYPEFLAG_INVALIDSECTOR;
        const auto now=Clock::now();
        if(!initialized || now-last_report>=std::chrono::seconds(2)) {
            const auto rendered=submissions.exchange(0,std::memory_order_relaxed);
            const auto& center=spatial.sphere.P;
            const float distance=observer.distance_to(center);
            Msg("OXRMP: render diagnostic id=%llu distance=%.2f registered=%d sector_valid=%d bones=%u/%u submissions=%u",
                static_cast<unsigned long long>(view.id),distance,int(spatial.node_ptr!=nullptr),
                int(spatial.sector_id!=IRender_Sector::INVALID_SECTOR_ID),
                k?static_cast<unsigned>(k->LL_VisibleBoneCount()):0u,
                k?static_cast<unsigned>(k->LL_BoneCount()):0u,rendered);
            last_report=now;
        }
        initialized=true; moving=view.moving; return true;
    }
};
inline std::map<std::uint64_t,std::unique_ptr<Proxy>>& proxies() {
    static std::map<std::uint64_t,std::unique_ptr<Proxy>> items;
    return items;
}
inline std::string& source_model() { static std::string model; return model; }
inline void clear() { proxies().clear(); source_model().clear(); }
inline void update(const char* model,const Fvector& observer) {
    if(!model || !*model || !g_pGamePersistent || !g_pGamePersistent->SpatialSpace.m_root || !GEnv.Render) { clear(); return; }
    if(source_model()!=model) { clear(); source_model()=model; }
    const auto views=native::visible();
    auto& items=proxies();
    for(auto it=items.begin();it!=items.end();) {
        bool seen=false; for(const auto& v:views) if(v.id==it->first) { seen=true; break; }
        if(!seen) { Msg("OXRMP: visual proxy removed for %llu",static_cast<unsigned long long>(it->first)); it=items.erase(it); } else ++it;
    }
    for(const auto& v:views) {
        auto& item=items[v.id];
        const bool created=!item;
        if(created) item=std::make_unique<Proxy>(model);
        if(!item->update(v,observer)) {
            Msg("OXRMP: visual proxy initialization failed for %llu",static_cast<unsigned long long>(v.id));
            items.erase(v.id);
        } else if(created) {
            Msg("OXRMP: visual proxy created for %llu model=%s",static_cast<unsigned long long>(v.id),model);
        }
    }
}
}

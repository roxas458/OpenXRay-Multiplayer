#pragma once
// Included only in the pinned OpenXRay xrGame translation unit.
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

namespace oxrmp::visual {
class Proxy final : public SpatialBase, public RenderableBase {
    bool initialized=false, moving=false;
    float heading=0;
public:
    explicit Proxy(IRenderVisual* model):SpatialBase(g_pGamePersistent->SpatialSpace) {
        spatial.type |= STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Duplicate(model);
        if(renderable.visual) {
            // Do not keep callbacks to a local actor copied by the model pool.
            if(auto* k=renderable.visual->dcast_PKinematics()) { k->Callback(nullptr,nullptr); }
            if(auto* k=renderable.visual->dcast_PKinematicsAnimated()) {
                k->SetUpdateTracksCalback(nullptr);
                k->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~Proxy() override { spatial_unregister(); }
    IRenderable* dcast_Renderable() override { return this; }
    void renderable_Render(u32 context, IRenderable* root) override {
        if(renderable.visual && !renderable.invisible)
            GEnv.Render->add_Visual(context,root?root:this,renderable.visual,renderable.xform);
    }
    bool update(const native::RemoteView& view) {
        if(!renderable.visual) return false;
        const auto& p=view.position; const auto& d=view.look;
        if(d[0]*d[0]+d[2]*d[2]>0.0001f) heading=std::atan2(d[0],d[2]);
        renderable.xform.rotateY(heading);
        renderable.xform.c.set(p[0],p[1],p[2]);
        spatial.sphere.P.set(p[0],p[1]+0.9f,p[2]);
        spatial.sphere.R=2.f;
        if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()) {
            if(!initialized || moving!=view.moving) {
                // Optional local animation names; absent/unknown cycles are not forced.
                const char* cycle=std::getenv(view.moving?"OXRMP_MOVE_CYCLE":"OXRMP_IDLE_CYCLE");
                if(cycle && *cycle) {
                    auto motion=anim->ID_Cycle_Safe(cycle);
                    if(motion.valid()) anim->PlayCycle(motion,TRUE);
                }
            }
            anim->UpdateTracks();
        }
        if(auto* k=renderable.visual->dcast_PKinematics()) k->CalculateBones();
        if(!initialized || !spatial.node_ptr) spatial_register(); else spatial_move();
        initialized=true; moving=view.moving; return true;
    }
};
inline std::map<std::uint64_t,std::unique_ptr<Proxy>>& proxies() {
    static std::map<std::uint64_t,std::unique_ptr<Proxy>> items;
    return items;
}
inline IRenderVisual*& source_model() { static IRenderVisual* model=nullptr; return model; }
inline void clear() { proxies().clear(); source_model()=nullptr; }
inline void update(IRenderVisual* local) {
    if(!local || !g_pGamePersistent || !g_pGamePersistent->SpatialSpace.m_root || !GEnv.Render) { clear(); return; }
    if(local!=source_model()) { clear(); source_model()=local; }
    const auto views=native::visible();
    auto& items=proxies();
    for(auto it=items.begin();it!=items.end();) {
        bool seen=false; for(const auto& v:views) if(v.id==it->first) { seen=true; break; }
        if(!seen) { Msg("OXRMP: visual proxy removed for %llu",static_cast<unsigned long long>(it->first)); it=items.erase(it); } else ++it;
    }
    for(const auto& v:views) {
        auto& item=items[v.id];
        const bool created=!item;
        if(created) item=std::make_unique<Proxy>(local);
        if(!item->update(v)) {
            Msg("OXRMP: visual proxy initialization failed for %llu",static_cast<unsigned long long>(v.id));
            items.erase(v.id);
        } else if(created) {
            Msg("OXRMP: visual proxy created for %llu",static_cast<unsigned long long>(v.id));
        }
    }
}
}

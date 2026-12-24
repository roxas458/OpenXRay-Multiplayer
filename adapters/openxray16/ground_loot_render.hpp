#pragma once
#include "ground_loot_tracking.hpp"
#include "ground_target_native.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/appearance.hpp"
#include "ground_loot_spatial.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include <chrono>
#include <map>
#include <memory>
#include <set>
#include <utility>
namespace oxrmp::ground_render {
// No CGameObject, Level.Objects registration, A-Life entry, physics shell or
// pickup handler. Only the owner retains the single real inventory object.
class Mesh final:public SpatialBase,public RenderableBase {
public:
    explicit Mesh(const std::string& model):SpatialBase(g_pGamePersistent->SpatialSpace) {
        spatial.type|=STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Create(model.c_str());
        if(renderable.visual) if(auto* bones=renderable.visual->dcast_PKinematics()) bones->CalculateBones();
    }
    ~Mesh() override {spatial_unregister();} // RenderableBase owns the model
    IRenderable* dcast_Renderable() override {return this;}
    void renderable_Render(u32 context,IRenderable* root) override {
        if(renderable.visual) GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
    }
    bool place(const Fvector& at) {
        if(!renderable.visual) return false;
        renderable.xform.c=at;
        auto& vis=renderable.visual->getVisData();
        return place_bounds(*this,renderable.xform,vis.box,vis.sphere) && spatial.node_ptr;
    }
};
using Clock=std::chrono::steady_clock;
inline std::string resolve(std::uint64_t section) {
    const char* name=ground_loot::local_section(section);
    if(!name || !pSettings || !pSettings->section_exist(name) || !pSettings->line_exist(name,"visual")) return {};
    const char* entry=pSettings->r_string(name,"visual");
    auto mesh=normalize_model(entry?entry:"");if(mesh.empty())return {};
    string_path file;const auto path=mesh+".ogf";
    return FS.exist(file,"$game_meshes$",path.c_str())?mesh:std::string{};
}
class Pool {
    using Key=std::pair<std::uint64_t,std::uint32_t>;
    struct Entry {
        std::uint64_t section{}; std::unique_ptr<Mesh> mesh; Clock::time_point retry{};
    };
    std::map<Key,Entry> visuals_;
public:
    void clear(){visuals_.clear();ground_target_native::clear();}
    void show(const std::vector<ground_loot::OwnedDrop>& foreign,const Fvector& eye,std::uint64_t self,Clock::time_point now) {
        if(!GEnv.Render || !g_pGamePersistent) {clear();return;}
        std::set<Key> desired;std::vector<ground_target_native::Visible> nearby;
        for(const auto& view:foreign) {
            const auto& d=view.item;
            if(!ground_tracking::foreign(view.owner,self,d.token) || !ground_loot::allowed(d.section))continue;
            Fvector at;at.set(d.position[0]*0.01f,d.position[1]*0.01f,d.position[2]*0.01f);
            if(eye.distance_to_sqr(at)>120.f*120.f)continue;
            const Key key{view.owner,d.token};
            if(!desired.insert(key).second)continue;
            auto& e=visuals_[key];
            if(e.section!=d.section) {e=Entry{};e.section=d.section;}
            if(!e.mesh && now>=e.retry) {
                const bool first=e.retry==Clock::time_point{};
                e.retry=now+std::chrono::seconds(3);
                const auto model=resolve(d.section);
                if(!model.empty()) {
                    auto m=std::make_unique<Mesh>(model);
                    if(m->renderable.visual)e.mesh=std::move(m);
                }
                if(first) Msg("OXRMP: ground projection owner=%llu token=%u section=%s mesh_loaded=%d",
                    static_cast<unsigned long long>(view.owner),static_cast<unsigned>(d.token),
                    ground_loot::local_section(d.section),static_cast<int>(bool(e.mesh)));
            }
            if(e.mesh&&e.mesh->place(at)&&eye.distance_to_sqr(at)<=36.f){
                ground_target_native::Visible v;v.owner=view.owner;v.token=d.token;v.section=d.section;
                if(target_bounds(*e.mesh,e.mesh->renderable.xform,e.mesh->renderable.visual->getVisData().box,v))nearby.push_back(v);
            }
        }
        ground_tracking::prune(visuals_,desired);
        ground_target_native::publish(nearby,now);
    }
};
}

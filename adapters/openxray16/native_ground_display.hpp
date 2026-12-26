#pragma once
#include "ground_loot_spatial.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include <atomic>
#include "corpse_rig_native.hpp"
#include "oxrmp/native_ground_scene.hpp"
#include "oxrmp/appearance.hpp"
#include <chrono>
#include <map>
#include <memory>
#include <set>

namespace oxrmp::native_ground_display {
class Mesh final:public SpatialBase,public RenderableBase {
    std::atomic<std::uint64_t>& submitted_;
public:
    Mesh(const std::string& local,std::atomic<std::uint64_t>& submitted):SpatialBase(g_pGamePersistent->SpatialSpace),submitted_(submitted){
        spatial.type|=STYPE_RENDERABLE;renderable.visual=GEnv.Render->model_Create(local.c_str());
        if(renderable.visual){
            if(auto* a=renderable.visual->dcast_PKinematicsAnimated()){a->SetUpdateTracksCalback(nullptr);a->SetBlendDestroyCallback(nullptr);}
            if(auto* k=renderable.visual->dcast_PKinematics()){k->Callback(nullptr,nullptr);k->CalculateBones();}
        }
    }
    ~Mesh()override{spatial_unregister();}
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(renderable.visual){GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            if(root==this)submitted_.fetch_add(1,std::memory_order_relaxed);}
    }
    bool place(const Fmatrix& transform){
        if(!renderable.visual)return false;
        renderable.xform=transform;
        const auto& vis=renderable.visual->getVisData();
        return ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere)&&spatial.node_ptr;
    }
};
inline std::string resolve(std::uint64_t section){
    const auto* key=ground_loot::local_section(section);
    if(!key||!pSettings||!pSettings->section_exist(key)||!pSettings->line_exist(key,"visual")||!pSettings->line_exist(key,"class")||
       (pSettings->line_exist(key,"quest_item")&&pSettings->r_bool(key,"quest_item"))||
       FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
    const auto* value=pSettings->r_string(key,"visual");const auto mesh=normalize_model(value?value:"");
    if(mesh.empty())return {};
    string_path file;return FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str())?mesh:std::string{};
}
// Actual host stock ground observations only. This class constructs renderer
// Mesh instances, not stock inventory objects or any local pickup target.
class Pool final {
    using Clock=std::chrono::steady_clock;
    struct Entry{std::uint64_t section{},model{};std::unique_ptr<Mesh> mesh;native_ground_scene::VisualTrack track;Clock::time_point retry{};};
    std::atomic<std::uint64_t> submitted_{0};
    bool reported_=false;std::map<std::uint32_t,Entry> entries_;
    std::optional<native_npc_identity::Scope> scope_;
public:
    void clear(){entries_.clear();scope_.reset();submitted_.store(0,std::memory_order_relaxed);reported_=false;}
    void update(const native_ground_scene::View& view,const Fvector& eye,const Fbox& bounds,unsigned& created){
        if(!view||!GEnv.Render||!g_pGamePersistent||!pSettings){clear();return;}
        if(!scope_||!native_npc_identity::same_owner(*scope_,view->scope)){clear();scope_=view->scope;}
        const auto now=Clock::now();std::set<std::uint32_t> seen;
        for(const auto& row:view->rows){
            // Withheld model is an actual identity without enough visual
            // evidence. Do not retain its last mesh when evidence disappears.
            if(!row.visual)continue;
            const Fvector at=Fvector().set(row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f);
            if(!bounds.contains(at)||eye.distance_to_sqr(at)>120.f*120.f)continue;
            if(!seen.insert(row.token).second)continue;
            auto& e=entries_[row.token];
            if(e.section!=row.section||e.model!=row.visual->model){e=Entry{};e.section=row.section;e.model=row.visual->model;}
            if(!e.track.accept(row,now))continue;
            const auto shown=e.track.sample(now);if(!shown||!shown->visual)continue;
            Fmatrix transform;const Fvector display=Fvector().set(shown->cm[0]*.01f,shown->cm[1]*.01f,shown->cm[2]*.01f);
            if(!corpse_pose::native_rig::matrix(shown->visual->q,display,transform)){e.mesh.reset();continue;}
            if(!e.mesh&&created<2&&now>=e.retry){
                e.retry=now+std::chrono::seconds(2);
                const auto model=resolve(e.section);
                // The host supplies only the fingerprint. The actual local
                // section config must resolve exactly the same installed OGF.
                if(!model.empty()&&model_id(model)==e.model){
                    auto mesh=std::make_unique<Mesh>(model,submitted_);++created;
                    if(mesh->renderable.visual)e.mesh=std::move(mesh);
                }
            }
            if(e.mesh&&!e.mesh->place(transform))e.mesh.reset();
        }
        for(auto it=entries_.begin();it!=entries_.end();)if(!seen.count(it->first))it=entries_.erase(it);else ++it;
        if(!reported_&&submitted_.load(std::memory_order_relaxed)){reported_=true;Msg("OXRMP: first actual host ground model native main-pass submission");}
    }
    // Current verified visual identity only, no stock pickup target or
    // native object ID. Caller's exact mesh ray determines a HUD label.
    template<class Row>bool registered_targets(Row&& row)const{
        for(const auto& [id,e]:entries_)if(e.mesh&&e.mesh->spatial.node_ptr&&
            !row(id,e.section,e.mesh.get()))return false;
        return true;
    }
    template<class Row>bool registered(Row&& row)const{
        for(const auto& [id,e]:entries_)if(e.mesh&&!row(id,e.model,e.mesh.get()))return false;
        return true;
    }
};
}

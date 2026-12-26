#pragma once
#include "oxrmp/native_world_props.hpp"
#include "ground_loot_spatial.hpp"
#include "corpse_rig_native.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include <atomic>
#include <chrono>
namespace oxrmp::native_world_props {
// No stock CGameObject, collision, scripted state or pick permission. Only a
// local renderer model driven by the exact installed host rig fingerprint.
class Mesh final:public SpatialBase,public RenderableBase {
    corpse_pose::native_rig::Override pose_;
    std::atomic<std::uint64_t>& submitted_;bool ready_=false,bound_=false;
public:
    Mesh(const std::string& path,std::atomic<std::uint64_t>& count):SpatialBase(g_pGamePersistent->SpatialSpace),submitted_(count){
        spatial.type|=STYPE_RENDERABLE;renderable.visual=GEnv.Render->model_Create(path.c_str());
    }
    ~Mesh()override{spatial_unregister();pose_.clear();}
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(ready_&&renderable.visual){GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            if(root==this)submitted_.fetch_add(1,std::memory_order_relaxed);}
    }
    bool place(const corpse_pose::Snapshot& row){
        ready_=false;
        auto* k=renderable.visual?renderable.visual->dcast_PKinematics():nullptr;
        if(!k||!corpse_pose::native_rig::root_matrix(row,renderable.xform)||
           !(bound_?pose_.refresh(*k,row):pose_.bind(*k,row))){spatial_unregister();return false;}
        bound_=true;
        // Only our detached local rig, no host simulation or stock animation.
        k->CalculateBones(TRUE);if(!pose_.verify(row)){spatial_unregister();return false;}
        const auto& vis=renderable.visual->getVisData();
        ready_=ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere,ground_render::BoundsKind::physical_prop)&&spatial.node_ptr;return ready_;
    }
};
class Models final{
    std::map<std::uint64_t,std::string> files_;bool built_=false;
public:
    void clear(){files_.clear();built_=false;}
    std::string get(std::uint64_t hash){
        if(!built_){
            if(!FS.path_exist("$game_meshes$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
            built_=true;std::size_t budget=32768;
            for(const auto* root:model_roots){
                auto* files=FS.file_list_open("$game_meshes$",root,FS_ListFiles);if(!files)continue;
                struct Close {decltype(files) p;~Close(){FS.file_list_close(p);}} close{files};
                if(files->size()>budget){files_.clear();return {};}budget-=files->size();
                for(const char* leaf:*files){if(!leaf)continue;std::string path(leaf);if(path.size()<5||path.substr(path.size()-4)!=".ogf")continue;
                    const auto name=model(std::string(root)+path);if(name.empty())continue;
                    const auto h=model_id(name);auto it=files_.emplace(h,name);if(!it.second&&it.first->second!=name)it.first->second.clear();}
            }
        }
        const auto it=files_.find(hash);return it==files_.end()?std::string{}:it->second;
    }
};
class Pool final {
    struct Entry{std::optional<Row> previous;Track track;std::unique_ptr<Mesh> mesh;Clock::time_point retry{};};
    std::atomic<std::uint64_t> submitted_{0};bool reported_=false;
    std::map<std::uint64_t,Entry> entries_;std::optional<Scope> scope_;Models models_;
public:
    void clear(){entries_.clear();scope_.reset();models_.clear();submitted_.store(0,std::memory_order_relaxed);reported_=false;}
    void update(const View& view,const Fvector& eye,const Fbox& bounds,unsigned& created){
        if(!view||!GEnv.Render||!g_pGamePersistent||!valid(view->rows,max_rows)){entries_.clear();return;}
        if(!scope_||!native_npc_identity::same_owner(*scope_,view->scope)){clear();scope_=view->scope;}
        const auto now=Clock::now();std::set<std::uint64_t> seen;
        for(const auto& row:view->rows){
            const auto& p=row.pose;const Fvector at=Fvector().set(p.root_cm[0]*.01f,p.root_cm[1]*.01f,p.root_cm[2]*.01f);
            if(!bounds.contains(at)||eye.distance_to_sqr(at)>22500.f)continue;
            if(!seen.insert(p.id).second)continue;auto& e=entries_[p.id];
            if(e.previous&&!same_layout(*e.previous,row))e=Entry{};
            if(!e.track.accept(row,now))continue;
            if(!e.mesh&&created<2&&now>=e.retry){e.retry=now+std::chrono::seconds(2);
                const auto path=models_.get(p.model);string_path file;
                if(!path.empty()&&model_id(path)==p.model&&FS.exist(file,"$game_meshes$",(path+".ogf").c_str())){e.mesh=std::make_unique<Mesh>(path,submitted_);++created;}}
            const auto shown=e.track.sample(now);
            if(e.mesh&&shown&&(!e.previous||!(*e.previous==*shown))){
                if(e.mesh->place(shown->pose))e.previous=*shown;else{e.mesh.reset();e.previous.reset();}}
        }
        for(auto it=entries_.begin();it!=entries_.end();)if(!seen.count(it->first))it=entries_.erase(it);else ++it;
        if(!reported_&&submitted_.load(std::memory_order_relaxed)){reported_=true;Msg("OXRMP: first actual canonical host physical prop native main-pass submission");}
    }
    template<class RowFn>bool registered(RowFn&& visit)const{
        for(const auto& [id,e]:entries_)if(e.mesh&&e.previous&&!visit(id,e.previous->pose.model,e.mesh.get()))return false;return true;
    }
};
}

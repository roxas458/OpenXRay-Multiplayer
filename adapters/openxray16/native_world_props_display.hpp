#pragma once
#include "oxrmp/world_prop_model_catalog.hpp"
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
    LocalModelCatalog catalog_;
public:
    static bool current(){
        return FS.path_exist("$game_meshes$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
    }
    void clear(){catalog_.clear();}
    void withdraw(Clock::time_point now){catalog_.withdraw(now);}
    std::string get(std::uint64_t hash){
        if(!current()){clear();return {};}
        const auto now=Clock::now();
        const auto path=catalog_.get(hash,now,[](const auto& offer){
            // A complete actual root-folder census proves which optional
            // model roots are absent. A null present-root list is failure,
            // not evidence that it is empty.
            auto* folders=FS.file_list_open("$game_meshes$","",FS_ListFolders|FS_RootOnly);if(!folders)return false;
            struct Close {decltype(folders) p;~Close(){FS.file_list_close(p);}} close{folders};
            if(folders->size()>LocalModelCatalog::max_folders)return false;
            for(const char* folder:*folders)if(!folder||!offer(folder))return false;
            return current();
        },[](const char* root,std::size_t remaining,const auto& offer){
            auto* files=FS.file_list_open("$game_meshes$",root,FS_ListFiles);if(!files)return false;
            struct Close {decltype(files) p;~Close(){FS.file_list_close(p);}} close{files};
            if(files->size()>remaining)return false;
            for(const char* leaf:*files)if(!leaf||!offer(leaf))return false;
            return current();
        });
        if(!current()){clear();return {};}
        if(path.empty())return {};
        string_path file;
        if(model_id(path)!=hash||!FS.exist(file,"$game_meshes$",(path+".ogf").c_str())||!current()){
            catalog_.withdraw(now);return {};
        }
        return path;
    }
};
class Pool final {
    struct Entry{std::optional<Row> previous;Track track;std::unique_ptr<Mesh> mesh;Clock::time_point retry{};};
    std::atomic<std::uint64_t> submitted_{0};bool reported_=false;
    std::map<std::uint64_t,Entry> entries_;std::optional<Scope> scope_;Models models_;
public:
    void clear(){entries_.clear();scope_.reset();models_.clear();submitted_.store(0,std::memory_order_relaxed);reported_=false;}
    // A renderer cadence may skip the prop creation lane. Withdrawal never
    // waits for that budget: absent/replaced/expired actual source is hidden
    // on every owner frame before native spatial rows are published.
    void withdraw_missing(const View& view){
        if(!view||!scope_||!native_npc_identity::same_owner(*scope_,view->scope)){entries_.clear();return;}
        for(auto it=entries_.begin();it!=entries_.end();){
            const auto row=std::lower_bound(view->rows.begin(),view->rows.end(),it->first,
                [](const auto& a,std::uint64_t id){return a.pose.id<id;});
            if(row==view->rows.end()||row->pose.id!=it->first||
               (it->second.previous&&!same_layout(*it->second.previous,*row)))it=entries_.erase(it);else ++it;
        }
    }
    void update(const View& view,const Fvector& eye,const Fbox& bounds,unsigned& created){
        if(!view||!GEnv.Render||!g_pGamePersistent||!valid(view->rows,max_rows)){entries_.clear();return;}
        if(!Models::current()){clear();return;}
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
                if(!path.empty()){
                    if(model_id(path)==p.model&&FS.exist(file,"$game_meshes$",(path+".ogf").c_str())&&Models::current()){
                        e.mesh=std::make_unique<Mesh>(path,submitted_);++created;
                    }else models_.withdraw(now);
                }}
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

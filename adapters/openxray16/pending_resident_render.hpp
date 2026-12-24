#pragma once
#include "pending_resident_display.hpp"
#include "oxrmp/appearance.hpp"
#include "actor_spatial.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"

namespace oxrmp::resident {
class PendingMesh final:public SpatialBase,public RenderableBase {
    bool initialized_{},moving_{};Direction direction_=Direction::forward;
public:
    explicit PendingMesh(const std::string& local):SpatialBase(g_pGamePersistent->SpatialSpace){
        spatial.type=STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Create(local.c_str());
        if(renderable.visual){
            if(auto* bones=renderable.visual->dcast_PKinematics())bones->Callback(nullptr,nullptr);
            if(auto* a=renderable.visual->dcast_PKinematicsAnimated()){
                a->SetUpdateTracksCalback(nullptr);a->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~PendingMesh()override{spatial_unregister();}
    IRenderable* dcast_Renderable()override{return this;}
    bool loaded()const{return renderable.visual&&renderable.visual->dcast_PKinematics();}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(renderable.visual)GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
    }
    bool place(const observer_control::Presentation& row){
        if(!row.lease.alive()||!loaded())return false;
        const auto yaw=row.pose.yaw*static_walk::rad;
        const auto s=std::sin(yaw),c=std::cos(yaw);
        renderable.xform.identity();
        renderable.xform.i.set(c,0,-s);renderable.xform.k.set(s,0,c);
        renderable.xform.c.set(row.pose.position[0]*.01f,row.pose.position[1]*.01f,row.pose.position[2]*.01f);
        if(!Level().ObjectSpace.GetBoundingVolume().contains(renderable.xform.c))return false;
        if(auto* a=renderable.visual->dcast_PKinematicsAnimated()){
            if(!initialized_||moving_!=row.moving||direction_!=row.direction){
                const auto* suffix=row.direction==Direction::backward?"back":row.direction==Direction::left?"ls":row.direction==Direction::right?"rs":"fwd";
                const std::string walking=std::string("norm_walk_")+suffix+"_0";
                for(const char* cycle:{row.moving?walking.c_str():"norm_idle_0","norm_idle_0","idle_0"}){
                    const auto id=a->ID_Cycle_Safe(cycle);if(id.valid()){a->PlayCycle(id,initialized_?TRUE:FALSE);break;}
                }
            }
            a->UpdateTracks();
        }
        renderable.visual->dcast_PKinematics()->CalculateBones();
        auto& vis=renderable.visual->getVisData();
        visual::prepare_actor_bounds(vis.box,vis.sphere);
        visual::sync_actor_spatial(*this,renderable.xform,vis.sphere);
        initialized_=true;moving_=row.moving;direction_=row.direction;return true;
    }
};
class PendingRender final{
    observer_control::DisplayBook<PendingMesh> models_;
public:
    void clear(){models_.clear();}
    void update(CActor& actor,const std::vector<observer_control::Presentation>& rows){
        if(rows.empty()||!g_pGameLevel||!g_pGamePersistent||!g_pGamePersistent->SpatialSpace.m_root||
           !GEnv.Render||GEnv.isDedicatedServer||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$")){
            clear();return;
        }
        // Only the installed default local actor outfit. No peer paths,
        // personal equipment or stock CActor/entity is created.
        const auto base=actor.GetDefaultVisualOutfit();
        auto model=normalize_model(base.c_str()?base.c_str():"");
        string_path path;const auto file=model+".ogf";
        if(model.rfind("actors\\",0)!=0||!FS.exist(path,"$game_meshes$",file.c_str()))model.clear();
        models_.sync(rows,model,[](const std::string& name){
            auto mesh=std::make_unique<PendingMesh>(name);return mesh->loaded()?std::move(mesh):nullptr;
        },[](PendingMesh& mesh,const observer_control::Presentation& row){return mesh.place(row);});
    }
};
}

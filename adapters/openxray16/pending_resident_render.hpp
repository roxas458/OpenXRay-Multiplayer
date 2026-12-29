#pragma once
#include "pending_resident_display.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/actor_bounds.hpp"
#include "actor_spatial.hpp"
#include "oxrmp/native_combat.hpp"
#include "visual_overlay_native.hpp"
#include "held_visual.hpp"
#include "gadget_visual.hpp"
#include "corpse_rig_native.hpp"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"

namespace oxrmp::resident {
class PendingMesh final:public SpatialBase,public RenderableBase {
    bool initialized_{},moving_{},observed_action_{},combat_seen_{};Direction direction_=Direction::forward;
    visual_overlay::Playback observed_;held::Visual held_;
    loadout::GadgetVisual detector_{loadout::Gadget::detector};
    bool frame_local_{};u32 visible_frame_=u32(-1);
    corpse_pose::native_rig::Override exact_pose_;
    std::uint64_t exact_step_{};lifetime::Mark exact_role_;
    std::optional<observer_control::Lease> exact_lease_;
    static void walk_cycle(IKinematicsAnimated& animation,bool moving,Direction direction,bool initialized){
        const auto* suffix=direction==Direction::backward?"back":direction==Direction::left?"ls":direction==Direction::right?"rs":"fwd";
        const std::string walking=std::string("norm_walk_")+suffix+"_0";
        for(const char* cycle:{moving?walking.c_str():"norm_idle_0","norm_idle_0","idle_0"}){
            const auto id=animation.ID_Cycle_Safe(cycle);if(id.valid()){animation.PlayCycle(id,initialized?TRUE:FALSE);break;}
        }
    }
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
        if(renderable.visual&&(!frame_local_||visible_frame_==Device.dwFrame)&&
           (!exact_step_||(exact_role_.alive()&&exact_lease_&&exact_lease_->alive()))){
            GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);held_.submit(context,root);detector_.submit(context,root);
        }
    }
    bool place(const observer_control::Presentation& row){
        if(!observer_control::valid_presentation(row)||!loaded()||(initialized_&&frame_local_!=row.frame_local))return false;
        frame_local_=row.frame_local; // current owner frame is mandatory for authenticated roles
        const auto yaw=row.pose.yaw*static_walk::rad;
        const auto s=std::sin(yaw),c=std::cos(yaw);
        renderable.xform.identity();
        renderable.xform.i.set(c,0,-s);renderable.xform.k.set(s,0,c);
        renderable.xform.c.set(row.pose.position[0]*.01f,row.pose.position[1]*.01f,row.pose.position[2]*.01f);
        if(!Level().ObjectSpace.GetBoundingVolume().contains(renderable.xform.c))return false;
        auto* bones=renderable.visual->dcast_PKinematics();
        if(row.actual){
            if(!row.role.alive()||!managed_avatar::valid(*row.actual,row.pose)||
               (exact_step_&&(!exact_role_.same(row.role)||!exact_lease_||!row.lease.same_lifetime(*exact_lease_)||row.actual->step<exact_step_)))return false;
            if(row.actual->step!=exact_step_){
                // This existing display does not animate a guessed proxy.
                // Copy the exact same-step actual native CActor skeleton onto
                // the installed matching rig. Stock CLBone recomputes render
                // transforms. No native actor or model pointer is borrowed.
                if(!corpse_pose::native_rig::root_matrix(row.actual->bones,renderable.xform)||
                   !exact_pose_.bind(*bones,row.actual->bones))return false;
                bones->CalculateBones(TRUE);if(!exact_pose_.verify(row.actual->bones))return false;
                exact_role_=row.role;exact_lease_=row.lease;exact_step_=row.actual->step;
            }else if(!corpse_pose::native_rig::root_matrix(row.actual->bones,renderable.xform))return false;
        }else{
            if(exact_step_)return false; // no fallback to legacy guessed gait after native admission
            if(auto* a=renderable.visual->dcast_PKinematicsAnimated()){
                if(!observed_action_&&(!initialized_||moving_!=row.moving||direction_!=row.direction))walk_cycle(*a,row.moving,row.direction,initialized_);
                a->UpdateTracks();
            }
            bones->CalculateBones();
        }
        auto& vis=renderable.visual->getVisData();
        visual::prepare_actor_bounds(vis.box,vis.sphere);
        visual::sync_actor_spatial(*this,renderable.xform,vis.sphere);
        try{detector_.update_exact(frame_local_?row.detector:party_gadget::Mount{},bones,renderable.xform,{},false,false);}
        catch(...){detector_.clear();}
        visible_frame_=Device.dwFrame;
        initialized_=true;moving_=row.moving;direction_=row.direction;return true;
    }
    // Query-only enclosing cylinder of this actual current registered
    // detached native avatar mesh. Not a collider or native actor pointer.
    std::optional<ActorBounds> managed_label_bounds(const observer_control::Lease& lease,const lifetime::Mark& role,std::uint64_t step){
        if((frame_local_&&visible_frame_!=Device.dwFrame)||!step||exact_step_!=step||!exact_role_.alive()||!exact_role_.same(role)||!exact_lease_||
           !exact_lease_->same_lifetime(lease)||!lease.alive()||!spatial.node_ptr||renderable_Invisible()||!loaded())return {};
        const auto& box=renderable.visual->getVisData().box;if(!box.is_valid())return {};
        Fbox world;world.xform(box,renderable.xform);if(!world.is_valid())return {};
        Fvector extent;world.getsize(extent);
        ActorBounds bounds{{(world.vMin.x+world.vMax.x)*.5f,world.vMin.y,(world.vMin.z+world.vMax.z)*.5f},
            .5f*std::hypot(extent.x,extent.z),extent.y};
        return bounds.valid()&&bounds.radius<=1.f&&bounds.height<=3.5f?std::optional<ActorBounds>(bounds):std::nullopt;
    }
    // Keep using this existing host private renderer mesh. The native actor
    // is still the separate actual source, never submitted a second time.
    void combat(const native_combat::ManagedSample* actual){
        if((frame_local_&&visible_frame_!=Device.dwFrame)||(exact_step_&&(!actual||actual->step!=exact_step_||!exact_role_.alive())))actual=nullptr;
        const bool observed_weapon=actual&&actual->held;
        if(!loaded()||(!observed_weapon&&!combat_seen_))return;
        combat_seen_=observed_weapon;
        auto* bones=renderable.visual->dcast_PKinematics();unsigned slot=0;
        try{if(actual&&actual->held)slot=held_.select(actual->held,bones,true,actual->addons,actual->stock.held_model,actual->stock.kind==visual_overlay::Kind::reload);else held_.hide();}
        catch(...){held_.hide();}
        const auto kind=actual&&slot&&actual->stock.clip?actual->stock.kind:visual_overlay::Kind::idle;
        const auto clip=kind!=visual_overlay::Kind::idle?actual->stock.clip:0;
        if(!exact_step_)if(auto* anim=renderable.visual->dcast_PKinematicsAnimated())if(observed_.accept(kind,clip)){
            const auto id=clip?visual_overlay::resolve_local_clip(*anim,clip,kind):MotionID{};
            observed_action_=id.valid();
            if(observed_action_)anim->PlayCycle(id,TRUE);else walk_cycle(*anim,moving_,direction_,initialized_);
            bones->CalculateBones_Invalidate();
        }
        // No second track advance or native actor animation/weapon callback.
        bones->CalculateBones();try{held_.position(bones,renderable.xform);}catch(...){held_.hide();}
    }
};
class PendingRender final{
    observer_control::DisplayBook<PendingMesh> models_;
public:
    void clear(){models_.clear();}
    template<class Visitor>void visit_label_meshes(Visitor&& visit){
        models_.visit_live([&](PendingMesh& mesh,const observer_control::Lease& lease,const std::string&){visit(mesh,lease);});
    }
    void apply_combat(const std::vector<native_combat::ManagedSample>& rows){
        try{
            if(!rows.empty())held::catalog().configure(pSettings,"actor");
            models_.visit_live([&](PendingMesh& mesh,const observer_control::Lease& lease,const std::string& model){
                const native_combat::ManagedSample* actual=nullptr;bool ambiguous=false;
                for(const auto& row:rows)if(row.lease.same_lifetime(lease)&&row.model==model_id(model)){
                    if(actual){ambiguous=true;break;}actual=&row;
                }
                mesh.combat(ambiguous?nullptr:actual);
            });
        }catch(...){models_.clear();}
    }
    void update(const CActor& actor,const std::vector<observer_control::Presentation>& rows){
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
            string_path local;
            if(normalize_model(name)!=name||name.rfind("actors\\",0)!=0||
               !FS.exist(local,"$game_meshes$",(name+".ogf").c_str()))return std::unique_ptr<PendingMesh>{};
            auto mesh=std::make_unique<PendingMesh>(name);return mesh->loaded()?std::move(mesh):nullptr;
        },[](PendingMesh& mesh,const observer_control::Presentation& row){return mesh.place(row);});
    }
};
}

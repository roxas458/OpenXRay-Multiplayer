#pragma once
// Owned explicitly by the verified serverless map stage. No autonomous scheduler,
// script, hitbox, AI, Level.Objects registration, control entity or stock spawn.
#include "oxrmp/endpoint.hpp"
#include "oxrmp/scene_motion.hpp"
#include "ground_loot_spatial.hpp"
#include "Level.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <set>

namespace oxrmp::remote_npc_display {
using Clock=std::chrono::steady_clock;
class Models final {
    std::map<std::uint64_t,std::string> files_;
    bool built_=false;
public:
    void clear(){files_.clear();built_=false;}
    std::string get(std::uint64_t id){
        if(!built_){
            if(!FS.path_exist("$game_meshes$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
            built_=true;
            // File names come from this already-mounted map's local VFS, not the network.
            for(const char* root:{"actors\\","monsters\\"}){
                auto* files=FS.file_list_open("$game_meshes$",root,FS_ListFiles);if(!files)continue;
                struct Close {decltype(files) p;~Close(){FS.file_list_close(p);}} close{files};
                if(files->size()>8192){files_.clear();return {};}
                for(const char* leaf:*files){
                    if(!leaf)continue;
                    std::string s(leaf);if(s.size()<5||s.substr(s.size()-4)!=".ogf")continue;
                    auto name=npc_scene::model(std::string(root)+s);if(name.empty())continue;
                    const auto h=model_id(name);auto it=files_.emplace(h,name);
                    if(!it.second&&it.first->second!=name)it.first->second.clear();
                }
            }
        }
        const auto it=files_.find(id);return it==files_.end()?std::string{}:it->second;
    }
};
class Mesh final:public SpatialBase,public RenderableBase {
    bool animated_=false,moving_=false;Direction moving_direction_=Direction::forward;std::atomic<std::uint64_t>& submitted_;
public:
    explicit Mesh(const std::string& local,std::atomic<std::uint64_t>& submitted):SpatialBase(g_pGamePersistent->SpatialSpace),submitted_(submitted){
        spatial.type|=STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Create(local.c_str());
        if(renderable.visual){
            if(auto* bones=renderable.visual->dcast_PKinematics())bones->Callback(nullptr,nullptr);
            if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()){
                anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~Mesh()override{spatial_unregister();} // RenderableBase releases this separate model instance
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(renderable.visual){
            GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            if(root==this)submitted_.fetch_add(1,std::memory_order_relaxed); // main-pass native submission, NOT visible pixels
        }
    }
    void hide(){spatial_unregister();}
    bool skeletal()const{return renderable.visual&&renderable.visual->dcast_PKinematics();}
    void place(const Fvector& position,float yaw,bool moving,Direction direction=Direction::forward){
        if(!renderable.visual)return;
        renderable.xform.identity();
        // Host sends atan2(forward.x,forward.z); form the basis explicitly so
        // that world yaw does not pick up a second sign flip from the renderer.
        const float s=std::sin(yaw),c=std::cos(yaw);
        renderable.xform.i.set(c,0,-s);renderable.xform.k.set(s,0,c);renderable.xform.c=position;
        if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()){
            if(!animated_||moving!=moving_||direction!=moving_direction_){
                const auto* suffix=direction==Direction::backward?"back":direction==Direction::left?"ls":direction==Direction::right?"rs":"fwd";
                const std::string walk=std::string("norm_walk_")+suffix+"_0";
                const char* cycles[]={moving?walk.c_str():"norm_idle_0",moving?"norm_walk_fwd_0":"stand_idle_0",moving?"walk_0":"idle_0","idle_0"};
                for(auto* cycle:cycles){auto motion=anim->ID_Cycle_Safe(cycle);
                    if(motion.valid()){anim->PlayCycle(motion,animated_?TRUE:FALSE);break;}}
                animated_=true;moving_=moving;moving_direction_=direction;
            }
            anim->UpdateTracks();
        }
        if(auto* bones=renderable.visual->dcast_PKinematics())bones->CalculateBones();
        const auto& vis=renderable.visual->getVisData();
        ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere);
    }
};
class Scene final {
    struct Entry {std::uint64_t model{};npc_scene::Track pose;std::unique_ptr<Mesh> mesh;};
    // Counter's lifetime strictly encloses all mesh references.
    std::atomic<std::uint64_t> submitted_{0},submitted_host_{0},submitted_companions_{0};
    std::map<std::uint64_t,Entry> pool_,companions_;Entry host_;Models models_;std::optional<bootstrap::Token> token_;lifetime::Mark link_;
    npc_scene::Track camera_track_;bool camera_valid_=false;
    std::uint64_t last_reported_=0,last_host_reported_=0,last_companion_reported_=0;
    void clear_presentation(){pool_.clear();companions_.clear();host_={};}
    bool native_safe()const{
        return g_pGameLevel&&g_pGamePersistent&&GEnv.Render&&!GEnv.isDedicatedServer&&Level().pLevel&&
           !FS.m_Flags.test(CLocatorAPI::flNeedRescan)&&FS.path_exist("$game_meshes$")&&!Level().Server&&!Level().game&&!Level().bReady&&
           !g_actor&&!Level().CurrentControlEntity()&&!Level().CurrentEntity()&&!Level().CurrentViewEntity()&&
           !(g_ai_space&&g_ai_space->get_alife());
    }
    bool bind(const Endpoint& peer,const bootstrap::Offer& verified){
        const auto live=peer.dropin_link_lifetime();const auto ticket=peer.dropin_offer();
        if(!native_safe()||!live.alive()||!ticket||!bootstrap::same(*ticket,verified)){clear();return false;}
        if(!token_||!(*token_==verified.token)||!link_.same(live)){clear();token_=verified.token;link_=live;}
        return true;
    }
    static Fvector position(const npc_scene::Pose& p){Fvector v;v.set(p.metres[0],p.metres[1],p.metres[2]);return v;}
    void update_host(const Endpoint& peer,const bootstrap::Offer& verified,Clock::time_point now,unsigned& created){
        const auto shot=peer.npc_host_view(verified);
        if(!shot){host_={};return;}
        const auto& h=shot->actor;const auto target=npc_scene::pose(h);
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        if(!bounds.contains(position(target))){host_={};return;}
        if(host_.model!=h.model&&host_.model)host_={};
        host_.pose.accept(shot->sequence,target,now);
        const auto p=host_.pose.sample(now);
        const auto& eye=Device.vCameraPosition;const std::array<float,3> camera{eye.x,eye.y,eye.z};
        if(!bounds.contains(position(p))||!npc_scene::host_body_visible(target,camera)||!npc_scene::host_body_visible(p,camera)){
            if(host_.mesh)host_.mesh->hide();return;
        }
        if(host_.model!=h.model){
            if(created>=2)return;
            host_.model=h.model;
            // Host player needs a local ACTOR mesh. No monsters/props and no
            // synthesized fallback outfit if the exact verified asset is absent.
            const auto path=npc_scene::host_model(models_.get(h.model));
            if(!path.empty()){string_path file;const auto asset=path+".ogf";
                if(FS.exist(file,"$game_meshes$",asset.c_str())){host_.mesh=std::make_unique<Mesh>(path,submitted_host_);++created;}}
        }
        if(host_.mesh)host_.mesh->place(position(p),p.yaw,host_.pose.moving(now));
    }
    void update_companions(const Endpoint& peer,const bootstrap::Offer& verified,Clock::time_point now,unsigned& created){
        const auto image=peer.observer_scene_view(verified);
        if(!image){companions_.clear();return;}
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();const auto& eye=Device.vCameraPosition;
        const std::array<float,3> camera{eye.x,eye.y,eye.z};
        std::set<std::uint64_t> seen;
        for(const auto& row:image->rows){
            // Distinct private-body identity, never share the ordinary NPC or
            // host mesh map. The receiver's own grant cannot be present.
            if(row.visual==image->grant)continue;
            const npc_scene::Pose target{{row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f},row.yaw*npc_scene::radians_per_cdeg,0};
            const auto p=position(target);
            if(!bounds.contains(p)||eye.distance_to_sqr(p)>22500.f)continue;
            seen.insert(row.visual);auto& e=companions_[row.visual];
            if(e.model!=row.model&&e.model)e={};
            e.pose.accept(image->sequence,target,now);
            const auto shown=e.pose.sample(now);
            if(!bounds.contains(position(shown))||!npc_scene::host_body_visible(shown,camera)){
                if(e.mesh)e.mesh->hide();continue;
            }
            if(e.model!=row.model){
                if(created>=2)continue;
                e.model=row.model;const auto path=npc_scene::host_model(models_.get(row.model));
                if(!path.empty()){string_path file;const auto asset=path+".ogf";
                    if(FS.exist(file,"$game_meshes$",asset.c_str())){
                        auto model=std::make_unique<Mesh>(path,submitted_companions_);++created;
                        if(model->skeletal())e.mesh=std::move(model);
                    }}
            }
            if(e.mesh)e.mesh->place(position(shown),shown.yaw,row.moving&&e.pose.moving(now),row.direction);
        }
        for(auto it=companions_.begin();it!=companions_.end();)if(!seen.count(it->first))it=companions_.erase(it);else ++it;
        const auto n=submitted_companions_.load(std::memory_order_relaxed);
        if(n&&!last_companion_reported_){Msg("OXRMP: observer first other private companion main-pass visual submission");last_companion_reported_=n;}
    }
    bool present_camera(const npc_scene::Pose& q){
        if(!Device.dwWidth||!Device.dwHeight){clear();return false;}
        const auto at=position(q);
        const float h=std::cos(q.pitch);
        Fvector direction,top,right;
        direction.set(h*std::sin(q.yaw),std::sin(q.pitch),h*std::cos(q.yaw));
        right.set(std::cos(q.yaw),0,-std::sin(q.yaw));top.crossproduct(direction,right);
        const float aspect=float(Device.dwHeight)/float(Device.dwWidth);
        if(!std::isfinite(aspect)||aspect<.1f||aspect>10.f){clear();return false;}
        Device.vCameraPosition=at;Device.vCameraDirection=direction;Device.vCameraTop=top;Device.vCameraRight=right;
        Device.fFOV=65.f;Device.fASPECT=aspect;
        Device.mView.build_camera_dir(at,direction,top);
        Device.mProject.build_projection(deg2rad(Device.fFOV),aspect,.1f,300.f);
        Device.mInvView.invert(Device.mView);
        Device.mFullTransform.mul(Device.mProject,Device.mView);
        Device.mInvFullTransform.invert_44(Device.mFullTransform);
        camera_valid_=true;return true;
    }
public:
    // clear BEFORE destroying the stage's SpatialSpace or unloading the renderer.
    void clear(){
        clear_presentation();models_.clear();token_.reset();link_={};camera_track_={};camera_valid_=false;
        last_reported_=0;last_host_reported_=0;last_companion_reported_=0;submitted_.store(0,std::memory_order_relaxed);submitted_host_.store(0,std::memory_order_relaxed);submitted_companions_.store(0,std::memory_order_relaxed);
    }
    // Main-thread frame stage only. Derive camera basis/matrices locally; no
    // remote float matrix, fov, clip planes, actor, inputs or stock Ready.
    bool apply_camera(const Endpoint& peer,const bootstrap::Offer& verified){
        if(!bind(peer,verified))return false;
        const auto shot=peer.npc_camera_view(verified);
        if(!shot||!Device.dwWidth||!Device.dwHeight){clear();return false;}
        const auto now=Clock::now();const auto p=npc_scene::pose(shot->pose);
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        if(!bounds.contains(position(p))){clear();return false;}
        camera_track_.accept(shot->sequence,p,now,2.f);
        const auto q=camera_track_.sample(now);
        const auto at=position(q);
        if(!bounds.contains(at)){clear();return false;}
        return present_camera(q);
    }
    // The observer-only transport does NOT supply host story camera frames.
    // Eye height is a fixed local presentation offset from authoritative foot
    // coordinates. No input prediction or interpolation through collision.
    bool apply_observer_camera(const Endpoint& peer,const bootstrap::Offer& verified){
        if(!bind(peer,verified))return false;
        const auto shot=peer.observer_control_view(verified);
        if(!shot||!shot->sequence||!companion_input::valid(shot->body)||
           shot->pitch<-8900||shot->pitch>8900){clear();return false;}
        npc_scene::Pose actual{{shot->body.position[0]*.01f,shot->body.position[1]*.01f,
                               shot->body.position[2]*.01f},shot->body.yaw*npc_scene::radians_per_cdeg,
                               shot->pitch*npc_scene::radians_per_cdeg};
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        auto foot=position(actual);actual.metres[1]+=1.55f;auto eye=position(actual);
        if(!bounds.contains(foot)||!bounds.contains(eye)){clear();return false;}
        Fvector start=foot;start.y+=.1f;Fvector up;up.set(0,1,0);collide::rq_result hit{};
        if(Level().ObjectSpace.RayPick(start,up,1.45f,collide::rqtStatic,hit,nullptr)){clear();return false;}
        return present_camera(actual);
    }
    void update(const Endpoint& peer,const bootstrap::Offer& verified){
        // Update before render, never from a renderer worker.
        if(!bind(peer,verified))return;
        if(!camera_valid_){clear_presentation();return;}
        const auto now=Clock::now();unsigned created=0;
        update_host(peer,verified,now,created);
        update_companions(peer,verified,now,created);
        const auto main=submitted_host_.load(std::memory_order_relaxed);
        if(main&&!last_host_reported_){Msg("OXRMP: spectator first native host player main-pass visual submission");last_host_reported_=main;}
        const auto rows=peer.npc_scene_view(verified);
        if(!rows){pool_.clear();return;}
        using Near=std::pair<float,const npc_scene::Row*>;
        std::vector<Near> nearby;const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        for(const auto& r:rows->rows){const auto p=position(npc_scene::pose(r));
            const float dist=Device.vCameraPosition.distance_to_sqr(p);
            if(dist<=150.f*150.f&&bounds.contains(p))nearby.emplace_back(dist,&r);}
        std::sort(nearby.begin(),nearby.end(),[](const Near& a,const Near& b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
        if(nearby.size()>32)nearby.resize(32);
        std::set<std::uint64_t> seen;for(const auto& n:nearby)seen.insert(n.second->id);
        for(auto it=pool_.begin();it!=pool_.end();)if(!seen.count(it->first))it=pool_.erase(it);else ++it;
        for(const auto& n:nearby){
            const auto& r=*n.second;auto& e=pool_[r.id];
            if(e.model!=r.model){
                // Model loads are expensive on modest PCs. Spread creation
                // over frame updates rather than stalling on a dense roster.
                if(e.mesh)e=Entry{};
                if(created>=2)continue;
                e.model=r.model;const auto path=models_.get(r.model);
                if(!path.empty()){string_path file;const auto asset=path+".ogf";
                    if(FS.exist(file,"$game_meshes$",asset.c_str())){e.mesh=std::make_unique<Mesh>(path,submitted_);++created;}}
            }
            if(!e.mesh)continue;
            e.pose.accept(rows->sequence,npc_scene::pose(r),now);
            const auto p=e.pose.sample(now);
            e.mesh->place(position(p),p.yaw,e.pose.moving(now));
        }
        // Useful for two-copy local acceptance: distinguish actual native
        // main-pass callbacks from receipt of a host NPC roster. No pixel claim.
        const auto n=submitted_.load(std::memory_order_relaxed);
        if(n&&last_reported_==0){
            Msg("OXRMP: spectator first native NPC main-pass visual submission");
            last_reported_=n;
        }
    }
    std::uint64_t main_pass_submissions()const noexcept{return submitted_.load(std::memory_order_relaxed);}
    std::uint64_t host_main_pass_submissions()const noexcept{return submitted_host_.load(std::memory_order_relaxed);}
};
}

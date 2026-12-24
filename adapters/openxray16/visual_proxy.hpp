#pragma once
// Included only in the pinned OpenXRay xrGame translation units.
#include "bridge.hpp"
#include "oxrmp/appearance.hpp"
#include "oxrmp/actor_bounds.hpp"
#include "oxrmp/actor_registry.hpp"
#include "oxrmp/contacts.hpp"
#include "native_query_body.hpp"
#include "xrEngine/IGame_Level.h"
#include "xrEngine/IRenderable.h"
#include "xrEngine/vis_common.h"
#include "actor_spatial.hpp"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrCDB/ISpatial.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "Include/xrRender/Kinematics.h"
#include <map>
#include <algorithm>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <string>
#include <atomic>
#include <chrono>
#include "held_visual.hpp"
#include "gadget_visual.hpp"
#include "remote_gaze.hpp"
#include "player_collision.hpp"

namespace oxrmp::visual {
class Proxy final : public SpatialBase, public RenderableBase {
    using Clock=std::chrono::steady_clock;
    bool initialized=false, legs_ready=false;
    gaze::Rig gaze_;
    held::Visual held_;unsigned previous_slot_=0;
    loadout::GadgetVisual detector_{loadout::Gadget::detector},torch_{loadout::Gadget::torch};
    Clock::time_point retry_cycles_at{};
    Motion previous_motion=Motion::idle;
    Direction previous_direction=Direction::forward;
    std::uint32_t played_action=0, active_action=0;
    std::string model_name;
    std::atomic<unsigned> submissions{0}; // main scene only, never shadow passes
    Clock::time_point last_report{};
    static const char* suffix(Direction direction) {
        switch(direction) {
            case Direction::backward: return "back";
            case Direction::left: return "ls";
            case Direction::right: return "rs";
            default: return "fwd";
        }
    }
    static std::string legs_cycle(Motion motion,Direction direction) {
        switch(motion) {
            case Motion::walk: return std::string("norm_walk_")+suffix(direction)+"_0";
            case Motion::run: return std::string("norm_run_")+suffix(direction)+"_0";
            case Motion::sprint:
                return direction==Direction::left?"norm_escape_ls_00":direction==Direction::right?"norm_escape_rs_00":"norm_escape_00";
            case Motion::crouch_idle: return "cr_idle_0";
            case Motion::crouch_walk: return std::string("cr_walk_")+suffix(direction)+"_0";
            case Motion::jump: return "norm_jump_begin";
            case Motion::fall: return "norm_jump_idle";
            case Motion::landing: return "norm_jump_end";
            case Motion::climb: return std::string("cl_run_")+suffix(direction)+"_0";
            default: return "norm_idle_0";
        }
    }
    static bool play(IKinematicsAnimated* anim,const char* cycle,bool mix) {
        if(!cycle || !*cycle) return false;
        const auto motion=anim->ID_Cycle_Safe(cycle);
        if(!motion.valid()) return false;
        anim->PlayCycle(motion,mix?TRUE:FALSE);
        return true;
    }
public:
    explicit Proxy(const char* model):SpatialBase(g_pGamePersistent->SpatialSpace),model_name(model) {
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
                gaze_.bind(*k);
                k->CalculateBones_Invalidate();
            }
            if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()) {
                anim->SetUpdateTracksCalback(nullptr);
                anim->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~Proxy() override { spatial_unregister(); if(renderable.visual) if(auto* k=renderable.visual->dcast_PKinematics()) gaze_.release(*k); }
    const std::string& model() const { return model_name; }
    bool loaded() const { return renderable.visual!=nullptr; }
    void inherit_action(const Proxy& previous) { played_action=previous.played_action; }
    IRenderable* dcast_Renderable() override { return this; }
    void renderable_Render(u32 context, IRenderable* root) override {
        if(renderable.visual && !renderable.invisible) {
            // Secondary (e.g. shadow) passes intentionally pass a null root.
            GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            held_.submit(context,root);detector_.submit(context,root);torch_.submit(context,root);
            if(root) submissions.fetch_add(1,std::memory_order_relaxed);
        }
    }
    bool update(const native::RemoteView& view,const Fvector& observer,bool light_budget) {
        if(!renderable.visual) return false;
        const auto& p=view.position;
        renderable.xform.rotateY(view.body_yaw);
        renderable.xform.c.set(p[0],p[1],p[2]);
        const bool fresh_action=view.action.sequence && view.action.sequence>played_action;
        const bool keep_action=view.action.sequence && view.action.sequence==active_action;
        const auto motion=(fresh_action || keep_action)?view.action.motion:view.motion;
        auto* k=renderable.visual->dcast_PKinematics();
        unsigned held_slot=0;
        try { held_slot=held_.select(view.health&&view.pose_age_s<=.75?view.equipment[static_cast<unsigned>(EquipmentSlot::held)]:0,k,view.detail.addons_known,view.detail.addons); }
        catch(...) { held_.hide(); }
        if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()) {
            const auto animation_now=Clock::now();
            if(!initialized || previous_motion!=motion || previous_direction!=view.direction || previous_slot_!=held_slot || fresh_action ||
                (!legs_ready && animation_now>=retry_cycles_at && !fresh_action && !keep_action)) {
                const auto standard=legs_cycle(motion,view.direction);
                const bool crouched=motion==Motion::crouch_idle || motion==Motion::crouch_walk;
                const char* override_cycle=(fresh_action || keep_action)?nullptr:std::getenv(view.moving?"OXRMP_MOVE_CYCLE":"OXRMP_IDLE_CYCLE");
                const bool legs=play(anim,override_cycle,initialized) || play(anim,standard.c_str(),initialized)
                    || play(anim,crouched?"cr_idle_0":"norm_idle_0",initialized) || play(anim,"norm_idle_0",initialized);
                legs_ready=legs;
                retry_cycles_at=animation_now+std::chrono::seconds(2);
                const auto stance=crouched?"cr":"norm";
                const auto suffix=motion==Motion::sprint?"_escape_0":motion==Motion::run?"_aim_3":view.moving?"_aim_2":"_aim_1";
                const auto held_cycle=std::string(stance)+"_torso_"+std::to_string(held_slot)+suffix;
                const bool torso=(held_slot && play(anim,held_cycle.c_str(),initialized)) || play(anim,crouched?"cr_torso_0_aim_0":"norm_torso_0_aim_0",initialized)
                    || play(anim,"norm_torso_0_aim_0",initialized);
                const bool head=play(anim,"head_idle_0",initialized);
                Msg("OXRMP: cycles id=%llu motion=%u direction=%u legs=%d torso=%d head=%d",
                    static_cast<unsigned long long>(view.id),static_cast<unsigned>(motion),
                    static_cast<unsigned>(view.direction),int(legs),int(torso),int(head));
            }
            anim->UpdateTracks();
        }
        previous_slot_=held_slot;
        if(k) {
            if(gaze_.update(view.health?gaze::relative(view.body_yaw,view.look):gaze::Angles{})) k->CalculateBones_Invalidate();
            k->CalculateBones();
        }
        try { held_.position(k,renderable.xform); } catch(...) {held_.hide();}
        const bool present=view.health && view.pose_age_s<=.75;
        try {detector_.update(present && view.detail.detector_active?view.detail.detector:0,k,renderable.xform,view.look,false,false);}
        catch(...) {detector_.clear();}
        try {torch_.update(present?view.detail.torch:0,k,renderable.xform,view.look,present && view.detail.torch_on,light_budget);}
        catch(...) {torch_.clear();}
        auto& vis=renderable.visual->getVisData();
        prepare_actor_bounds(vis.box,vis.sphere);
        sync_actor_spatial(*this,renderable.xform,vis.sphere);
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
        if(fresh_action) { played_action=view.action.sequence; active_action=view.action.sequence; }
        else if(!keep_action) active_action=0;
        initialized=true; previous_motion=motion; previous_direction=view.direction; return true;
    }
};
// A separate engine spatial database is owned by the session and query bodies.
inline std::shared_ptr<ISpatial_DB>& native_query_space() {
    static std::shared_ptr<ISpatial_DB> value; return value;
}
inline std::shared_ptr<ISpatial_DB> acquire_query_space() {
    const char* mode=std::getenv("OXRMP_NATIVE_SPATIAL");
    if(!mode || std::string(mode)!="1" || !g_pGameLevel) return {};
    auto& space=native_query_space();
    if(!space) {
        auto candidate=std::make_shared<ISpatial_DB>("OXRMP private actors");
        candidate->initialize(g_pGameLevel->ObjectSpace.GetBoundingVolume());
        space=std::move(candidate);
    }
    return space;
}
// Session-owned remote actor; no campaign spawn or dynamic solver registration.
class RemoteActor final {
    using Clock=std::chrono::steady_clock;
    const std::uint64_t id_, token_;
    std::unique_ptr<NativeQueryBody> body_;
    std::unique_ptr<Proxy> visual_;
    ActorBounds bounds_{};
    Equipment equipment_{};
    bool equipment_known_=false;
    std::uint16_t health_=1000;
    bool health_known_=false;
    Clock::time_point next_probe_{}, retry_model_at_{};
    std::string failed_model_;
public:
    explicit RemoteActor(std::uint64_t id,std::uint64_t token):id_(id),token_(token) {
        const char* native_objects=std::getenv("OXRMP_NATIVE_OBJECTS");
        if(native_objects && std::string(native_objects)=="1") {
            try { body_=std::make_unique<NativeQueryBody>(acquire_query_space()); }
            catch(...) { Msg("OXRMP: optional native body allocation failed; visual-only fallback"); }
        }
        Msg("OXRMP: actor created peer=%llu token=%llu native_query=%d",static_cast<unsigned long long>(id_),static_cast<unsigned long long>(token_),int(bool(body_)));
    }
    bool has_visual() const { return visual_ && visual_->loaded(); }
    const ActorBounds& bounds() const { return bounds_; }
    const Equipment& equipment() const { return equipment_; }
    bool update(const native::RemoteView& view,const Fvector& observer,Motion observer_motion,
                const std::string& reported,const std::string& section_model,const std::string& base,const std::string& fallback,bool light_budget) {
        if(view.id!=id_) return false;
        bounds_=bounds_for(view.position,view.motion);
        if(!bounds_.valid()) return false;
        if(body_) {
            try {
                if(!body_->update_shape(bounds_,view.body_yaw)) body_.reset();
            } catch(...) {
                body_.reset();
                Msg("OXRMP: optional native body update failed; visual-only fallback");
            }
        }
        if(!health_known_ || health_!=view.health) {
            health_known_=true; health_=view.health;
            Msg("OXRMP: remote game health id=%llu value=%u/1000",
                static_cast<unsigned long long>(id_),static_cast<unsigned>(health_));
        }
        if(!equipment_known_ || equipment_!=view.equipment) {
            equipment_known_=true; equipment_=view.equipment;
            Msg("OXRMP: equipment id=%llu outfit=%llu helmet=%llu backpack=%llu",
                static_cast<unsigned long long>(id_),static_cast<unsigned long long>(equipment_[0]),
                static_cast<unsigned long long>(equipment_[1]),static_cast<unsigned long long>(equipment_[2]));
        }
        const auto desired=loadout::body_model(view.detail.outfit,reported,section_model,base,visual_?visual_->model():std::string{},fallback);
        // Do not continue drawing the obsolete outfit if an authoritative replacement is missing/corrupt.
        if(desired.empty()){if(view.detail.outfit!=OutfitState::unknown) visual_.reset();return true;} // keep registry entry until a trusted model becomes available
        bool updated=false;
        if((!visual_ || visual_->model()!=desired) && (failed_model_!=desired || Clock::now()>=retry_model_at_)) {
            auto replacement=std::make_unique<Proxy>(desired.c_str());
            if(visual_) replacement->inherit_action(*visual_);
            if(replacement->loaded() && replacement->update(view,observer,light_budget)) {
                visual_=std::move(replacement); updated=true; failed_model_.clear();
                Msg("OXRMP: actor visual ready id=%llu model=%s",static_cast<unsigned long long>(id_),desired.c_str());
            } else {
                if(view.detail.outfit!=OutfitState::unknown)visual_.reset();
                failed_model_=desired; retry_model_at_=Clock::now()+std::chrono::seconds(2);
                Msg("OXRMP: model creation failed; retry delayed id=%llu",static_cast<unsigned long long>(id_));
            }
        }
        if(visual_ && view.detail.outfit!=OutfitState::unknown && visual_->model()!=desired)visual_.reset();
        if(!visual_) return true; // retain bounded actor entry and retry cooldown
        if(!updated && !visual_->update(view,observer,light_budget)) return false;
        const auto now=Clock::now();
        if(g_pGameLevel && now>=next_probe_) {
            next_probe_=now+std::chrono::seconds(2);
            const auto local=bounds_for({observer.x,observer.y,observer.z},observer_motion);
            Fvector origin,down;
            origin.set(bounds_.feet[0],bounds_.feet[1]+0.35f,bounds_.feet[2]);
            down.set(0.f,-1.f,0.f);
            collide::rq_result result{};
            // Query static world geometry only. Do not modify the remote pose or
            // register the cylinder with the solver before native ownership is safe.
            const bool ground=g_pGameLevel->ObjectSpace.RayPick(origin,down,2.5f,collide::rqtStatic,result,nullptr);
            Msg("OXRMP: actor collision probe id=%llu local_overlap=%d ground=%d ground_delta=%.3f",
                static_cast<unsigned long long>(id_),int(bounds_.overlaps(local)),int(ground),
                ground?result.range-0.35f:0.f);
            if(body_) Msg("OXRMP: native shape probe peer=%llu token=%llu hit=%d spatial_registered=%d spatial_found=%d",
                static_cast<unsigned long long>(id_),static_cast<unsigned long long>(token_),int(body_->probe(bounds_)),
                int(body_->spatial_registered()),int(body_->spatial_probe()));
        }
        return true;
    }
};
inline ActorRegistry<RemoteActor>& actors() { static ActorRegistry<RemoteActor> value; return value; }
inline Contacts& contacts() { static Contacts value; return value; }
inline std::map<std::uint64_t,std::string>& outfits() { static std::map<std::uint64_t,std::string> value; return value; }
inline AppearanceCatalog& catalog() { static AppearanceCatalog value; return value; }
inline bool& catalog_initialized() { static bool value=false; return value; }
inline std::map<std::string,bool>& mesh_cache() { static std::map<std::string,bool> value; return value; }
inline std::string& last_local_model() { static std::string value; return value; }
inline void clear() { player_collision::clear(); held::catalog()=held::Catalog{}; contacts().clear(); actors().clear(); native_query_space().reset(); outfits().clear(); catalog().clear(); mesh_cache().clear(); last_local_model().clear(); catalog_initialized()=false; }
inline std::uint64_t& visual_epoch() { static std::uint64_t value=0; return value; }
inline bool local_mesh_exists(const std::string& name) {
    auto& cache=mesh_cache();
    const auto found=cache.find(name);
    if(found!=cache.end()) return found->second;
    string_path filename;
    const auto ogf=name+".ogf";
    const bool exists=FS.exist(filename,"$game_meshes$",ogf.c_str()) || FS.exist(filename,"$level$",ogf.c_str());
    // Do not permanently cache missing assets while the level is loading.
    if(exists && cache.size()<128) cache.emplace(name,true);
    return exists;
}
inline void configure_catalog() {
    if(catalog_initialized()) return;
    catalog_initialized()=true;
    const char* configured=std::getenv("OXRMP_MODEL_CATALOG");
    if(!configured) return;
    std::string names(configured);
    if(names.size()>8192) return;
    std::size_t start=0;
    for(unsigned count=0;count<64 && start<names.size();++count) {
        const auto end=names.find(';',start);
        const auto candidate=normalize_model(names.substr(start,end==std::string::npos?end:end-start));
        if(!candidate.empty() && local_mesh_exists(candidate)) catalog().add(candidate);
        if(end==std::string::npos) break;
        start=end+1;
    }
}
inline void update(const char* model,const char* default_outfit,const Fvector& observer,Motion observer_motion,const Equipment& local_equipment,const char* actor_section,std::vector<native::RemoteView> views) {
    using VisualClock=std::chrono::steady_clock;
    static VisualClock::time_point next_report{};
    const auto now=VisualClock::now();
    const bool report=now>=next_report;
    if(report) next_report=now+std::chrono::seconds(2);
    if(!native::session_ready() || !g_pGameLevel || !g_pGamePersistent || !g_pGamePersistent->SpatialSpace.m_root || !GEnv.Render) {
        if(report) Msg("OXRMP: visual gate ready=%d level=%d model=%d persistent=%d renderer=%d",int(native::session_ready()),int(g_pGameLevel!=nullptr),int(model && *model),int(g_pGamePersistent!=nullptr),int(GEnv.Render!=nullptr));
        clear(); return;
    }
    const auto epoch=native::connection_epoch();
    if(visual_epoch()!=epoch) { clear(); visual_epoch()=epoch; }
    configure_catalog();
    try { held::catalog().configure(pSettings,actor_section); }
    catch(...) { held::catalog()=held::Catalog{}; }
    // Learn the current local actor mesh; never load a peer-supplied path.
    const auto candidate=normalize_model(model?model:"");
    if(!candidate.empty() && local_mesh_exists(candidate)) {
        last_local_model()=candidate;
        catalog().add(candidate);
    }
    const auto& local_model=last_local_model();
    // A changed/missing outfit, or another install with a different skin, is not
    // a reason to leave a valid peer permanently invisible. Only trust this
    // install's meshes. GetDefaultVisualOutfit is also the engine's unequip fallback.
    auto base=normalize_model(default_outfit?default_outfit:"");
    if(!base.empty()&&!local_mesh_exists(base))base.clear();
    if(base.empty() && local_equipment[0]==0) base=candidate;
    if(!base.empty()&&local_mesh_exists(base))catalog().add(base);else base.clear();
    const auto fallback=!base.empty()?base:(!local_model.empty()?local_model:catalog().fallback());
    if(local_equipment[0] && !candidate.empty() && candidate==local_model && local_mesh_exists(candidate) && (outfits().size()<64 || outfits().count(local_equipment[0])))
    {
        auto result=outfits().emplace(local_equipment[0],local_model);
        if(!result.second && result.first->second!=local_model) result.first->second.clear();
    }
    const auto received_views=views.size();
    views.erase(std::remove_if(views.begin(),views.end(),[](const native::RemoteView& v){
        Fvector pos; pos.set(v.position[0],v.position[1],v.position[2]);
        // This is a living, animated proxy, not a networked corpse. Retire its
        // spatial/query body, props and lights; a later live sample recreates it.
        return !v.health || !std::isfinite(v.body_yaw) || !g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(pos);
    }),views.end());
    auto& items=actors().entries();
    if(report) Msg("OXRMP: visual candidates received=%u in_bounds=%u registered=%u",unsigned(received_views),unsigned(views.size()),unsigned(items.size()));
    actors().retain([&](std::uint64_t id){
        return std::any_of(views.begin(),views.end(),[&](const native::RemoteView& v){ return v.id==id; });
    },[](std::uint64_t id,std::uint64_t token){
        Msg("OXRMP: remote actor removed peer=%llu token=%llu",static_cast<unsigned long long>(id),static_cast<unsigned long long>(token));
    });
    // Nearest three lit fixtures within 32 m; inactive/far peers own no active lights.
    std::vector<std::pair<float,std::uint64_t>> lamps;
    for(const auto& v:views) if(v.health && v.detail.torch && v.detail.torch_on && v.pose_age_s<=.75){
        const auto& p=v.position;const float sq=observer.distance_to_sqr(Fvector().set(p[0],p[1],p[2]));
        if(sq<=32.f*32.f)lamps.emplace_back(sq,v.id);
    }
    std::sort(lamps.begin(),lamps.end());if(lamps.size()>3)lamps.resize(3);
    std::vector<native::RemoteView> solid;
    for(const auto& v:views) {
        auto resolved=catalog().resolve(v.appearance);
        if(!resolved.empty() && !local_mesh_exists(resolved)) resolved.clear();
        std::string item_model;
        if(v.equipment[0]){
            const auto& cat=held::catalog();auto sec=cat.sections.find(v.equipment[0]);
            if(cat.settings && sec!=cat.sections.end() && !sec->second.empty() && cat.settings->line_exist(sec->second.c_str(),"actor_visual")){
                const auto* src=cat.settings->r_string(sec->second.c_str(),"actor_visual");
                item_model=normalize_model(src?src:"");if(!item_model.empty()&&!local_mesh_exists(item_model))item_model.clear();
            }
            if(item_model.empty()){
                auto observed=outfits().find(v.equipment[0]);if(observed!=outfits().end()&&!observed->second.empty()&&local_mesh_exists(observed->second))item_model=observed->second;
            }
        }
        const bool budget=std::any_of(lamps.begin(),lamps.end(),[&](const auto& l){return l.second==v.id;});
        auto* entry=actors().ensure(v.id);
        if(!entry) continue;
        if(resolved.empty() && fallback.empty() && report)
            Msg("OXRMP: no trusted fallback for peer=%llu",static_cast<unsigned long long>(v.id));
        bool updated=false;
        try { updated=entry->actor->update(v,observer,observer_motion,resolved,item_model,base,fallback,budget); }
        catch(...) { Msg("OXRMP: remote actor exception id=%llu",static_cast<unsigned long long>(v.id)); }
        if(!updated) {
            Msg("OXRMP: remote actor update failed id=%llu",static_cast<unsigned long long>(v.id));
            items.erase(v.id);
        } else if(entry->actor->has_visual()) solid.push_back(v);
    }
    player_collision::publish(solid,epoch,g_pGameLevel,g_actor);
    std::map<std::uint64_t,ActorBounds> bounds;
    bounds.emplace(0,bounds_for({observer.x,observer.y,observer.z},observer_motion));
    for(const auto& entry:items) bounds.emplace(entry.second.token,entry.second.actor->bounds());
    for(const auto& event:contacts().update(bounds)) {
        Msg("OXRMP: contact %s tokens=%llu/%llu",event.entered?"enter":"exit",
            static_cast<unsigned long long>(event.pair.first),static_cast<unsigned long long>(event.pair.second));
    }
}
}

// Compiled in actual Actor.cpp only in the full matched body fixture. True
// character/controller/body resources, NEVER a stock spawned or registered
// local player; the host receipt is a placement sample, not local simulation.
#include "prepared_guest_body_config_native.hpp"
#include "native_guest_orientation.hpp"
#include "material_manager.h"
#include "prepared_guest_game_seed.hpp"
#include "xrPhysics/PHCharacter.h"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "prepared_guest_solved_pose.hpp"
#endif
namespace oxrmp::guest_actor {
namespace {
Fvector vector_of(const body_config::Vec3& a){return Fvector().set(a[0],a[1],a[2]);}
body_config::Vec3 array_of(const Fvector& a){return {a.x,a.y,a.z};}
Fvector body_foot(const native_guest_actor::View& host){return Fvector().set(host.body.position[0]*.01f,host.body.position[1]*.01f,host.body.position[2]*.01f);}
Fvector radii_of(const body_config::Config& c){return Fvector().set(c.restrictor_radius[0].value_or(.1f),
    c.restrictor_radius[1].value_or(.1f),c.restrictor_radius[2].value_or(.1f));}
bool same_pose(const native_guest_actor::View& a,const native_guest_actor::View& b){
    return native_guest_actor::valid(b)&&native_guest_actor::same_identity(a,b)&&a.grant==b.grant&&b.sequence>=a.sequence&&
        a.body==b.body&&a.pitch==b.pitch;
}
bool near_vec(const Fvector& a,const Fvector& b){
    return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z)&&a.distance_to_sqr(b)<=.0005f*.0005f;
}
bool untouched_context(const IGame_Level* expected,const game_cl_GameState* attached=nullptr){
    if(g_actor||g_bRendering||!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||GEnv.isDedicatedServer||
        (g_ai_space&&g_ai_space->get_alife())||expected!=g_pGameLevel)return false;
    if(!expected)return !attached; // explicit standalone cold native fixture
    const auto* level=dynamic_cast<const CLevel*>(expected);
    return level&&!level->Server&&level->game==attached&&!level->bReady&&!level->CurrentEntity()&&!level->CurrentControlEntity()&&!level->CurrentViewEntity()
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        &&(!attached||level->OXRMP_PreparedGuestFrontend())
#endif
        ;
}
}
bool Prepared::open_body(std::uint64_t serial,CObjectSpace& space,CObjectList& objects,const Witness& actor_birth,
                         const lifetime::Mark& game,const guest_game::Seed& seed,const native_guest_actor::View& host){
    if(body_||!serial||thread_!=std::this_thread::get_id()||!actor_||!physics_||!birth_.mark().same(actor_birth)||!actor_birth.alive()||
        !game_.same(game)||!game.alive()||!physics_seed_||!(*physics_seed_==seed)||!guest_game::valid(seed)||seed.clock.paused||!native_guest_actor::valid(host)||!host.sequence||!host.grant||
        host.id!=seed.actor||host.native_client!=seed.client||!untouched_context(level_)||persistent_!=g_pGamePersistent||
        settings_!=pSettings||!oxrmp_prepared_world_exact(serial,&space,&objects))return false;
    auto& a=*actor_;
    auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* character=movement?movement->PHCharacter():nullptr;
    if(!support||support->Type()!=CCharacterPhysicsSupport::etActor||!movement||!character||!a.prepared_material_intact()||
       a.ID()!=UINT16_MAX||a.getReady()||a.is_spawned()||a.Local()||a.processing_enabled()||a.Visual()||a.spatial.node_ptr||
       a.m_memory||!a.inventory().m_all.empty()||condition_!=&a.conditions()||camera_!=a.cam_FirstEye())return false;
    const auto cfg=body_config::capture_local();if(!cfg)return false;
    const auto foot=body_foot(host),size=vector_of(cfg->value.standing_size());
    if(!oxrmp_prepared_body_clearance(serial,&space,&objects,foot,size))return false;
    try{
        // Native root/camera are exact host-facing stock values before any
        // physical registration. No Level view/control pointer is installed.
        const auto rotation=native_guest::orientation::to_stock({host.body.yaw,host.pitch});
        a.r_model_yaw=a.r_model_yaw_dest=rotation.model_yaw;a.r_model_yaw_delta=0.f;
        a.r_torso=SRotation(rotation.torso_yaw,rotation.torso_pitch,0.f);a.unaffected_r_torso=a.r_torso;a.r_torso_tgt_roll=0.f;
        a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(foot);
        a.SetfHealth(host.body.health*.001f);
        a.cam_FirstEye()->Set(-rotation.torso_yaw,rotation.torso_pitch,0.f);
        // No guessed gameplay camera height: only compute the detached
        // direction at the actual approved root; not installed as Device view.
        Fvector noise;noise.set(0,0,0);a.cam_FirstEye()->Update(foot,noise);
        const auto yaw=float(host.body.yaw*native_guest::orientation::rad),pitch=float(host.pitch*native_guest::orientation::rad);
        const auto model=Fvector().set(std::sin(yaw),0,std::cos(yaw));
        const auto view=Fvector().set(std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch));
        if(!near_vec(a.XFORM().k,model)||!near_vec(a.cam_FirstEye()->Direction(),view)||!near_vec(a.Position(),foot))return false;
        a.cName_set("oxrmp_prepared_actor");a.cNameSect_set("actor");
        if(!movement->configure_prepared_body(&a,cfg->value,foot)||!body_config::current_local(*cfg))return false;
        a.material().Load("actor");a.material().reinit(); // exact installed actor & default material
        if(!a.material().prepared_loaded_for(&a,movement,cfg->actor_material,cfg->default_material))return false;
        const auto damage=movement->prepared_collision_factor();
        body_.emplace(Body{serial,&space,&objects,host,cfg->value,cfg->actor_material,cfg->default_material,damage,false});
        const OXRMPPreparedBodyParams params{foot,size,radii_of(cfg->value),cfg->actor_material,cfg->value.mass,cfg->value.air_control,damage,cfg->value.jump_speed};
        if(!game.alive()||!actor_birth.alive()||!body_config::current_local(*cfg)||
           !oxrmp_prepare_physics_body(serial,&space,&objects,character,&a,params)){body_.reset();return false;}
        body_->active=true;
        if(!body_snapshot(host)){if(!close_body())std::abort();return false;}
        return true;
    }catch(...){if(body_&&!close_body())std::abort();return false;}
}
std::optional<Prepared::BodySnapshot> Prepared::body_snapshot(const native_guest_actor::View& current)const noexcept{
    try{
        std::uint16_t expected_id=UINT16_MAX;const game_cl_GameState* attached=nullptr;bool visual=false;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(registered_id_!=UINT16_MAX){if(!registered_intact())return {};expected_id=registered_id_;attached=attached_game_;}
        if(view_){if(!view_->exact_model())return {};visual=view_->model_!=nullptr;}
#endif
        if(!body_||!body_->active||!actor_||thread_!=std::this_thread::get_id()||!birth_.mark().alive()||!game_.alive()||
           !same_pose(body_->host,current)||!untouched_context(level_,attached)||persistent_!=g_pGamePersistent||settings_!=pSettings)return {};
        auto& a=*actor_;auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
        if(!movement||!movement->PHCharacter()||a.ID()!=expected_id||a.getReady()||a.is_spawned()||a.Local()||a.processing_enabled()||
           a.getDestroy()||a.getEnabled()||a.getVisible()||bool(a.Visual())!=visual||a.spatial.node_ptr||a.m_memory||a.m_pPhysicsShell||
           !a.inventory().m_all.empty()||condition_!=&a.conditions()||camera_!=a.cam_FirstEye()||a.cam_Active()!=a.cam_FirstEye()||
           a.cam_FirstEye()->GetOwner()!=static_cast<IGameObject*>(&a)||a.GetfHealth()!=current.body.health*.001f)return {};
#ifndef MASTER_GOLD
        if(Engine.Sheduler.Registered(&a))return {};
#endif
        const auto cfg=body_config::capture_local();
        if(!cfg||cfg->value!=body_->config||cfg->actor_material!=body_->material||cfg->default_material!=body_->default_material||
           !a.material().prepared_loaded_for(&a,movement,body_->material,body_->default_material))return {};
        const auto foot=body_foot(body_->host);
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        const auto size=vector_of(solved_pose::size(body_->config,body_->stance));Fvector box;movement->Box().getsize(box);
        if(movement->BoxID()!=body_->stance||!near_vec(box,size))return {};
        const OXRMPPreparedBodyParams params{foot,size,radii_of(body_->config),body_->material,body_->config.mass,body_->config.air_control,body_->damage,body_->config.jump_speed,body_->restrictor_height};
#else
        const auto size=vector_of(body_->config.standing_size());
        const OXRMPPreparedBodyParams params{foot,size,radii_of(body_->config),body_->material,body_->config.mass,body_->config.air_control,body_->damage,body_->config.jump_speed};
#endif
        if(!oxrmp_prepared_body_exact(body_->serial,body_->space,body_->objects,movement->PHCharacter(),&a,params))return {};
        // Read actual native foot, body transform and stock camera basis,
        // not copied desired pose or numeric Euler field round-trip.
        Fvector actual;movement->PHCharacter()->GetPosition(actual);
        const auto yaw=float(current.body.yaw*native_guest::orientation::rad),pitch=float(current.pitch*native_guest::orientation::rad);
        const auto model=Fvector().set(std::sin(yaw),0,std::cos(yaw));
        const auto view=Fvector().set(std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch));
        if(!near_vec(actual,foot)||!near_vec(a.Position(),foot)||!near_vec(a.XFORM().k,model)||!near_vec(a.cam_FirstEye()->Direction(),view))return {};
        return BodySnapshot{array_of(actual),array_of(a.XFORM().k),array_of(a.cam_FirstEye()->Direction()),a.GetfHealth()
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            ,body_->stance,array_of(size)
#endif
        };
    }catch(...){return {};}
}
bool Prepared::close_body()noexcept{
    if(!body_)return true;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    if(registered_id_!=UINT16_MAX||view_)return false; // exact visual/row inverse first
#endif
    if(body_->active){
        if(!actor_||thread_!=std::this_thread::get_id()||!actor_->character_physics_support())return false;
        auto* movement=actor_->character_physics_support()->movement();
        if(!movement||!oxrmp_destroy_prepared_body(body_->serial,body_->space,body_->objects,movement->PHCharacter(),actor_))return false;
    }
    body_.reset();return true;
}
}

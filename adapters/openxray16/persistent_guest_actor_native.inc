// Actual private stock CActor, held native body and protected NETID-only row.
// No ordinary stock Ready/processing/view/global Actor or native packet dispatch.
#include "prepared_guest_pose.hpp"
#include "prepared_guest_solved_pose.hpp"
namespace oxrmp::guest_actor {
bool Prepared::registered_intact()const noexcept{
    if(!body_||!body_->active||!actor_||thread_!=std::this_thread::get_id()||registered_id_==UINT16_MAX||registered_id_==0||
       !birth_.mark().alive()||!game_.alive()||persistent_!=g_pGamePersistent||settings_!=pSettings||!body_->objects||
       !untouched_context(level_,attached_game_)||actor_->ID()!=registered_id_||!body_->objects->OXRMP_ExactPreparedGuest(actor_))return false;
    if(level_){
        const auto* level=dynamic_cast<const CLevel*>(level_);
        if(!level||!level->OXRMP_PreparedGuestFrontend()||!level->pLevel||&level->Objects!=body_->objects||
           &level->ObjectSpace!=body_->space)return false;
    }else if(attached_game_)return false; // standalone native body fixture only
    return inventory_bound_&&actor_->OXRMP_PreparedEmptyInventoryOwned()&&!actor_->getReady()&&!actor_->processing_enabled()&&!actor_->is_spawned()&&!actor_->Local()&&
        !actor_->getDestroy()&&!actor_->getVisible()&&!actor_->getEnabled()&&!actor_->H_Parent()&&!actor_->spatial.node_ptr&&
        !actor_->m_memory&&actor_->inventory().m_all.empty();
}
bool Prepared::registered()const noexcept{
    return registered_intact()&&body_snapshot(body_->host).has_value();
}
bool Prepared::register_body(const native_guest_actor::View& host){
    if(registered_id_!=UINT16_MAX||inventory_bound_||attached_game_||!host.id||host.id==UINT16_MAX||!body_||!body_->active||
        !body_snapshot(host))return false;
    if(level_){const auto* l=dynamic_cast<const CLevel*>(level_);
        if(!l||!l->OXRMP_PreparedGuestFrontend()||!l->pLevel||l->game||&l->Objects!=body_->objects||&l->ObjectSpace!=body_->space)return false;
    }
    auto& a=*actor_;
    if(!a.OXRMP_BindPreparedEmptyInventory())return false;
    inventory_bound_=true;
    a.setID(host.id);
    if(!body_->objects->OXRMP_RegisterPreparedGuest(&a)){
        a.setID(UINT16_MAX);if(!a.OXRMP_ReleasePreparedEmptyInventory())std::abort();inventory_bound_=false;return false;
    }
    registered_id_=host.id;
    if(registered())return true;
    if(!close_registration())std::abort();
    return false;
}
bool Prepared::close_registration()noexcept{
    if(registered_id_==UINT16_MAX)return !attached_game_&&!inventory_bound_;
    // Weak host/scene marks may already be retired. Native inverse requires
    // exact raw ownership and keeps this row protected until it is erased.
    if(view_||!inventory_bound_||thread_!=std::this_thread::get_id()||!actor_||!actor_->OXRMP_PreparedEmptyInventoryOwned()||!body_||!body_->objects||persistent_!=g_pGamePersistent||
       level_!=g_pGameLevel||actor_->ID()!=registered_id_||!body_->objects->OXRMP_UnregisterPreparedGuest(actor_))return false;
    if(!actor_->OXRMP_ReleasePreparedEmptyInventory())return false;
    inventory_bound_=false;actor_->setID(UINT16_MAX);registered_id_=UINT16_MAX;attached_game_=nullptr;return true;
}
bool Prepared::refresh_registered_pose(const native_guest_actor::View& next){
    if(!registered_intact()||body_->solved||!pose::advance(body_->host,next)||!body_snapshot(body_->host))return false;
    try{
        const auto foot=body_foot(body_->host),destination=body_foot(next);
        auto& a=*actor_;auto* movement=a.character_physics_support()->movement();
        const auto& c=body_->config;
        const OXRMPPreparedBodyParams params{foot,vector_of(c.standing_size()),radii_of(c),body_->material,c.mass,c.air_control,body_->damage,c.jump_speed};
        if(!oxrmp_refresh_prepared_body(body_->serial,body_->space,body_->objects,movement->PHCharacter(),&a,params,destination)||
           !movement->accept_prepared_body_position(&a,destination))return false;
        // Exact native body is already physically placed. Now update only
        // this actual actor root/health/private camera basis, not Device, HUD,
        // Move/UpdateCL, local prediction or a solver step.
        const auto rotation=native_guest::orientation::to_stock({next.body.yaw,next.pitch});
        a.r_model_yaw=a.r_model_yaw_dest=rotation.model_yaw;a.r_model_yaw_delta=0.f;
        a.r_torso=SRotation(rotation.torso_yaw,rotation.torso_pitch,0.f);a.unaffected_r_torso=a.r_torso;a.r_torso_tgt_roll=0.f;
        a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(destination);a.SetfHealth(next.body.health*.001f);
        a.cam_FirstEye()->Set(-rotation.torso_yaw,rotation.torso_pitch,0.f);Fvector noise;noise.set(0,0,0);a.cam_FirstEye()->Update(destination,noise);
        body_->host=next;
        if(!body_snapshot(next))return false;
        return !view_||view_->camera(next).has_value();
    }catch(...){return false;}
}
bool Prepared::refresh_solved_pose(const native_guest_actor::View& next,const native_solved_body::Frame& solved){
    if(!registered_intact()||!body_snapshot(body_->host))return false;
    const auto transition=solved_pose::transition(body_->host,body_->solved,next,solved,body_->config);
    if(transition==solved_pose::Transition::reject)return false;
    if(transition==solved_pose::Transition::repeat)return registered();
    try{
        const auto& c=body_->config;const auto foot=body_foot(body_->host),destination=body_foot(next);
        const auto old_size=vector_of(solved_pose::size(c,body_->stance));
        const auto stance=unsigned(solved.sample->stance);const auto size=vector_of(solved_pose::size(c,stance));
        auto& a=*actor_;auto* movement=a.character_physics_support()->movement();
        const OXRMPPreparedBodyParams params{foot,old_size,radii_of(c),body_->material,c.mass,c.air_control,body_->damage,c.jump_speed,body_->restrictor_height};
        if(!oxrmp_refresh_solved_prepared_body(body_->serial,body_->space,body_->objects,movement->PHCharacter(),&a,params,destination,size))return false;
        // Update inverse bookkeeping immediately after native commit, even
        // if a subsequent actual controller/camera readback must retire it.
        if(!body_->restrictor_height&&(old_size.x!=size.x||old_size.y!=size.y||old_size.z!=size.z))body_->restrictor_height=old_size.y;
        body_->stance=stance;body_->host=next;body_->solved=solved;
        if(!movement->accept_prepared_body_stance(&a,stance,destination))return false;
        // Native body is now placed; only root/private eye and exact health
        // follow. Host velocity is observed, never a local ODE impulse.
        const auto rotation=native_guest::orientation::to_stock({next.body.yaw,next.pitch});
        a.r_model_yaw=a.r_model_yaw_dest=rotation.model_yaw;a.r_model_yaw_delta=0.f;
        a.r_torso=SRotation(rotation.torso_yaw,rotation.torso_pitch,0.f);a.unaffected_r_torso=a.r_torso;a.r_torso_tgt_roll=0.f;
        a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(destination);a.SetfHealth(next.body.health*.001f);
        a.cam_FirstEye()->Set(-rotation.torso_yaw,rotation.torso_pitch,0.f);Fvector noise;noise.set(0,0,0);a.cam_FirstEye()->Update(destination,noise);
        if(!body_snapshot(next))return false;
        return !view_||view_->camera(next,stance).has_value();
    }catch(...){return false;}
}
bool Prepared::open_view(bool require_actual_model){
    if(view_||!level_||!attached_game_||!registered())return false;
    try{
        auto view=std::make_unique<PreparedView>();
        if(!view->open(*actor_,birth_.mark(),game_,body_->host))return false;
        if(require_actual_model&&!view->attach_model()){if(!view->close())std::abort();return false;}
        view_=std::move(view);
        return registered()&&view_->camera(body_->host).has_value();
    }catch(...){return false;}
}
std::optional<view_contract::CameraFrame> Prepared::camera_frame(const native_guest_actor::View& current){
    if(!registered_intact()||!view_||!body_snapshot(current))return {};
    return view_->camera(current,body_->stance);
}
bool Prepared::close_view()noexcept{
    if(!view_)return true;
    if(!view_->close())return false;
    view_.reset();return true;
}
std::optional<view_contract::CameraFrame> Prepared::sample_cold_camera(const native_guest_actor::View& host){
    if(level_||g_pGameLevel||view_||attached_game_||!body_snapshot(host))return {};
    const auto h=PreparedView::local_height(*actor_,body_->stance);if(!h)return {};
    const auto old=actor_->m_fCamHeightFactor;actor_->m_fCamHeightFactor=h->factor;
    const auto result=PreparedView::sample(*actor_,host,*h,body_->space->GetBoundingVolume());
    actor_->m_fCamHeightFactor=old;return result;
}
}

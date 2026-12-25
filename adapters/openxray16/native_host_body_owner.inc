// Real host solver body of the exact already prepared and protected CActor.
// Registry alone can invoke activation AFTER the managed deny-only Book claim.
// A real static-only solver sample is not a full gameplay/action grant.
#include "native_host_foot_path.hpp"
#include "native_guest_motion.hpp"
namespace oxrmp::native_guest {
namespace {
bool condition_config(){
    if(!pSettings||!pSettings->section_exist("actor"))return false;
    const auto* section=pSettings->line_exist("actor","condition_sect")?pSettings->r_string("actor","condition_sect"):"actor";
    if(!section||!*section||xr_strlen(section)>255||!pSettings->section_exist(section))return false;
    auto read=[&](const char* key)->std::optional<float>{
        if(!pSettings->line_exist(section,key))return {};
        const auto* raw=pSettings->r_string(section,key);float value=0;
        if(!guest_actor::numbers(raw,1,&value)||std::abs(value)>1000000.f||pSettings->r_float(section,key)!=value)return {};
        return value;
    };
    for(auto* key:{"radiation_v","radiation_health_v","morale_v","psy_health_v","bleeding_v","wound_incarnation_v",
        "min_wound_size","health_hit_part","power_hit_part","jump_power","stand_power","walk_power","jump_weight_power",
        "walk_weight_power","overweight_walk_k","overweight_jump_k","accel_k","sprint_k","max_power_leak_speed","alcohol_v",
        "satiety_critical","satiety_v","satiety_power_v","satiety_health_v","max_walk_weight"})if(!read(key))return false;
    constexpr const char* thresholds[][2]={{"limping_health_begin","limping_health_end"},{"limping_power_begin","limping_power_end"},
        {"cant_walk_power_begin","cant_walk_power_end"},{"cant_sprint_power_begin","cant_sprint_power_end"}};
    for(const auto& group:thresholds){const auto a=read(group[0]),b=read(group[1]);if(!a||!b||*a<0||*a>*b||*b>1.f)return false;}
    for(auto* key:{"health_restore_v","limping_threshold","killing_hit_treshold","last_chance_health","invulnerable_time","max_wound_protection","max_fire_wound_protection"})
        if(pSettings->line_exist(section,key)&&!read(key))return false;
    for(auto* key:{"radio_zone_max_power","fire_zone_max_power","acid_zone_max_power","psi_zone_max_power","electra_zone_max_power","max_power_restore_speed"})
        if(pSettings->line_exist(section,key)){const auto x=read(key);if(!x||*x<=.0001f)return false;}
    if(pSettings->line_exist(section,"use_limping_state")&&!guest_actor::boolean(pSettings->r_string(section,"use_limping_state")))return false;
    return *read("max_walk_weight")>0&&*read("jump_power")>=0&&*read("jump_weight_power")>=0&&*read("overweight_jump_k")>=0;
}
}
bool HostParticipant::activate_body(const lifetime::Mark& role){
    const auto actor_mark=actor_witness(),controller_mark=controller_resource_witness();auto* level=anchor();
    if(!level||!actor_mark||!controller_mark||!role.alive()||role.same(*actor_mark)||role.same(*controller_mark)||
       role.same(registry_)||role.same(row_)||role.same(client_)||active_body_bound_||active_body_life_||resource_busy_||!condition_config())return false;
    auto& a=*actor_;auto& r=*resources_;auto* movement=r.movement;auto* body=movement?movement->PHCharacter():nullptr;
    if(!body||!movement->host_resource_dormant(&a,a.Position())||!r.form||a.GetCForm()!=r.form||!r.location||!r.model||a.Visual()!=r.model)return false;
    resource_busy_=true;struct Busy{bool& active;~Busy(){active=false;}} busy{resource_busy_};
    active_role_=role;
    // Real stock local movement/health thresholds, after exact strict local
    // config preflight; no generic CActor::Load or global difficulty/HUD path.
    a.conditions().LoadCondition("actor");
    if(!base_dormant()||!role.alive()||!movement->host_resource_dormant(&a,a.Position())){active_role_={};return false;}
    const auto& config=r.config.value;const auto size=config.standing_size();
    const auto radii=Fvector().set(config.restrictor_radius[0].value_or(.1f),config.restrictor_radius[1].value_or(.1f),config.restrictor_radius[2].value_or(.1f));
    const OXRMPPreparedBodyParams params{a.Position(),Fvector().set(size[0],size[1],size[2]),radii,
        r.config.actor_material,config.mass,config.air_control,movement->prepared_collision_factor(),config.jump_speed};
    if(!guest_actor::body_config::current_local(r.config)||!oxrmp_prepare_host_participant_body(&level->ObjectSpace,&level->Objects,body,&a,params)){
        active_role_={};return false;
    }
    active_body_bound_=true;u64 step{};
    if(!body_native_exact(step)){
        if(!oxrmp_destroy_host_participant_body(&level->ObjectSpace,&level->Objects,body,&a))std::abort();
        active_body_bound_=false;active_role_={};return false;
    }
    try{active_body_life_.emplace();}catch(...){
        if(!oxrmp_destroy_host_participant_body(&level->ObjectSpace,&level->Objects,body,&a))std::abort();
        active_body_bound_=false;active_role_={};return false;
    }
    return active_body_intact(); // real native body/index, first stock solve still pending
}
bool HostParticipant::body_native_exact(u64& step)const noexcept{
    auto* level=anchor();if(!level||!active_body_bound_||!resources_||!resources_->complete||!base_dormant()||
       !resources_->movement||!actor_->character_physics_support()||actor_->character_physics_support()!=resources_->support||
       actor_->character_physics_support()->movement()!=resources_->movement)return false;
    auto* body=resources_->movement->PHCharacter();return body&&oxrmp_host_participant_body_exact(&level->ObjectSpace,&level->Objects,body,actor_,step);
}
bool HostParticipant::active_body_intact()const noexcept{
    u64 step{};
    return active_body_life_&&active_body_life_->mark().alive()&&active_role_.alive()&&
        actor_life_&&actor_life_->mark().alive()&&controller_life_&&controller_life_->mark().alive()&&body_native_exact(step);
}
std::optional<lifetime::Mark> HostParticipant::active_body_witness()const noexcept{
    return active_body_intact()?std::optional<lifetime::Mark>(active_body_life_->mark()):std::nullopt;
}
std::optional<HostParticipant::ActiveSample> HostParticipant::observe_body(){
    auto* level=anchor();if(!level||!active_body_intact()||!resources_||resource_busy_)return {};
    auto& a=*actor_;auto* body=resources_->movement->PHCharacter();OXRMPHostBodySample actual{};
    // Motion already consumed this same actual stock solver tick and updated
    // the real CActor root/cache. Verify that result independently; never
    // apply a pending CDB pose or fabricate an actual solver receipt.
    if(!oxrmp_read_host_participant_body(&level->ObjectSpace,&level->Objects,body,&a,actual)||
       (active_sample_&&actual.step<=active_sample_->step)||!_valid(a.Position())||a.Position().distance_to_sqr(actual.foot)>.0005f*.0005f)return {};
    const auto look=orientation::from_stock({a.r_model_yaw,a.r_torso.yaw,a.r_torso.pitch});
    const auto hp=guest_motion::living_health(a.GetfHealth());if(!look||!hp)return {};
    companion_input::BodyPose pose{{std::int32_t(std::lround(actual.foot.x*100)),std::int32_t(std::lround(actual.foot.y*100)),std::int32_t(std::lround(actual.foot.z*100))},
        look->yaw,*hp};
    if(!companion_input::valid(pose)||look->pitch< -8900||look->pitch>8900||!refresh_resources())return {};
    u64 still{};if(!active_body_intact()||!body_native_exact(still)||still!=actual.step)return {};
    double path{};if(!oxrmp_read_host_foot_path(&level->ObjectSpace,&level->Objects,body,&a,actual.step,path))return {};
    active_sample_=ActiveSample{pose,look->pitch,actual.step,path};return active_sample_;
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool HostParticipant::primary_motion_pair(bool arm)const noexcept{
    auto* level=anchor();if(!level||!active_body_intact()||!level->bReady||!level->game||
       !g_actor||g_actor==actor_||level->CurrentControlEntity()!=g_actor||!g_actor->g_Alive()||!g_actor->getReady()||
       g_actor->getDestroy()||g_actor->Holder()||g_actor->physics_shell()||Device.Paused())return false;
    auto* support=g_actor->character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* other=movement?movement->PHCharacter():nullptr;
    if(!other||movement->ParentObject()!=static_cast<IGameObject*>(g_actor)||movement->PHCapture())return false;
    auto* managed=resources_->movement->PHCharacter();OXRMPHostPrimaryContactSample contacts{};
    if(arm&&!oxrmp_arm_host_actor0_primary_contact(&level->ObjectSpace,&level->Objects,managed,actor_,other,g_actor))return false;
    // The pair is available even when apart. Never invent contact, force
    // actors together or arm the model-less cold-test route in gameplay.
    return oxrmp_read_host_actor0_primary_contact(&level->ObjectSpace,&level->Objects,managed,actor_,other,g_actor,contacts);
}
#endif
bool HostParticipant::close_body()noexcept{
    if(!active_body_bound_)return true;
    if(resource_busy_||!resources_)return false;
    auto* level=anchor();if(!level||!base_dormant()||!resources_->movement)return false;
    auto* body=resources_->movement->PHCharacter();if(!body)return false;
    // Role may already be revoked. Exact still-owned native object/world must
    // retire synchronously, before actor CForm/model or controller deletion.
    resource_busy_=true;struct Busy{bool& active;~Busy(){active=false;}} busy{resource_busy_};
    if(!oxrmp_destroy_host_participant_body(&level->ObjectSpace,&level->Objects,body,actor_))return false;
    active_body_bound_=false;active_sample_.reset();active_role_={};
    if(active_body_life_){active_body_life_->retire();active_body_life_.reset();}
    return true;
}
}

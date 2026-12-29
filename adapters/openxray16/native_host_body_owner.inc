// Real host solver body of the exact already prepared and protected CActor.
// Registry alone can invoke activation AFTER the managed deny-only Book claim.
// A real static-only solver sample is not a full gameplay/action grant.
#include "native_host_foot_path.hpp"
#include "native_guest_motion_native.hpp"
#include "managed_weapon_visual_native.hpp"
#include "managed_projectile.hpp"
#include "managed_zone_damage_native.hpp"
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
// The protected nonstory CActor does not enter generic net_Spawn/Load, so
// the default immunity coefficient (1.0) is NOT evidence of the game's
// selected difficulty. Validate every read performed by the two stock APIs.
namespace {
bool damage_settings(){
    if(!pSettings||!g_actor||g_SingleGameDifficulty<egdNovice||g_SingleGameDifficulty>egdMaster||
       !pSettings->line_exist("actor","immunities_sect"))return false;
    const auto* name=get_token_name(difficulty_type_token,g_SingleGameDifficulty);
    if(!name||!*name||xr_strlen(name)>48)return false;
    const auto base=pSettings->r_string("actor","immunities_sect");if(!base||!*base||xr_strlen(base)>127)return false;
    const std::string imm=std::string("actor_immunities_")+name,thd=std::string("actor_thd_")+name,prob=std::string("hit_probability_")+name;
    auto finite_value=[](const char* sect,const char* key,float lo,float hi){
        if(!pSettings->section_exist(sect)||!pSettings->line_exist(sect,key))return false;
        float value{};return guest_actor::numbers(pSettings->r_string(sect,key),1,&value)&&value>=lo&&value<=hi&&pSettings->r_float(sect,key)==value;
    };
    for(const char* sect:std::array<const char*,2>{base,imm.c_str()}){
        for(const auto* key:{"burn_immunity","strike_immunity","shock_immunity","wound_immunity","radiation_immunity",
            "telepatic_immunity","chemical_burn_immunity","explosion_immunity","fire_wound_immunity"})
            if(!finite_value(sect,key,0,1000.f))return false;
        if(pSettings->line_exist(sect,"physic_strike_wound_immunity")&&!finite_value(sect,"physic_strike_wound_immunity",0,1000.f))return false;
    }
    if(!finite_value("actor",prob.c_str(),0,1)||!pSettings->section_exist(thd.c_str()))return false;
    for(const char* key:{"killing_hit_treshold","last_chance_health","invulnerable_time"})
        if(pSettings->line_exist(thd.c_str(),key)&&!finite_value(thd.c_str(),key,0,!std::strcmp(key,"invulnerable_time")?1.e6f:1.f))return false;
    return true;
}
}
bool HostParticipant::prepare_damage_difficulty(){
    if(!actor_||!g_actor||actor_==g_actor)return false;
    if(damage_difficulty_!=int(g_SingleGameDifficulty)){
        if(!damage_settings())return false; // no guessed immunity for an unknown mod/difficulty
        actor_->conditions().LoadImmunities(pSettings->r_string("actor","immunities_sect"),pSettings);
        actor_->OnDifficultyChanged(); // actual independent CActor: no global UI/actor0 mutation
        damage_difficulty_=int(g_SingleGameDifficulty);
    }
    return actor_->HitProbability()==g_actor->HitProbability();
}
bool HostParticipant::apply_static_impact(u64 after,u64 step,bool eligible,const WornStaticApply& worn){
    auto* level=anchor();if(!level||!resources_||!resources_->movement||!actor_||!active_body_intact()||!active_role_.alive())return false;
    auto& r=*resources_;auto* movement=r.movement;const auto& cfg=r.config.value;
    // The pre-writer and normal owner frame can inspect the same actual
    // solve. Preserve its one real contact only while this eligible role and
    // step remain exact. A second destructive stock read never invents one.
    if(!eligible||(r.landing_contact&&r.landing_contact->step!=step))r.landing_contact.reset();
    OXRMPHostStaticImpact contact{};
    if(!oxrmp_take_host_static_impact(&level->ObjectSpace,&level->Objects,movement->PHCharacter(),actor_,after,step,contact))return true;
    // Same stock local crash thresholds and damage block; use its unscaled
    // health-loss criterion for the two landing clips, not final HP.
    if(!eligible||!level->game||!OnServer()||GameID()!=eGameIDSingle)return true;
    if(movement->fMinCrashSpeed!=cfg.crash_min||movement->fMaxCrashSpeed!=cfg.crash_max||cfg.crash_max<=cfg.crash_min||
       (movement->block_damage_step_end!=u64(-1)&&contact.step<movement->block_damage_step_end))return true;
    const float power=contact.speed>cfg.crash_min?(contact.speed-cfg.crash_min)/(cfg.crash_max-cfg.crash_min):0.f;
    if(!std::isfinite(power)||power<0.f||power>1000.f)return true;
    if(contact.step==step&&contact.direction.y>.70710678f&&contact.speed>4.f)
        r.landing_contact=managed_avatar::LandingContact{step,contact.speed,fis_zero(power)?managed_avatar::LandingKind::light:managed_avatar::LandingKind::hard};
    // GodMode suppresses the damage mutation, not the actual landing pose.
    // Stock Game() is resolved above, never through an invented singleton.
    if(power<=0.f||GodMode())return true;
    // A real worn native slot cannot silently skip an accepted collision.
    // The exact Registry owner settles this same destructive contact read;
    // no second solver query or synthetic static damage is introduced.
    if(actor_->GetOutfit())return worn&&worn(power,{contact.direction.x,contact.direction.y,contact.direction.z});
    if(!prepare_damage_difficulty()||actor_->conditions().GetHitImmunity(ALife::eHitTypeStrike)!=g_actor->conditions().GetHitImmunity(ALife::eHitTypeStrike))return true;
    if(wound_clock_bound_&&!damage_wound_owner())return false;
    return actor_->conditions().OXRMP_ApplyStaticStrike(actor_,power,contact.direction,wound_clock_bound_);
}
bool HostParticipant::prepare_worn_static_damage(const CCustomOutfit* armor){
    return armor&&actor_&&g_actor&&actor_->GetOutfit()==armor&&active_body_intact()&&wound_clock_bound_&&
        damage_wound_owner(armor)&&prepare_damage_difficulty()&&
        actor_->conditions().GetHitImmunity(ALife::eHitTypeStrike)==g_actor->conditions().GetHitImmunity(ALife::eHitTypeStrike);
}
bool HostParticipant::apply_worn_static_damage(float power,const std::array<float,3>& direction,const managed_projectile::ArmorImpact& armor,bool& attempted){
    attempted=false;
    if(!prepare_worn_static_damage(armor.outfit)||GodMode()||armor.adds_wound)return false;
    return actor_->conditions().OXRMP_ApplyStaticStrike(actor_,power,Fvector().set(direction[0],direction[1],direction[2]),true,&armor,&attempted);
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
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool HostParticipant::melee_motion_ready(u64 step)const noexcept{
    // Same living native CharacterPhysicsSupport::in_Hit domain as the
    // exact zone motion receiver; the stock Wound impulse adds native force.
    auto* level=anchor();
    if(!step||!level||!actor_||!actor_->g_Alive()||actor_->PPhysicsShell()||!active_body_intact()||!resources_||!resources_->movement)return false;
    auto* support=actor_->character_physics_support();
    if(!support||support!=resources_->support||support->Type()!=CCharacterPhysicsSupport::etActor||
       support->m_eState!=CCharacterPhysicsSupport::esAlive||support->m_flags.test(CCharacterPhysicsSupport::fl_block_hit)||
       support->movement()!=resources_->movement)return false;
    auto* body=resources_->movement->PHCharacter();OXRMPHostBodySample before{};
    if(!body||!body->CastActorCharacter()||body->PhysicsRefObject()!=actor_||
       !oxrmp_read_host_participant_body(&level->ObjectSpace,&level->Objects,body,actor_,before)||before.step!=step)return false;
    const auto env=body->CheckInvironment();return env==peOnGround||env==peAtWall||env==peInAir;
}
bool HostParticipant::apply_zone_motion(const managed_zone_damage::Impact& hit,u64 step){
    namespace zd=managed_zone_damage;
    if(!zd::valid(hit)||!step||step<=hit.step)return false;
    if(!zd::stops_ground_motion(hit.type))return true;
    // Original CCharacterPhysicsSupport::in_Hit -> CPHMovementControl::ApplyHit
    // for a living actor without an active shell. Stock Burn/Shock/Strike
    // ignore P and stop velocity only on ground/wall; never invent knockback
    // from the zone's nominal impulse or call the global CActor::Hit path.
    auto* level=anchor();const auto type=zd::stock_type(hit.type);
    if(!type||!level||!actor_||!actor_->g_Alive()||actor_->PPhysicsShell()||!active_body_intact()||!resources_||!resources_->movement)return false;
    auto* support=actor_->character_physics_support();
    if(!support||support!=resources_->support||support->Type()!=CCharacterPhysicsSupport::etActor||
       support->m_eState!=CCharacterPhysicsSupport::esAlive||support->m_flags.test(CCharacterPhysicsSupport::fl_block_hit)||
       support->movement()!=resources_->movement)return false;
    auto* movement=resources_->movement;auto* body=movement->PHCharacter();OXRMPHostBodySample before{},after{};
    if(!body||!body->CastActorCharacter()||body->PhysicsRefObject()!=actor_||
       !oxrmp_read_host_participant_body(&level->ObjectSpace,&level->Objects,body,actor_,before)||before.step!=step)return false;
    const auto env=body->CheckInvironment();
    if(env!=peOnGround&&env!=peAtWall&&env!=peInAir)return false;
    const auto old=movement->eEnvironment,older=movement->eOldEnvironment;
    // Reborrow actual solver environment for the stock receiver, then
    // restore only its cached interval; HostController::observe owns the
    // regular next environment/pose sample and must see the real transition.
    struct Restore{CPHMovementControl::EEnvironment& now,&previous;CPHMovementControl::EEnvironment old,older;
        ~Restore(){now=old;previous=older;}} restore{movement->eEnvironment,movement->eOldEnvironment,old,older};
    movement->CheckEnvironment(before.foot);
    const auto expected=env==peOnGround?CPHMovementControl::peOnGround:env==peAtWall?CPHMovementControl::peAtWall:CPHMovementControl::peInAir;
    if(movement->Environment()!=expected)return false;
    movement->ApplyHit(Fvector().set(hit.direction[0],hit.direction[1],hit.direction[2]),0.f,*type);
    if(!oxrmp_read_host_participant_body(&level->ObjectSpace,&level->Objects,body,actor_,after)||after.step!=step||
       before.foot.x!=after.foot.x||before.foot.y!=after.foot.y||before.foot.z!=after.foot.z)return false;
    return env==peInAir?before.velocity.x==after.velocity.x&&before.velocity.y==after.velocity.y&&before.velocity.z==after.velocity.z:
        after.velocity.x==0.f&&after.velocity.y==0.f&&after.velocity.z==0.f;
}
#endif
bool HostParticipant::active_body_intact()const noexcept{
    u64 step{};
    return active_body_life_&&active_body_life_->mark().alive()&&active_role_.alive()&&
        actor_life_&&actor_life_->mark().alive()&&controller_life_&&controller_life_->mark().alive()&&body_native_exact(step);
}
std::optional<lifetime::Mark> HostParticipant::active_body_witness()const noexcept{
    return active_body_intact()?std::optional<lifetime::Mark>(active_body_life_->mark()):std::nullopt;
}
std::optional<HostParticipant::ActiveSample> HostParticipant::observe_body(const guest_motion::SolvedBody& solved){
    auto* level=anchor();if(!level||!active_body_intact()||!resources_||resource_busy_||(resources_->retained_jacket_skin&&!committed_jacket())||!resource_owners_distinct())return {};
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
    if(!companion_input::valid(pose)||look->pitch< -8900||look->pitch>8900||
       solved.step!=actual.step||!(solved.body==pose)||solved.pitch!=look->pitch)return {};
    // The protected native body owns a real installed rig and CForm. Drive
    // its genuine looping pose BEFORE refreshing the CForm bounds; the
    // displayed avatar will copy these exact calculated stock bones.
    auto& r=*resources_;auto* k=r.model?r.model->dcast_PKinematics():nullptr;
    auto* anim=r.model?r.model->dcast_PKinematicsAnimated():nullptr;
    const auto motion=managed_avatar::solved(solved.stance,pose.yaw,solved.velocity,solved.grounded,solved.at_wall,solved.moving,
        isActorAccelerated(a.mstate_real,a.IsZoomAimingMode()),(a.mstate_real&mcSprint)!=0);
    // Exact current native custody or a genuine empty hand. An owned
    // visible CWeapon can select its own loaded stock hold/aim torso; a
    // real active one-shot is preserved only if the rig already plays it.
    // Unknown custody/clip hides this display, not the physical body.
    const auto equipment=managed_weapon_visual::sample(a,identity_);
    const auto* weapon=equipment&&equipment->held?&equipment->held->state:nullptr;
    const auto landing=r.landing.observe(actual.step,solved.elapsed_seconds,solved.stance,solved.grounded,solved.at_wall,
        solved.support_contact,r.movement->gcontact_Was,r.landing_contact,s_fFallTime);
    r.landing_contact.reset(); // local exact one-step source consumed by presentation
    const auto paid=paid_pm_presentation();
    const bool animated=k&&anim&&equipment&&motion&&r.animation.apply(*anim,*k,*motion,actual.step,weapon,landing,paid?&paid->cue:nullptr);
    if(!refresh_resources())return {};
    u64 still{};if(!active_body_intact()||!body_native_exact(still)||still!=actual.step)return {};
    auto rig=animated?managed_avatar::capture(*k,a.XFORM(),r.name,a.ID(),pose,actual.step):std::nullopt;
    bool exact_muzzle=false;
    if(rig){
        const auto verified=managed_weapon_visual::sample(a,identity_,true);
        if(!verified||!equipment||!(*verified==*equipment))rig.reset();
        else if(verified->held){
            const auto& h=*verified->held;
            rig->held=managed_avatar::Held{h.native_item,h.held,h.model,h.addons};
            if(!managed_avatar::valid(*rig,pose))rig.reset();
            else exact_muzzle=verified->private_pm&&verified->muzzle_ready;
        }
    }
    // Actual stock actor accuracy inputs are prepared from local actor LTX.
    // Use consecutive *completed* private native first-eye samples; stock
    // ActorCameras::cam_Update is not entered for this detached body.
    r.accuracy_step=0;
    const auto view=a.cam_FirstEye()->Direction();
    const auto angular=r.angular.observe(actual.step,solved.elapsed_seconds,{view.x,view.y,view.z});
    if(angular){
        a.fCurAVelocity=*angular;a.vPrevCamDir=view;
        // GetWeaponAccuracy reads native current CWeapon PDM, controller
        // velocity, movement flags and this actual angular velocity. Do
        // not call it with an unprepared PM or unknown modified config.
        const auto live=stock_accuracy_config();
        if(exact_muzzle&&r.accuracy_config&&live==r.accuracy_config&&!a.IsZoomAimingMode()){
            const auto& d=*live;
            if(a.m_fDispBase==deg2rad(d[0])&&a.m_fDispAim==deg2rad(d[1])&&a.m_fDispVelFactor==d[2]&&
               a.m_fDispAccelFactor==d[3]&&a.m_fDispCrouchFactor==d[4]&&a.m_fDispCrouchNoAccelFactor==d[5]&&
               std::isfinite(r.movement->GetVelocityActual())&&r.movement->GetVelocityActual()>=0.f){
                const auto accuracy=a.GetWeaponAccuracy(); // actual stock game mechanic, read-only
                if(std::isfinite(accuracy)&&accuracy>=0.f&&accuracy<=PI){
                    r.accuracy_step=actual.step;r.accuracy_rate=*angular;r.accuracy_value=accuracy;
                }
            }
        }
    }
    const bool accuracy_ready=r.accuracy_step==actual.step;
    if(r.exact_accuracy_available!=accuracy_ready){
        Msg("OXRMP managed PM: actual stock actor accuracy resources %s (no trigger/hit authority)",accuracy_ready?"current":"unavailable");
        r.exact_accuracy_available=accuracy_ready;
    }
    if(r.exact_muzzle_available!=exact_muzzle){
        Msg("OXRMP managed PM: actual stock fire/muzzle resources %s (no trigger/hit authority)",exact_muzzle?"current":"unavailable");
        r.exact_muzzle_available=exact_muzzle;
    }
    if(r.exact_visual_available!=bool(rig)){
        Msg("OXRMP managed avatar: exact native skeletal presentation %s",rig?"current":"unavailable");
        r.exact_visual_available=bool(rig);
    }
    double path{};if(!oxrmp_read_host_foot_path(&level->ObjectSpace,&level->Objects,body,&a,actual.step,path))return {};
    active_sample_=ActiveSample{pose,look->pitch,actual.step,path,std::move(rig)};return active_sample_;
}
// The Registry invokes this only AFTER exact native shot/refill/whole-bag
// settlement. A detached clip is optional presentation, never a new shot.
void HostParticipant::note_paid_pm(u64 step,bool reload,bool empty_reload)noexcept{
    try{
        u64 still{};if(!resources_||!actor_||!actor_->g_Alive()||!active_role_.alive()||!body_native_exact(still)||still!=step||
           !active_body_intact()||resources_->paid_pm_sequence==UINT64_MAX)return;
        const auto held=managed_weapon_visual::sample(*actor_,identity_);
        if(!held||!held->private_pm||!held->held||!held->held->model)return;
        auto& r=*resources_;using namespace native_pm_presentation;
        const auto section=section_from_held(held->held->held);if(!section)return;
        Cue cue{r.paid_pm_sequence+1,held->held->model,reload?native_pm_presentation::Kind::reload:native_pm_presentation::Kind::fire,0,reload&&empty_reload,*section};
        if(!matches_visual_addons(cue,held->held->addons))return;
        ++r.paid_pm_sequence;
        r.paid_pm=Resources::PaidPM{cue,std::chrono::steady_clock::now(),held->held->native_item,actor_->Visual()};
        r.paid_pm_sound.play(cue,actor_->Position()); // actual stock installed original sound, no AI side effect
    }catch(...){}
}
std::optional<native_pm_presentation::Sample> HostParticipant::paid_pm_presentation()const noexcept{
    try{
        using namespace native_pm_presentation;
        if(!resources_||!resources_->paid_pm||!actor_||!actor_->g_Alive()||!active_role_.alive()||
           actor_->Visual()!=resources_->paid_pm->rig||Device.Paused())return {};
        const auto& paid=*resources_->paid_pm;const auto now=std::chrono::steady_clock::now();
        if(now<paid.at||now-paid.at>=std::chrono::milliseconds(lifetime_ms))return {};
        const auto held=managed_weapon_visual::sample(*actor_,identity_);
        if(!held||!held->private_pm||!held->held||held->held->held!=held_section(paid.cue)||
           held->held->native_item!=paid.item||held->held->model!=paid.cue.held_model||!matches_visual_addons(paid.cue,held->held->addons))return {};
        auto cue=paid.cue;cue.age_ms=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-paid.at).count());
        auto state=held->held->state;
        state.phase=cue.kind==native_pm_presentation::Kind::fire?stock_weapon_animation::Phase::fire:stock_weapon_animation::Phase::reload;
        const auto kind=cue.kind==native_pm_presentation::Kind::fire?visual_overlay::Kind::fire:visual_overlay::Kind::reload;
        const auto names=stock_weapon_animation::action_names(state,kind);
        // Only the actual current native blend, not merely the authored
        // cycle name selected above, can enter the read-only scene image.
        Sample out{cue,resources_->animation.paid_current(cue)?visual_overlay::active_clip(*actor_,kind,&names):0};
        if(out.clip&&kind==visual_overlay::Kind::reload)if(auto* anim=actor_->Visual()->dcast_PKinematicsAnimated()){
            const auto motion=visual_overlay::resolve_local_clip(*anim,out.clip,kind);
            out.reload_phase=resources_->animation.observe_paid_reload(*anim,cue,motion);
            if(!valid_reload_phase(cue,out.clip,out.reload_phase))out.reload_phase.reset();
        }
        return out;
    }catch(...){return {};}
}
// Future owner-frame stock shot code must reborrow this same actual solved
// step, current camera and exact native PM again. A cached diagnostic flag,
// earlier controller command or peer-sent angle is not an accuracy witness.
std::optional<float> HostParticipant::private_weapon_accuracy(u64 step)const noexcept{
    try{
        u64 still{};
        if(!step||!active_sample_||active_sample_->step!=step||!active_sample_->rig||!active_sample_->rig->held||
           !resources_||resources_->accuracy_step!=step||!active_body_intact()||!body_native_exact(still)||still!=step||!resource_owners_distinct())return {};
        const auto& r=*resources_;auto& a=*actor_; // pinned cam_FirstEye() accessor is non-const
        const auto look=a.cam_FirstEye()->Direction();
        if(!r.angular.current(step,{look.x,look.y,look.z})||a.fCurAVelocity!=r.accuracy_rate||a.IsZoomAimingMode())return {};
        const auto cfg=stock_accuracy_config();if(!cfg||cfg!=r.accuracy_config)return {};
        const auto& d=*cfg;
        if(a.m_fDispBase!=deg2rad(d[0])||a.m_fDispAim!=deg2rad(d[1])||a.m_fDispVelFactor!=d[2]||
           a.m_fDispAccelFactor!=d[3]||a.m_fDispCrouchFactor!=d[4]||a.m_fDispCrouchNoAccelFactor!=d[5])return {};
        const auto item=managed_weapon_visual::sample(a,identity_,true);
        if(!item||!item->held||!item->private_pm||!item->muzzle_ready||
           !managed_avatar::matches_held(*active_sample_->rig,item->held->native_item,item->held->held,item->held->model,item->held->addons))return {};
        const auto accuracy=a.GetWeaponAccuracy();
        return std::isfinite(accuracy)&&accuracy>=0.f&&accuracy<=PI&&accuracy==r.accuracy_value?std::optional<float>(accuracy):std::nullopt;
    }catch(...){return {};}
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool HostParticipant::managed_admission_preflight(HostParticipant* const* prior,u32 count)const noexcept{
    try{
        auto* level=anchor();const auto actor_mark=actor_witness(),controller_mark=controller_resource_witness();
        if(!level||!actor_mark||!controller_mark||!resources_intact()||!resource_owners_distinct()||
           active_body_bound_||active_body_life_||active_role_.alive()||resource_busy_||!condition_config()||
           count>=bootstrap::max_managed_guests||(count&&!prior)||!level->bReady||!level->game||
           !g_actor||g_actor==actor_||level->CurrentControlEntity()!=g_actor||!g_actor->g_Alive()||!g_actor->getReady()||
           g_actor->getDestroy()||g_actor->Holder()||g_actor->physics_shell()||Device.Paused())return false;
        auto& a=*actor_;const auto& r=*resources_;auto* movement=r.movement;auto* body=movement?movement->PHCharacter():nullptr;
        if(!body||!movement->host_resource_dormant(&a,a.Position())||!guest_actor::body_config::current_local(r.config))return false;
        auto* support=g_actor->character_physics_support();auto* story_move=support?support->movement():nullptr;
        auto* story_body=story_move?story_move->PHCharacter():nullptr;
        if(!story_body||story_move->ParentObject()!=static_cast<IGameObject*>(g_actor)||story_move->PHCapture())return false;
        // Same exact installed standing capsule/material/controller values as
        // actual activate_body(), which independently repeats clearance.
        const auto& config=r.config.value;const auto size=config.standing_size();
        const auto radii=Fvector().set(config.restrictor_radius[0].value_or(.1f),config.restrictor_radius[1].value_or(.1f),config.restrictor_radius[2].value_or(.1f));
        const OXRMPPreparedBodyParams params{a.Position(),Fvector().set(size[0],size[1],size[2]),radii,
            r.config.actor_material,config.mass,config.air_control,movement->prepared_collision_factor(),config.jump_speed};
        std::array<OXRMPHostBodyOwner,bootstrap::max_managed_guests> exact{};
        // Registry has independently sampled each existing role. Resolve
        // retained pointers against the current owner bank after candidate
        // resource reads, and collect only trivial native pointer identities
        // without an engine callback across the array.
        const auto owners=owner_bank().snapshot();if(!owners)return false;
        for(u32 n=0;n<count;++n){
            auto* p=prior[n];if(!p||p==this||std::find(owners->begin(),owners->end(),p)==owners->end()||
               !p->owner_claimed_||!p->actor_||!p->active_body_bound_||!p->active_body_life_||!p->active_body_life_->mark().alive()||
               !p->active_role_.alive()||!p->resources_||!p->resources_->complete)return false;
            auto* other=p->resources_->movement?p->resources_->movement->PHCharacter():nullptr;
            if(!other)return false;exact[n]={other,p->actor_};
        }
        return oxrmp_preflight_host_body_party(&level->ObjectSpace,&level->Objects,body,&a,params,story_body,g_actor,exact.data(),count);
    }catch(...){return false;}
}
bool HostParticipant::primary_motion_pair(bool arm)const noexcept{
    auto* level=anchor();if(!level||!active_body_intact()||!resource_owners_distinct()||!level->bReady||!level->game||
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
    if(resources_){resources_->paid_pm.reset();resources_->paid_pm_sound.clear();}cancel_sleep();reset_survival_info();
    auto& r=*resources_;r.angular.reset();r.accuracy_step=0;r.exact_accuracy_available.reset();
    wound_clock_bound_=false;wound_clock_step_=0;wound_clock_game_=0;metabolism_clock_bound_=false;psy_clock_bound_=false;wound_medicine_.cancel();worn_medicine_armor_=nullptr;worn_medicine_role_={};worn_medicine_radiation_paid_=false;worn_medicine_belt_=0;
    if(active_body_life_){active_body_life_->retire();active_body_life_.reset();}
    return true;
}
}
// The same actual selected stock static solver contact, no second read.
// The native-only worn branch requires the exact owner/child wear scope;
// no generic armor, helmet, booster or unresolved condition delta.
bool CActorCondition::OXRMP_ApplyStaticStrike(CActor* owner,float power,const Fvector& direction,bool durable_wounds,
        const oxrmp::managed_projectile::ArmorImpact* armor,bool* attempted) noexcept{
    if(attempted)*attempted=false;
    if(armor&&(!attempted||!armor->outfit||!durable_wounds||armor->adds_wound||!std::isfinite(armor->effective)||
       armor->effective<0.f||armor->effective>power))return false;
    const auto* outfit=armor?armor->outfit:nullptr;
    if(!owner||owner!=m_object||owner==g_actor||!owner->g_Alive()||!CanBeHarmed()||
       !OXRMP_MotionConditionLoaded(owner)||!std::isfinite(power)||power<=0||!_valid(direction)||
       owner->inventory().GetOwner()!=static_cast<CInventoryOwner*>(owner)||owner->GetOutfit()!=outfit||
       (!armor&&owner->inventory().ItemFromSlot(OUTFIT_SLOT))||owner->inventory().ItemFromSlot(HELMET_SLOT)||
       (durable_wounds?!OXRMP_CaptureWounds(owner,outfit).has_value():!m_WoundVector.empty()||m_bIsBleeding)||!m_booster_influences.empty()||m_fBoostStrikeImmunity!=0.f||
       m_fDeltaHealth!=0.f||m_fDeltaPower!=0.f||m_fDeltaRadiation!=0.f||m_fDeltaPsyHealth!=0.f||
       !std::isfinite(m_fHealthHitPart)||m_fHealthHitPart<0||m_fHealthHitPart>100.f||
       !std::isfinite(m_fPowerHitPart)||m_fPowerHitPart<0||m_fPowerHitPart>100.f||!std::isfinite(Device.fTimeGlobal))return !armor;
    const auto before=armor?OXRMP_CaptureWounds(owner,outfit):std::nullopt;
    const auto immunity=armor?GetHitImmunity(ALife::eHitTypeStrike):0.f;
    const float effective=armor?armor->effective*immunity:0.f;
    const float expected_hp=effective*m_fHealthHitPart,expected_power=effective*m_fPowerHitPart;
    if(armor&&(!before||!std::isfinite(immunity)||immunity<0.f||immunity>1000.f||
       !std::isfinite(expected_hp)||!std::isfinite(expected_power)))return false;
    Fvector normal=direction;
    SHit hit(power,normal,static_cast<IGameObject*>(owner),BI_NONE,Fvector().set(0,0,0),0.f,ALife::eHitTypeStrike,0.f,false);
    hit.add_wound=false;
    // Original raw stock input, original self/BI_NONE identity and native
    // armor/immunity. The preview is never submitted as a second hit.
    CWound* actual{};
    try{if(attempted)*attempted=true;actual=CEntityCondition::ConditionHit(&hit);}catch(...){
        m_fDeltaHealth=0.f;m_fDeltaPower=0.f;return false;
    }
    const bool stock_result=!armor||(!actual&&m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp&&m_fDeltaPower==-expected_power&&
        m_fDeltaRadiation==0.f&&m_fDeltaPsyHealth==0.f);
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    if(!stock_result||!std::isfinite(GetHealth())||!std::isfinite(GetPower()))return false;
    return !armor||!owner->g_Alive()||OXRMP_CaptureWounds(owner,outfit)==before;
}

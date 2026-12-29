// Pinned actual CActor movement owner. No generic IR_/net_Spawn/g_Physics
// callback, raw peer packet, stock story actor, or manual body placement.
#include "native_guest_motion_native.hpp"
#include "runtime_api.hpp"
#include "managed_stamina.hpp"
#include "native_guest_orientation.hpp"
#include "prepared_guest_body_config.hpp"
#include "ActorCondition.h"
#include "ActorBackpack.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrPhysics/IColisiondamageInfo.h"
#include "xrPhysics/IPHWorld.h"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_host_foot_path.hpp"
#include "managed_projectile.hpp"
#include "xrPhysics/PhysicsCommon.h"
#endif
#include <chrono>
#include <cstdlib>
#include <thread>
extern ENGINE_API bool g_bRendering;
namespace oxrmp::guest_motion {
namespace {
using Scope=guest_story::Scope;
using Ticket=guest_story::Book::Ticket;
using Witness=guest_story::Book::Witness;
using Clock=std::chrono::steady_clock;
// Independent exact native movement custody slots. The higher-level story,
// inventory, physical contact and role ACK gates still decide admission.
ControllerOwners<bootstrap::max_managed_guests> active_owners;
Key key_of(const Scope& s){return {s.session,s.peer,s.generation,s.native_actor,s.native_client,s.lease_life};}
struct Resolved {Scope scope;CActor* actor;CPHMovementControl* movement;CPHCharacter* body;u64 step;};
ControllerSource source_of(const Resolved& r){
    const auto& s=r.scope;
    return {key_of(s),s.scene,r.actor,r.movement,r.body,s.managed?s.managed->birth:0,s.managed?s.managed->role:0};
}
bool bound(const HostController* owner,const Resolved& r){return active_owners.owns_exact(owner,source_of(r));}
bool context(const Scope& s,bool running){
    return guest_story::live(s)&&s.role==guest_story::Role::managed_host_participant&&s.managed&&g_pGameLevel&&s.scene==&Level()&&Level().Server&&Level().game&&
        g_pGamePersistent&&!GEnv.isDedicatedServer&&!g_bRendering&&(!running||(!Device.Paused()&&(!g_pGamePersistent->IsMainMenuActive()||runtime::shared_host_menu_running())));
}
CActor* exact_actor(const Scope& s,bool running){
    if(!context(s,running))return nullptr;
    auto* row=static_cast<IGameObject*>(const_cast<void*>(s.managed->row));
    // Ordinary stock lookup intentionally hides this protected row. Verify
    // exact current native slot before any typed cast or dereference.
    if(!row||!Level().Objects.OXRMP_ExactHostParticipant(row)||Level().Objects.net_Find(s.native_actor))return nullptr;
    auto* a=smart_cast<CActor*>(row);
    if(!a||s.actor!=a||a->getReady()||a->getDestroy()||!a->g_Alive()||a==g_actor||a->ID()!=s.native_actor||a->ID()==0||a->Holder()||
       a->physics_shell()||a->IsSheduled()||a->processing_enabled()||!a->cam_FirstEye()||a->cam_FirstEye()->GetOwner()!=static_cast<IGameObject*>(a)||
       !a->conditions().OXRMP_MotionConditionLoaded(a))return nullptr;
#ifndef MASTER_GOLD
    if(Engine.Sheduler.Registered(a))return nullptr; // never run ordinary stock motion concurrently
#endif
    return a;
}
std::optional<Resolved> resolve(const Ticket& ticket,const Witness& witness,bool running){
    const auto s=guest_story::native::verified_managed_controller_scope(ticket,witness);if(!s)return {};
    auto* a=exact_actor(*s,running);if(!a)return {};
    auto* support=a->character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* body=movement?movement->PHCharacter():nullptr;u64 step{};
    if(!movement||!body||movement->ParentObject()!=static_cast<IGameObject*>(a)||movement->PHCapture()||movement->bNonInteractiveMode||
       body->ForcedPhysicsControl()||!oxrmp_active_guest_motion_body(&Level().ObjectSpace,&Level().Objects,body,a,step))return {};
    const auto fresh=guest_story::native::verified_managed_controller_scope(ticket,witness);
    // Witness may synchronously hit lifecycle. Re-resolve current protected
    // actor/controller/body before touching an old pointer a second time.
    if(!fresh||!guest_story::same_owner_scope(*s,*fresh)||exact_actor(*fresh,running)!=a)return {};
    auto* alive_support=a->character_physics_support();auto* alive_movement=alive_support?alive_support->movement():nullptr;
    if(alive_movement!=movement||movement->PHCharacter()!=body||!oxrmp_active_guest_motion_body(&Level().ObjectSpace,&Level().Objects,body,a,step))return {};
    return Resolved{*fresh,a,movement,body,step};
}
// A managed action witness may synchronously hit lifecycle. Re-resolve the
// exact native row/controller/body directly afterward, before mutating them.
// This helper does not invoke another external proof callback after the ACK.
bool recheck(Resolved& r,bool running){
    if(exact_actor(r.scope,running)!=r.actor)return false;
    auto* support=r.actor->character_physics_support();auto* movement=support?support->movement():nullptr;
    return movement==r.movement&&movement->PHCharacter()==r.body&&!movement->PHCapture()&&!movement->bNonInteractiveMode&&
        !r.body->ForcedPhysicsControl()&&oxrmp_active_guest_motion_body(&Level().ObjectSpace,&Level().Objects,r.body,r.actor,r.step);
}
std::optional<Box> box_of(const Resolved& r){const auto b=r.movement->BoxID();return b<=2?std::optional<Box>(static_cast<Box>(b)):std::nullopt;}
bool finite(const Fvector& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
std::uint64_t millis(){return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count());}
std::optional<Factors> factors(CActor& a){
    // Exact installed local actor section, not external strings or a
    // constructor's partly unset m_fWalkAccel/etc. All normal coefficients
    // are read with the same stock CInifile API after strict scalar checks.
    if(!pSettings||!a.cNameSect().c_str()||std::string_view(a.cNameSect().c_str())!="actor")return {};
    Factors f;
    auto get=[&](const char* name,float& target,bool optional=false){
        if(!pSettings->line_exist("actor",name)){if(optional){target=1.f;return true;}return false;}
        const auto* raw=pSettings->r_string("actor",name);const auto v=raw?guest_actor::body_config::detail::scalar(raw):std::nullopt;
        if(!v||pSettings->r_float("actor",name)!=*v)return false;target=*v;return true;
    };
    if(!get("walk_accel",f.walk)||!get("run_coef",f.run)||!get("run_back_coef",f.run_back)||!get("walk_back_coef",f.walk_back)||
       !get("crouch_coef",f.crouch)||!get("walk_strafe_coef",f.walk_strafe,true)||!get("run_strafe_coef",f.run_strafe,true)||!get("jump_speed",f.jump_speed))return {};
    // Stock CActor::Load reads sprint_koef (not sprint_coef). A mod without
    // this valid local value retains normal walk/run; no guessed sprint.
    float sprint{};if(get("sprint_koef",sprint)&&sprint>0.f&&sprint<=16.f)f.sprint=sprint;
    const float weight=a.inventory().TotalWeight(),carry=a.MaxCarryWeight();
    if(!std::isfinite(weight)||weight<0||!std::isfinite(carry)||carry<=0)return {};
    if(const auto* pack=a.GetBackpack()){
        f.backpack_walk=pack->m_fWalkAccel;f.overweight=weight>carry?pack->m_fOverweightWalkK:1.f;
        f.jump_speed*=pack->m_fJumpSpeed; // actual own item, never multiply the base repeatedly
    }
    return valid(f)?std::optional<Factors>{f}:std::nullopt;
}
std::optional<Restrictions> restrictions(Resolved& r){
    auto& a=*r.actor;auto& c=a.conditions();
    const float weight=a.inventory().TotalWeight(),max_walk=a.MaxWalkWeight(),power=c.GetPower();
    const float max_power=c.GetMaxPower();
    if(!std::isfinite(weight)||weight<0||!std::isfinite(max_walk)||max_walk<=0||!std::isfinite(max_power)||max_power<=0||max_power>1.001f||
       !std::isfinite(power)||power<0||power>max_power+.001f)return {};
    const auto env=r.body->CheckInvironment();
    // Climbing/ladder state needs its own actual registered interaction role.
    if(env==peAtWall)return Restrictions{false,false,false,false,a.IsZoomAimingMode()};
    const bool move=!a.IsTalking()&&!c.IsCantWalk()&&weight<=max_walk;
    const bool run=move&&a.CanAccelerate(); // stock local condition/capture/acceleration lock (not HUD)
    // The pinned ordinary single-player Game().PlayerCanSprint defaults to
    // true. CActor::CanSprint still uses this actual actor's own hysteresis,
    // hold/outfit sprint restrictions and acceleration/block counter. No
    // MP player-state lookup or singleton actor substitution.
    const bool sprint=run&&env==peOnGround&&GameID()==eGameIDSingle&&a.CanSprint();
    return Restrictions{move,run,move&&power>0&&!r.body->JumpState(),env==peOnGround,a.IsZoomAimingMode(),sprint};
}
std::optional<Wish> current_look(CActor& a,Box stance){
    const float yaw=-a.cam_FirstEye()->GetWorldYaw(),pitch=-a.cam_FirstEye()->GetWorldPitch();
    if(!std::isfinite(yaw)||!std::isfinite(pitch)||std::abs(pitch)>1.55335f)return {};
    const double wrapped=std::remainder(double(yaw),2*3.14159265358979323846),rad=native_guest::orientation::rad;
    return Wish{{0,0,std::int16_t(std::clamp(std::lround(wrapped/rad),-18000L,18000L)),
        std::int16_t(std::clamp(std::lround(double(pitch)/rad),-8900L,8900L))},Pace::walk,stance!=Box::standing,false,false};
}
}
struct HostController::State {
    Scope scope;Inbox input;StepFence steps;Wish last_look;
    managed_stamina::Clock stamina_clock;
    std::thread::id thread=std::this_thread::get_id();
    JumpWindow jump_window{s_fJumpTime}; // exact stock CActor movement delay
    std::uint64_t initial_step{};
    std::uint64_t zone_force_queued{},zone_force_applied{},zone_force_serial{};
    Fvector zone_force{0.f,0.f,0.f}; // actual stock external buffer, shared zone and melee domains
    std::uint64_t melee_impulse_serial{};
    bool melee_force_queued{},melee_impulse_active{}; // actual native CPHCharacter external-impulse lifetime

    void suspend(std::uint64_t now)noexcept{input.suspend(now);stamina_clock.gap();}
    State(Scope proof,Wish look,u64 birth_step):scope(std::move(proof)),last_look(look),initial_step(birth_step){}
};
HostController::HostController()=default;
HostController::~HostController(){if(state_||active_owners.contains(this))std::abort();} // actual owner must close or prove native detach
bool HostController::open(const Ticket& ticket,const Witness& witness){
    if(thread_!=std::this_thread::get_id()||used_||state_||active_owners.contains(this))return false;
    const auto r=resolve(ticket,witness,true);if(!r)return false;
    const auto box=box_of(*r);if(!box||!factors(*r->actor))return false;
    const auto look=current_look(*r->actor,*box);if(!look)return false;
    auto next=std::make_unique<State>(r->scope,*look,r->step);if(!next->input.bind(key_of(r->scope)))return false;
    if(!active_owners.claim(this,source_of(*r)))return false;
    // The real detached CActor intentionally did not call stock reinit(),
    // which initializes the acceleration lock. Set only the exact movement-
    // owned initial fields once; otherwise CanAccelerate()/first observation
    // could read uninitialized values. Initial stance comes from native box,
    // not a magic stand flag or a new stock actor state/Ready.
    auto& a=*r->actor;const u32 initial=mcAccel|(*box==Box::standing?0u:u32(mcCrouch));
    a.m_time_lock_accel=0;a.mstate_old=a.mstate_real=a.mstate_wishful=initial;a.NET_SavedAccel.set(0,0,0);
    used_=true;state_=std::move(next);return true;
}
bool HostController::submit(const native_guest_motion::AcceptedWish& input,const Ticket& ticket,const Witness& witness){
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id())return false;
    auto r=resolve(ticket,witness,true);
    if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope))return false;
    const auto admitted=guest_story::native::verified_managed_motion_scope(ticket,witness);
    if(!recheck(*r,true)||!bound(this,*r))return false;
    const auto now=millis();
    if(!admitted||!guest_story::same_owner_scope(*admitted,r->scope)){state_->suspend(now);return false;}
    if(!input.live(now))return false;
    const auto& s=r->scope;const auto& f=input.sample().frame;const auto& lease=input.lease();
    if(!s.managed||f.solved.role!=s.managed->role||f.scope.identity.birth!=s.managed->birth||f.scope.grant!=s.managed->grant||
       f.scope.identity.id!=s.native_actor||f.scope.identity.native_client!=s.native_client||f.scope.identity.member!=s.member.player()||
       f.scope.world!=s.generation||lease.peer()!=s.peer||lease.session()!=s.session||lease.world()!=s.generation||
       !lease.body_lifetime().same(s.lease_life)||!(f.scope.token==lease.offer().token))return false;
    return state_->input.push_received(key_of(s),input.sample(),now);
}
bool HostController::zone_pull_pending()const noexcept{
    return state_&&(state_->zone_force_queued||state_->zone_force_applied||state_->melee_impulse_active);
}
bool HostController::queue_zone_pull(CActor& a,u64 step,u64 serial,const std::array<float,3>& force){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id()||
       !step||!serial||serial<=state_->zone_force_serial||step<state_->zone_force_queued||exact_actor(state_->scope,true)!=&a)return false;
    auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* body=movement?movement->PHCharacter():nullptr;
    if(!body)return false;
    Resolved r{state_->scope,&a,movement,body,step};
    if(!recheck(r,true)||!bound(this,r)||r.step!=step||movement->ParentObject()!=static_cast<IGameObject*>(&a))return false;
    const Fvector incoming=Fvector().set(force[0],force[1],force[2]);
    if(!finite(incoming)||incoming.square_magnitude()<=0.f||incoming.magnitude()>1000.001f)return false;
    auto& stock=movement->vExternalImpulse;
    const auto& prior=state_->zone_force;
    // Never consume an unowned external impulse or a different body's
    // force. The stock buffer is accumulated in original callback order.
    if(movement->bExernalImpulse!=bool(state_->zone_force_queued)||stock.x!=prior.x||stock.y!=prior.y||stock.z!=prior.z)return false;
    Fvector next;next.add(prior,incoming);
    // Preserve the original zone-only cap. A separately proven exact Wound
    // marker may already own the same stock accumulator's larger impulse.
    if(!finite(next)||next.magnitude()>(state_->melee_force_queued?32000000.f:64000.1f))return false;
    movement->AddControlVel(incoming);
    // Mark immediately: an unexpected readback must still fence retention.
    state_->zone_force_queued=step;state_->zone_force_serial=serial;state_->zone_force=next;
    return movement->bExernalImpulse&&stock.x==next.x&&stock.y==next.y&&stock.z==next.z;
#else
    (void)a;(void)step;(void)serial;(void)force;return false;
#endif
}
bool HostController::apply_melee_impulse(CActor& a,u64 step,u64 serial,const std::array<float,3>& components,float impulse){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id()||
       !step||!serial||serial<=state_->melee_impulse_serial||step<state_->zone_force_queued||
       exact_actor(state_->scope,true)!=&a||!managed_projectile::valid_melee_impulse(impulse)||
       !std::isfinite(fixed_step)||fixed_step<.005f||fixed_step>.25f)return false;
    auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* body=movement?movement->PHCharacter():nullptr;
    if(!body)return false;
    Resolved r{state_->scope,&a,movement,body,step};
    if(!recheck(r,true)||!bound(this,r)||r.step!=step||movement->ParentObject()!=static_cast<IGameObject*>(&a))return false;
    Fvector direction;direction.set(components[0],components[1],components[2]);
    if(!finite(direction)||!fsimilar(direction.square_magnitude(),1.f,EPS_L))return false;
    Fvector dimensions,foot,velocity;movement->Box().getsize(dimensions);body->GetPosition(foot);body->GetVelocity(velocity);
    OXRMPActiveGuestBodyFacts before{},after{};
    if(!finite(dimensions)||!finite(foot)||!finite(velocity)||!oxrmp_active_guest_body_facts(&Level().ObjectSpace,&Level().Objects,body,&a,dimensions,before)||
       before.world_step!=step||(before.external_impulse&&!state_->melee_impulse_active))return false;
    const bool force=!fis_zero(impulse); // exact stock ApplyImpulse early-out
    auto& stock=movement->vExternalImpulse;const auto& prior=state_->zone_force;
    if(movement->bExernalImpulse!=bool(state_->zone_force_queued)||stock.x!=prior.x||stock.y!=prior.y||stock.z!=prior.z)return false;
    Fvector next=prior;
    if(force){
        // Same binary32 arithmetic as CPHMovementControl::ApplyImpulse
        // (AddControlVel + actual CPHCharacter::ApplyImpulse). Check the
        // expected buffer before the stock receiver, never clamp its value.
        Fvector incoming;incoming.set(direction);incoming.mul(impulse/fixed_step);next.add(incoming);
        if(!finite(incoming)||!finite(next)||next.magnitude()>32000000.f)return false;
    }
    const auto env=body->CheckInvironment();
    if(env!=peOnGround&&env!=peAtWall&&env!=peInAir)return false;
    const auto old=movement->eEnvironment,older=movement->eOldEnvironment;
    struct Restore{CPHMovementControl::EEnvironment& now,&previous;CPHMovementControl::EEnvironment old,older;
        ~Restore(){now=old;previous=older;}} restore{movement->eEnvironment,movement->eOldEnvironment,old,older};
    movement->CheckEnvironment(foot);
    const auto expected=env==peOnGround?CPHMovementControl::peOnGround:env==peAtWall?CPHMovementControl::peAtWall:CPHMovementControl::peInAir;
    if(movement->Environment()!=expected)return false;
    // The true original living Wound receiver stops native ground/wall
    // velocity and applies the attack animation's exact physical impulse.
    // No direct SetPosition, invented recoil, knockback or second HP event.
    movement->ApplyHit(direction,impulse,ALife::eHitTypeWound);
    state_->melee_impulse_serial=serial;
    if(force){state_->zone_force_queued=step;state_->zone_force=next;state_->melee_force_queued=true;}
    state_->melee_impulse_active=force||before.external_impulse;
    // Fence ownership even on a failed postcondition. A real impulse remains
    // pending until a subsequent genuine native solve clears the stock flag.
    if(!recheck(r,true)||!bound(this,r)||r.step!=step||!oxrmp_active_guest_body_facts(&Level().ObjectSpace,&Level().Objects,body,&a,dimensions,after)||
       after.world_step!=step||after.body_step!=before.body_step||after.external_impulse!=state_->melee_impulse_active||
       movement->bExernalImpulse!=bool(state_->zone_force_queued)||stock.x!=next.x||stock.y!=next.y||stock.z!=next.z)return false;
    Fvector actual,new_velocity;body->GetPosition(actual);body->GetVelocity(new_velocity);
    if(!finite(actual)||!finite(new_velocity)||actual.x!=foot.x||actual.y!=foot.y||actual.z!=foot.z)return false;
    const bool stopped=new_velocity.x==0.f&&new_velocity.y==0.f&&new_velocity.z==0.f;
    const bool unchanged=new_velocity.x==velocity.x&&new_velocity.y==velocity.y&&new_velocity.z==velocity.z;
    // In air stock ApplyImpulse may ignore a second impulse already active;
    // its original accumulator is still updated above. On ground/wall the
    // actual stock ApplyHit unconditionally stops velocity before that call.
    return env!=peInAir?stopped:force&&!before.external_impulse?stopped:unchanged;
#else
    (void)a;(void)step;(void)serial;(void)components;(void)impulse;return false;
#endif
}
bool HostController::drive(const Ticket& ticket,const Witness& witness,const Witness& stance_phase){
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id())return false;
    auto r=resolve(ticket,witness,true);if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope))return false;
    const auto admitted=guest_story::native::verified_managed_motion_scope(ticket,witness);
    if(!recheck(*r,true)||!bound(this,*r)||!state_->steps.can_apply(Device.dwFrame,r->step))return false;
    const bool active=admitted&&guest_story::same_owner_scope(*admitted,r->scope);
    bool force_authorized=active;
    const auto now=millis();
    // A missing issued-grant ACK can be transient. Stop now without
    // retiring this inbox; actual role teardown remains irreversible.
    if(!active)state_->suspend(now);
    auto box=box_of(*r);auto limits=restrictions(*r);auto f=factors(*r->actor);if(!box||!limits||!f)return false;
    auto intent=active?state_->input.take(key_of(r->scope),now):std::nullopt;
    const bool had_input=bool(intent);
    const auto neutral=[&]{auto idle=state_->last_look;idle.axes.forward=idle.axes.side=0;idle.pace=Pace::walk;idle.jump=idle.aim=false;
        idle.crouch=*box!=Box::standing;return Intent{idle,false};};
    if(!intent)intent=neutral();
    const auto wanted=wanted_box(intent->wish,*limits);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(had_input&&wanted!=*box&&limits->grounded&&stance_phase){
        const auto permitted=guest_story::native::verified_managed_motion_scope(ticket,stance_phase);
        if(permitted&&guest_story::same_owner_scope(*permitted,r->scope)&&recheck(*r,true)&&bound(this,*r)){
            // Both sizes come only from the actual local CPHMovementControl.
            // If geometry or actor0 blocks it, the old box remains authoritative.
            Fvector before,next;r->movement->Box().getsize(before);
            const auto idx=static_cast<u32>(wanted);r->movement->Boxes()[idx].getsize(next);
            auto* story_support=g_actor?g_actor->character_physics_support():nullptr;
            auto* story_controller=story_support?story_support->movement():nullptr;
            if(story_controller&&oxrmp_try_host_primary_stance(&Level().ObjectSpace,&Level().Objects,r->body,r->actor,
                story_controller->PHCharacter(),g_actor,before,next)){
                // Native geometry already changed; publish actual stock
                // controller metadata without running SetBox a second time.
                r->movement->m_dwCurBox=idx;r->movement->aabb.set(r->movement->boxes[idx]);
            }
        }
        r=resolve(ticket,witness,true);if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope))return false;
        box=box_of(*r);limits=restrictions(*r);f=factors(*r->actor);if(!box||!limits||!f)return false;
    }
#else
    (void)wanted;(void)stance_phase;
#endif
    if(had_input){
        const auto last_ack=guest_story::native::verified_managed_motion_scope(ticket,witness);
        if(!recheck(*r,true)||!bound(this,*r))return false;
        // If callbacks/stance probe revoked ACK, zero the command and its
        // pulse; do not keep an old positive scope across native mutation.
        box=box_of(*r);limits=restrictions(*r);f=factors(*r->actor);if(!box||!limits||!f)return false;
        if(!last_ack||!guest_story::same_owner_scope(*last_ack,r->scope)){
            state_->suspend(millis());intent=neutral();force_authorized=false;
        }
    }
    if(!state_->jump_window.ready())limits->jump=false;
    const auto command=plan(*intent,*f,*limits,*box);if(!command||!state_->steps.apply(Device.dwFrame,r->step))return false;
    auto& a=*r->actor;auto* body=r->body;
    const auto rotation=native_guest::orientation::to_stock({command->yaw,command->pitch});
    // Native look is actual accepted stock actor orientation, separate from
    // physical translation. This host participant never owns Device camera.
    Fvector foot;body->GetPosition(foot);if(!finite(foot))return false;
    a.r_model_yaw=a.r_model_yaw_dest=rotation.model_yaw;a.r_model_yaw_delta=0.f;
    a.r_torso=SRotation(rotation.torso_yaw,rotation.torso_pitch,0.f);a.unaffected_r_torso=a.r_torso;a.r_torso_tgt_roll=0.f;
    a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(foot);
    a.cam_FirstEye()->Set(-rotation.torso_yaw,rotation.torso_pitch,0.f);Fvector noise;noise.set(0,0,0);a.cam_FirstEye()->Update(foot,noise);
    Fvector accel;accel.set(command->local_x,0,command->local_z);a.XFORM().transform_dir(accel);
    const auto direction=a.cam_FirstEye()->Direction();
    const auto native_look=current_look(a,*box);
    if(!native_look||!finite(accel)||!finite(direction)||std::abs(direction.magnitude()-1.f)>.001f||
       native_look->axes.pitch!=command->pitch||
       (native_look->axes.yaw!=command->yaw&&std::abs(int(native_look->axes.yaw)-int(command->yaw))!=36000))return false;
    // Exact physical controller operations used by stock Calculate, but NOT
    // generic g_Physics/Calculate (border Lua, raw GE_HIT, camera effects,
    // collision damage callback). Real host solver performs the motion.
    // Stock CActor::g_Physics copies NET_SavedAccel before Calculate's
    // external force branch. Keep the saved input distinct from the actual
    // native solver acceleration; the original visual/input semantics stay.
    const Fvector saved_input=accel;
    if(state_->zone_force_queued){
        auto* m=r->movement;const auto& force=m->vExternalImpulse;
        if(!force_authorized||r->step<state_->zone_force_queued||!m->bExernalImpulse||
           force.x!=state_->zone_force.x||force.y!=state_->zone_force.y||force.z!=state_->zone_force.z)return false;
        // Exact pinned CPHMovementControl::Calculate externally accumulated
        // force branch, before the original maximum velocity/acceleration.
        // It is a real ODE force, not a velocity/position overwrite.
        accel.add(force);if(!finite(accel))return false;
        body->ApplyForce(force);m->vExternalImpulse.set(0.f,0.f,0.f);m->bExernalImpulse=false;
        state_->zone_force.set(0.f,0.f,0.f);state_->zone_force_queued=0;state_->zone_force_applied=r->step;state_->melee_force_queued=false;
    }
    body->SetCamDir(direction);body->SetMaximumVelocity(accel.magnitude()/10.f);
    if(accel.square_magnitude()==0.f){if(!oxrmp_active_guest_body_stop(&Level().ObjectSpace,&Level().Objects,body,&a))return false;}
    else body->SetAcceleration(accel);
    bool jumped=false;
    if(command->jump){r->movement->SetJumpUpVelocity(command->jump_speed);body->Jump(accel);jumped=body->JumpState();
        if(jumped){if(!state_->jump_window.jump())return false;
            if(!GodMode()){auto& c=a.conditions();c.ConditionJump(a.inventory().TotalWeight()/a.MaxCarryWeight());
                c.SetPower(c.GetPower());}}} // stock GodMode exception also applies to the actual local jump
    u32 wish=(*box==Box::standing?0u:mcCrouch)|(!command->accelerated?mcAccel:0u);
    if(command->local_z>0)wish|=mcFwd;else if(command->local_z<0)wish|=mcBack;
    if(command->local_x>0)wish|=mcRStrafe;else if(command->local_x<0)wish|=mcLStrafe;
    if(jumped)wish|=mcJump;
    if(command->sprinting)wish|=mcSprint;
    a.mstate_wishful=wish;a.NET_SavedAccel.set(saved_input);state_->last_look=intent->wish;state_->last_look.jump=false;
    return true; // input was applied to real native controller; NOT a solved pose
}
std::optional<SolvedBody> HostController::observe(const Ticket& ticket,const Witness& witness){
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id())return {};
    const auto r=resolve(ticket,witness,true);if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope)||!state_->steps.observe(r->step))return {};
    const auto box=box_of(*r);if(!box)return {};
    Fvector dimensions;r->movement->Box().getsize(dimensions);OXRMPActiveGuestBodyFacts facts{};
    if(!finite(dimensions)||!oxrmp_active_guest_body_facts(&Level().ObjectSpace,&Level().Objects,r->body,r->actor,dimensions,facts)||
       facts.world_step!=r->step||facts.body_step<=state_->initial_step)return {}; // actual per-body solve after open, not world counter alone
    Fvector foot,velocity;r->body->GetPosition(foot);r->body->GetVelocity(velocity);auto& a=*r->actor;
    const auto hp=living_health(a.GetfHealth());
    if(!hp||!finite(foot)||!finite(velocity)||std::abs(foot.x)>100000.f||std::abs(foot.y)>100000.f||std::abs(foot.z)>100000.f)return {};
    const auto look=current_look(a,*box);if(!look)return {};
    const auto rotation=native_guest::orientation::to_stock({look->axes.yaw,look->axes.pitch});
    // Reconcile ONLY the local actor presentation/cache to actual stock ODE
    // solved position. Never SetPosition/SetVelocity on the physical body.
    a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(foot);
    auto* m=r->movement;m->vPosition.set(foot);m->vVelocity.set(velocity);m->fActualVelocity=velocity.magnitude();
    m->gcontact_Was=r->body->ContactWas();m->CheckEnvironment(foot);m->bSleep=false;
    // Do not clear collision-damage info; a separate actual authority owner
    // must process damage before these roles are enabled for gameplay.
    const bool jumping=r->body->JumpState(),moving=std::hypot(velocity.x,velocity.z)>=.2f;
    a.mstate_old=a.mstate_real;a.mstate_real=(moving?(a.mstate_wishful&mcAnyMove):0u)|
        (*box==Box::standing?0u:mcCrouch)|(a.mstate_wishful&mcAccel)|(jumping?mcJump:0u);
    const auto environment=r->body->CheckInvironment();
    if(environment!=peOnGround&&environment!=peAtWall&&environment!=peInAir)return {};
    if(!state_->jump_window.observe(r->step,facts.elapsed_seconds,environment==peOnGround,m->gcontact_Was))return {};
    if(environment==peOnGround&&moving&&!jumping&&*box==Box::standing&&(a.mstate_wishful&mcSprint)){
        const auto yaw=float(look->axes.yaw*native_guest::orientation::rad);
        const float actual_forward=std::sin(yaw)*velocity.x+std::cos(yaw)*velocity.z;
        const float actual_side=std::cos(yaw)*velocity.x-std::sin(yaw)*velocity.z;
        if(actual_forward>std::abs(actual_side))a.mstate_real|=mcSprint;
    }
    if(!jumping&&environment==peInAir)a.mstate_real|=mcFall;
    // Freeze the original CActor state selector at this completed solve.
    // Later same-step publication must never reobserve a changing UI/game
    // state, nor infer sprint from the requested wish or physical speed.
    using H=native_solved_body::HudMotion;auto hud_motion=H::unknown;
    CEntity::SEntityState hud_state{};
    if(a.g_State(hud_state)&&bool(hud_state.bJump)==jumping&&bool(hud_state.bCrouch)==(*box!=Box::standing)){
        hud_motion=hud_state.bSprint?H::sprint:a.AnyMove()?H::moving:H::idle;
        if((hud_motion==H::moving&&!moving)||(hud_motion==H::sprint&&(!moving||jumping||
           environment!=peOnGround||*box!=Box::standing)))hud_motion=H::unknown;
    }
    companion_input::BodyPose pose{{std::int32_t(std::lround(foot.x*100.f)),std::int32_t(std::lround(foot.y*100.f)),
        std::int32_t(std::lround(foot.z*100.f))},look->axes.yaw,*hp};
    if(!companion_input::valid(pose))return {};
    // Do not settle an applied external force from another body's/world
    // step or a sleeping/stale private sample. Actual native solve wins.
    if(state_->zone_force_applied&&facts.body_step>state_->zone_force_applied)state_->zone_force_applied=0;
    // Stock CPHCharacter keeps Wound impulse active for its own native
    // impulse interval. Do not clear that retention fence by timer or merely
    // observing the first step; only the real owner body can settle it.
    if(facts.external_impulse&&!state_->melee_impulse_active)return {};
    if(state_->melee_impulse_active&&!facts.external_impulse)state_->melee_impulse_active=false;
    return SolvedBody{pose,look->axes.pitch,{velocity.x,velocity.y,velocity.z},{dimensions.x,dimensions.y,dimensions.z},facts.wheel_radius,facts.step_seconds,facts.elapsed_seconds,
        *box,jumping,moving,environment==peOnGround,environment==peAtWall,facts.support_contact,r->step,facts.body_step,hud_motion};
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool HostController::stamina(const Ticket& ticket,const Witness& witness,std::uint64_t step){
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id())return false;
    auto r=resolve(ticket,witness,true);if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope))return false;
    const auto admitted=guest_story::native::verified_managed_motion_scope(ticket,witness);
    if(!recheck(*r,true)||!bound(this,*r)||r->step!=step)return false;
    const bool active=admitted&&guest_story::same_owner_scope(*admitted,r->scope);
    if(!active)state_->suspend(millis());
    const auto dt=state_->stamina_clock.advance(step,Level().GetGameTime(),Level().GetGameTimeFactor(),active&&!GodMode());
    if(!dt)return true;
    auto& a=*r->actor;const auto weight=a.inventory().TotalWeight(),base=a.MaxCarryWeight();
    if(!std::isfinite(weight)||weight<0.f||!std::isfinite(base)||base<=0.f)return true;
    // An unsupported modded stamina profile is not permission to fake
    // recovery or disconnect a still valid physical movement owner.
    (void)a.conditions().OXRMP_ManagedStamina(&a,*dt,weight/base);
    return true;
}
#endif
bool HostController::close(const Ticket& ticket,const Witness& witness)noexcept{
    try{
        if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id())return false;
        const auto r=resolve(ticket,witness,false);if(!r||!bound(this,*r)||!guest_story::same_owner_scope(state_->scope,r->scope))return false;
        Fvector stop;stop.set(0,0,0);if(!oxrmp_active_guest_body_stop(&Level().ObjectSpace,&Level().Objects,r->body,r->actor))return false;
        r->actor->mstate_wishful&=~(mcAnyMove|mcJump|mcSprint);r->actor->NET_SavedAccel.set(stop);
        if(!active_owners.release(this))return false;
        state_->input.retire();state_->steps.retire();state_.reset();return true;
    }catch(...){return false;}
}
bool HostController::retire_after_detach()noexcept{
    if(thread_!=std::this_thread::get_id()||!state_||!active_owners.owns(this)||state_->thread!=std::this_thread::get_id()||state_->scope.actor_life.alive())return false;
    // Registry retires actor mark only after actual body/model/protected row
    // teardown. Its independent CSE/client ownership may still be alive so
    // it can safely retire those stock rows after the movement controller.
    const auto& s=state_->scope;
    if(g_pGameLevel&&s.scene==&Level()){
        if(Level().Objects.OXRMP_IsHostParticipantID(s.native_actor)||Level().Objects.net_Find(s.native_actor)||
           g_actor==s.actor||Level().CurrentControlEntity()==s.managed->row||Level().CurrentViewEntity()==s.managed->row)return false;
    }else if(s.scene_life.alive())return false;
    if(!active_owners.release(this))return false;
    state_->input.retire();state_->steps.retire();state_.reset();return true;
}
}

#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_stamina_native.inc"
#endif

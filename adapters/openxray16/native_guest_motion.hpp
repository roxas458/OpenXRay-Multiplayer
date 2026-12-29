#pragma once
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <algorithm>
#include <array>
#include <mutex>
#include <thread>
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp::guest_motion {
// Local closed typed intent. No wire/native entity target, raw keyboard
// callback, position, velocity, health, item, fire, script or stock packet.
// A future transport must already have positively verified the actual role's
// exact session/peer/lease before calling the native owner. This is not a
// replacement for that proof or admission.
// Only the authoritative living actor may enter the pose stream. A small
// positive stock float must not round to the wire's invalid/dead zero.
inline std::optional<std::uint16_t> living_health(float actual)noexcept{
    if(!std::isfinite(actual)||actual<=0.f||actual>1.f)return {};
    return static_cast<std::uint16_t>(std::max(1L,std::lround(actual*1000.f)));
}
using native_guest_motion::Pace;
using native_guest_motion::Wish;
using native_guest_motion::valid;
struct Key {
    std::uint64_t session{},peer{};std::uint32_t world{};
    std::uint16_t actor{};std::uint32_t client{};lifetime::Mark lease;
};
inline bool valid(const Key& k)noexcept{
    return k.session&&k.peer>1&&(k.world&1u)&&k.actor&&k.actor!=UINT16_MAX&&k.client&&k.client!=UINT32_MAX&&k.lease.alive();
}
inline bool same(const Key& a,const Key& b)noexcept{
    return valid(a)&&valid(b)&&a.session==b.session&&a.peer==b.peer&&a.world==b.world&&a.actor==b.actor&&a.client==b.client&&a.lease.same(b.lease);
}
// Local ownership of the exact native actor/controller/body (NOT admission).
// Multiple distinct bodies can coexist in one host world, but no second
// controller may borrow the same actor, client, peer, lease, or solver.
// An expired network lease does not release a registered native body.
struct ControllerSource {
    Key key;
    const void* scene{};const void* actor{};const void* movement{};const void* body{};
    std::uint64_t birth{},role{};
};
inline bool valid(const ControllerSource& s)noexcept{
    return valid(s.key)&&s.scene&&s.actor&&s.movement&&s.body&&s.birth&&s.role;
}
inline bool same(const ControllerSource& a,const ControllerSource& b)noexcept{
    return same(a.key,b.key)&&a.scene==b.scene&&a.actor==b.actor&&a.movement==b.movement&&a.body==b.body&&a.birth==b.birth&&a.role==b.role;
}
template<std::size_t Capacity>class ControllerOwners final {
    struct Entry {const void* owner{};ControllerSource source;};
    std::array<std::optional<Entry>,Capacity> rows_{};
    mutable std::mutex mutex_;
    std::thread::id thread_{};
public:
    bool claim(const void* owner,const ControllerSource& source)noexcept{
        if(!owner||!valid(source))return false;
        std::lock_guard<std::mutex> lock(mutex_);
        const auto caller=std::this_thread::get_id();
        if(thread_!=std::thread::id{}&&thread_!=caller)return false;
        std::optional<Entry>* available=nullptr;
        for(auto& row:rows_){
            if(!row){if(!available)available=&row;continue;}
            const auto& a=row->source;const auto& b=source;
            if(row->owner==owner||a.scene!=b.scene||a.key.session!=b.key.session||a.key.world!=b.key.world||
               a.key.peer==b.key.peer||a.key.actor==b.key.actor||a.key.client==b.key.client||a.key.lease.same(b.key.lease)||
               a.actor==b.actor||a.movement==b.movement||a.body==b.body||a.birth==b.birth||a.role==b.role)return false;
        }
        if(!available)return false;
        thread_=caller;available->emplace(Entry{owner,source});return true;
    }
    bool contains(const void* owner)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        for(const auto& row:rows_)if(row&&row->owner==owner)return true;
        return false;
    }
    bool owns(const void* owner)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(thread_!=std::this_thread::get_id())return false;
        for(const auto& row:rows_)if(row&&row->owner==owner)return true;
        return false;
    }
    bool owns_exact(const void* owner,const ControllerSource& source)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(thread_!=std::this_thread::get_id()||!valid(source))return false;
        for(const auto& row:rows_)if(row&&row->owner==owner)return same(row->source,source);
        return false;
    }
    // Called only after the actual solver was stopped, or after the exact
    // actor/body lifetime was proved detached. No timeout or slot eviction.
    bool release(const void* owner)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(thread_!=std::this_thread::get_id())return false;
        for(auto& row:rows_)if(row&&row->owner==owner){
            row.reset();
            for(const auto& other:rows_)if(other)return true;
            thread_={};return true;
        }
        return false;
    }
};
struct Intent{Wish wish;bool jump{};}; // edge consumed once, not permission to jump
class Inbox final {
    std::optional<Key> key_;
    std::optional<Wish> sample_;
    std::uint32_t seen_{};
    std::uint64_t seen_at_{},sample_at_{},pulse_at_{},fence_at_{};
    bool held_jump_{},pulse_{},retired_{},fenced_{};
public:
    bool bind(const Key& k)noexcept{
        if(retired_||key_||!valid(k))return false;
        key_=k;return true;
    }
    void retire()noexcept{retired_=true;key_.reset();sample_.reset();pulse_=false;held_jump_=false;}
    // A current ACK may briefly be unavailable while the exact same role
    // remains live. Neutralize held movement/edge, but keep the one-shot
    // lifetime, sequence high-water and held button history. Only a new
    // receipt strictly after this owner-local gap may resume movement.
    void suspend(std::uint64_t now)noexcept{
        if(retired_)return;
        fenced_=true;fence_at_=std::max(fence_at_,now);sample_.reset();pulse_=false;
    }
    bool push(const Key& k,std::uint32_t seq,const Wish& wish,std::uint64_t now)noexcept{
        if(retired_||!key_||!same(*key_,k)||!valid(wish)||!seq||seq<=seen_||(seen_&&now<seen_at_)||
           (fenced_&&now<=fence_at_))return false;
        seen_=seq;seen_at_=now;
        const bool edge=wish.jump&&!held_jump_;held_jump_=wish.jump;
        // A rate-rejected fresh ordinal and its jump edge are consumed. A
        // later duplicate/held button cannot become a delayed action.
        if(sample_&&now-sample_at_<20)return false;
        sample_=wish;sample_at_=now;
        if(pulse_&&(now<pulse_at_||now-pulse_at_>=companion_input::hold_ms))pulse_=false;
        if(edge){pulse_=true;pulse_at_=now;}
        return true;
    }
    // Endpoint already screened the exact own role and the button edge on
    // original arrival. Never re-time a queued sample at owner-frame read.
    bool push_received(const Key& k,const native_guest_motion::Sample& s,std::uint64_t now)noexcept{
        const auto seq=s.frame.ordinal;const auto at=s.received_at;
        if(retired_||!key_||!same(*key_,k)||!valid(s.frame)||!seq||seq<=seen_||
           (seen_&&at<seen_at_)||(fenced_&&at<=fence_at_)||now<at||now-at>=companion_input::hold_ms||
           (s.jump_at&&(*s.jump_at>at||now<*s.jump_at)))return false;
        seen_=seq;seen_at_=at;
        if(pulse_&&(now<pulse_at_||now-pulse_at_>=companion_input::hold_ms))pulse_=false;
        sample_=s.frame.wish;sample_at_=at;
        if(s.jump_at&&(!fenced_||*s.jump_at>fence_at_)&&now-*s.jump_at<companion_input::hold_ms){pulse_=true;pulse_at_=*s.jump_at;}
        return true;
    }
    std::optional<Intent> take(const Key& k,std::uint64_t now)noexcept{
        if(retired_||!key_||!same(*key_,k))return {};
        if(!sample_||now<sample_at_||now-sample_at_>=companion_input::hold_ms){sample_.reset();pulse_=false;return {};}
        const bool current_pulse=pulse_&&now>=pulse_at_&&now-pulse_at_<companion_input::hold_ms;
        Intent out{*sample_,current_pulse};pulse_=false;return out;
    }
};
// Closed mapping of the actual stock standing/crouch collider ordinals.
// The requested box is not a state assertion; a failed native dynamic-box
// transition must keep the actual prior collider and recalculate acceleration.
enum class Box : std::uint8_t { standing=0,crouch_run=1,crouch_walk=2 };
inline bool valid(Box b)noexcept{return b==Box::standing||b==Box::crouch_run||b==Box::crouch_walk;}
struct Factors {
    float walk{},run{},run_back{},walk_back{},crouch{},walk_strafe{},run_strafe{},jump_speed{},backpack_walk=1.f,overweight=1.f,sprint{}; // zero = no supported installed sprint coefficient
};
inline bool valid(const Factors& f)noexcept{
    auto scale=[](float v){return std::isfinite(v)&&v>0.f&&v<=16.f;};
    return std::isfinite(f.walk)&&f.walk>0.f&&f.walk<=1000.f&&scale(f.run)&&scale(f.run_back)&&scale(f.walk_back)&&
        scale(f.crouch)&&scale(f.walk_strafe)&&scale(f.run_strafe)&&std::isfinite(f.jump_speed)&&f.jump_speed>0.f&&f.jump_speed<=20.f&&
        scale(f.backpack_walk)&&scale(f.overweight)&&(f.sprint==0.f||scale(f.sprint));
}
struct Restrictions {bool move{},run{},jump{},grounded{},actual_aim{},sprint{};};
inline bool wants_run(const Wish& w,const Restrictions& r)noexcept{
    return (w.pace==Pace::run||w.pace==Pace::sprint)&&r.run&&!r.actual_aim&&!w.aim;
}
inline Box wanted_box(const Wish& w,const Restrictions& r)noexcept{
    return w.crouch?(wants_run(w,r)?Box::crouch_run:Box::crouch_walk):Box::standing;
}
struct Plan {
    float local_x{},local_z{},jump_speed{};
    Box actual_box=Box::standing;
    bool accelerated{},jump{};
    std::int16_t yaw{},pitch{};
    bool sprinting{};
};
// Pinned CoP keyboard movement formula from CActor::g_cl_CheckControls:
// stock direction bits normalize the digital combination, then actual loaded
// walk/run/back/crouch/strafe/backpack scales. Bounded axes determine signs;
// there is no position import or synthesized physics. Exact forward sprint
// needs the actual stock condition and installed coefficient; ladder/weapon
// zoom remain outside this narrow movement role.
inline std::optional<Plan> plan(const Intent& intent,const Factors& f,const Restrictions& r,Box actual)noexcept{
    const auto& w=intent.wish;
    if(!valid(w)||!valid(f)||!valid(actual))return {};
    const bool run=wants_run(w,r)&&actual!=Box::crouch_walk;
    Plan result{0,0,f.jump_speed,actual,run,false,w.axes.yaw,w.axes.pitch};
    if(!r.move)return result;
    const int x=(w.axes.side>0)-(w.axes.side<0),z=(w.axes.forward>0)-(w.axes.forward<0);
    if(!r.grounded){ // actual stock airborne controls are direction only; native air-control factor applies later
        result.local_x=float(x);result.local_z=float(z);return result;
    }
    if(x||z){
        float scale=f.walk/std::sqrt(float(x*x+z*z));
        if(run)scale*=z<0?f.run_back:f.run;
        else if(z<0)scale*=f.walk_back;
        // Forward-only, standing and grounded. Other sprint wishes degrade
        // to normal requested run/walk, not a new physics mode. A jump edge
        // takes ordinary jump control rather than an unverified sprint jump.
        result.sprinting=run&&w.pace==Pace::sprint&&r.sprint&&f.sprint>0.f&&actual==Box::standing&&
            !w.crouch&&x==0&&z>0&&!intent.jump;
        if(actual!=Box::standing)scale*=f.crouch;
        else if(x)scale*=run?f.run_strafe:f.walk_strafe;
        scale*=f.backpack_walk*f.overweight;
        if(!std::isfinite(scale)||scale<0||scale>500.f)return {}; // native owner refuses implausible config, no clamp
        if(result.sprinting){
            const auto sprint_scale=scale*f.sprint;
            if(std::isfinite(sprint_scale)&&sprint_scale<=500.f)scale=sprint_scale;
            else result.sprinting=false; // unsupported aggregate sprint, preserve exact normal run
        }
        result.local_x=x*scale;result.local_z=z*scale;
    }
    // Stock CanJump does not require the player to stand. Keep the actual
    // resolved collider; the real physics character, not the client or a
    // temporary standing resize, decides whether the surface allows takeoff.
    result.jump=intent.jump&&r.jump&&r.grounded&&!w.aim&&!r.actual_aim;
    return result;
}
// Jump recovery is stock contact/ground time, not host wall time or guest
// input cadence. CActor resets its actual delay on ContactWas and counts
// down on ground. The protected actor has no generic movement tick; only
// its exact completed native solver samples may progress this clock. A
// ContactWas pulse resets the whole interval even after a long fall.
class JumpWindow final {
    const double delay_;std::uint64_t step_{};double elapsed_{},remaining_{};
    bool grounded_{};
public:
    explicit JumpWindow(float seconds)noexcept:delay_(std::isfinite(seconds)&&seconds>0.f&&seconds<=5.f?double(seconds):0.){}
    bool observe(std::uint64_t step,double elapsed,bool grounded,bool contact)noexcept{
        if(!delay_||!step||step<=step_||!std::isfinite(elapsed)||elapsed<=elapsed_)return false;
        if(contact)remaining_=delay_;
        // Do not bank airborne time or a gap crossing onto the ground. A
        // subsequent same-lifetime actual grounded solver interval counts.
        else if(step_&&grounded_&&grounded)remaining_=std::max(0.,remaining_-(elapsed-elapsed_));
        step_=step;elapsed_=elapsed;grounded_=grounded;return true;
    }
    bool ready()const noexcept{return step_&&grounded_&&remaining_<=0.;}
    bool jump()noexcept{if(!ready())return false;remaining_=delay_;return true;}
};
// Do not label commanded acceleration a completed movement. A native owner
// may apply once per actual owner frame and observe only a later real world
// solver step. No stock or peer-supplied time/position is used here.
class StepFence final {
    std::optional<std::uint32_t> frame_;
    std::uint64_t applied_{},observed_{};
    bool observed_once_{},retired_{};
public:
    bool can_apply(std::uint32_t frame,std::uint64_t step)const noexcept{
        return !retired_&&(!frame_||(frame>*frame_&&step>=applied_))&&(!observed_once_||step>=observed_);
    }
    bool apply(std::uint32_t frame,std::uint64_t step)noexcept{
        if(!can_apply(frame,step))return false;
        frame_=frame;applied_=step;return true;
    }
    bool observe(std::uint64_t step)noexcept{
        if(retired_||!frame_||step<=applied_||(observed_once_&&step<=observed_))return false;
        observed_=step;observed_once_=true;return true;
    }
    void retire()noexcept{retired_=true;}
};
}

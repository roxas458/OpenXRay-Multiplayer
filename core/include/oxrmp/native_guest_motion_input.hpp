#pragma once
#include "oxrmp/native_guest_role.hpp"
#include <chrono>

namespace oxrmp::native_guest_motion {
// Movement intent only. No raw stock key/action, packet, position/velocity,
// object target, health, item, script, fire or weapon-state operation exists.
enum class Pace : std::uint8_t { walk, run, sprint };
struct Wish {
    companion_input::Move axes{};
    Pace pace=Pace::walk;
    bool crouch{},aim{},jump{}; // aim is motion precision, not weapon zoom/fire
};
inline bool operator==(const Wish& a,const Wish& b){return a.axes==b.axes&&a.pace==b.pace&&a.crouch==b.crouch&&a.aim==b.aim&&a.jump==b.jump;}
inline bool valid(const Wish& w){return companion_input::valid(w.axes)&&(w.pace==Pace::walk||w.pace==Pace::run||w.pace==Pace::sprint);}
using Scope=native_guest_role::Scope;
using Solved=native_guest_role::Solved;
struct Frame {Scope scope;std::uint32_t ack_sequence{};Solved solved;std::uint32_t ordinal{};Wish wish;};
inline bool valid(const Frame& f){return native_guest_role::valid(f.scope)&&f.ack_sequence&&native_guest_role::valid(f.solved)&&f.ordinal&&valid(f.wish);}
inline bool exact_scope(const Scope& a,const Scope& b){return native_guest_role::same_owner(a,b)&&a.actor_sequence==b.actor_sequence&&a.game_sequence==b.game_sequence;}
inline bool exact_ack(const Frame& f,const native_guest_role::Frame& ack){return valid(f)&&native_guest_role::valid(ack)&&
    (ack.op==native_guest_role::Op::grant||ack.op==native_guest_role::Op::acknowledge)&&f.ack_sequence==ack.sequence&&f.solved==ack.solved&&exact_scope(f.scope,ack.scope);}
namespace wire {
namespace nr=native_guest_role;namespace c=bootstrap::wire::codec;
constexpr std::uint8_t op=6;
constexpr std::size_t size=nr::wire::size+13;
inline bool prefix(const std::uint8_t* d,std::size_t n){return nr::wire::prefix(d,n)&&n>=4&&d[3]==op;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    auto b=nr::wire::encode({nr::Op::acknowledge,f.scope,f.ack_sequence,f.solved});if(b.size()!=nr::wire::size)return {};
    b[3]=op;c::put(b,f.ordinal,4);c::put(b,int(f.wish.axes.forward)+100,2);c::put(b,int(f.wish.axes.side)+100,2);
    c::put(b,int(f.wish.axes.yaw)+18000,2);c::put(b,int(f.wish.axes.pitch)+8900,2);
    // Bit 16 is the explicit sprint wish. Existing walk/run encodings are
    // untouched; old receivers reject this new wish instead of interpreting
    // it as an unrelated stock action.
    b.push_back(std::uint8_t(f.wish.pace==Pace::run)|(f.wish.pace==Pace::sprint?16:0)|(f.wish.crouch?2:0)|(f.wish.aim?4:0)|(f.wish.jump?8:0));return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size)return {};
    std::array<std::uint8_t,nr::wire::size> base{};std::copy_n(d,base.size(),base.begin());base[3]=std::uint8_t(nr::Op::acknowledge);
    const auto ack=nr::wire::decode(base.data(),base.size());if(!ack)return {};
    c::Reader r{d+base.size(),n-base.size()};const auto ordinal=r.get(4),forward=r.get(2),side=r.get(2),yaw=r.get(2),pitch=r.get(2),flags=r.get(1);
    if(r.n||forward>200||side>200||yaw>36000||pitch>17800||flags>31||(flags&17)==17)return {};
    const Frame f{ack->scope,ack->sequence,ack->solved,std::uint32_t(ordinal),{{std::int16_t(int(forward)-100),std::int16_t(int(side)-100),
        std::int16_t(int(yaw)-18000),std::int16_t(int(pitch)-8900)},flags&16?Pace::sprint:flags&1?Pace::run:Pace::walk,bool(flags&2),bool(flags&4),bool(flags&8)}};
    return valid(f)?std::optional<Frame>(f):std::nullopt;
}
}
using Clock=std::chrono::steady_clock;
inline std::uint64_t millis(Clock::time_point t=Clock::now()){return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(t.time_since_epoch()).count());}
struct Sample {Frame frame;std::uint64_t received_at{};std::optional<std::uint64_t> jump_at;};
// One received sample and one edge per exact role, no deferred action queue.
// Time is host-local original receipt time, never sender clock/pose. A later
// movement sample cannot renew a stale jump or recreate a rate-rejected edge.
class Buffer final {
    std::optional<Scope> scope_;std::uint64_t role_{};
    std::uint32_t seen_{},suspended_through_{};std::uint64_t seen_at_{},accepted_at_{};
    std::optional<Sample> sample_,before_ack_;std::optional<std::uint64_t> jump_at_;
    bool held_{},accepted_{},retired_{};
public:
    bool push(const Frame& f,std::uint64_t now){
        if(retired_||!valid(f)||f.ack_sequence<=suspended_through_||(scope_&&(!native_guest_role::same_owner(*scope_,f.scope)||role_!=f.solved.role))||
           f.ordinal<=seen_||(seen_&&now<seen_at_))return false;
        if(!scope_){scope_=f.scope;role_=f.solved.role;}
        seen_=f.ordinal;seen_at_=now;
        if(before_ack_&&f.ordinal>=before_ack_->frame.ordinal)before_ack_.reset();
        const bool edge=f.wish.jump&&!held_;held_=f.wish.jump;
        if(accepted_&&now-accepted_at_<20){
            // Network polling can deliver normally spaced wishes together.
            // If that already accepted slot is STILL unconsumed, retain its
            // single newest real continuous intent (including releases/yaw).
            // This creates no additional rate slot, no delayed action, and
            // no jump edge from the rejected pulse. A consumed slot stays
            // consumed. The original host receipt time is not synthesized.
            if(sample_)sample_=Sample{f,now,{}};
            return false;
        }
        if(jump_at_&&(now<*jump_at_||now-*jump_at_>=companion_input::hold_ms))jump_at_.reset();
        if(edge)jump_at_=now;
        sample_=Sample{f,now,{}};accepted_at_=now;accepted_=true;return true;
    }
    // A disposable channel-two intent may arrive before its separate
    // ordered ACK. Keep at most ONE latest exact recently issued-copy
    // candidate. Staging changes no accepted ordinal, held state or jump;
    // only the independently received matching ACK can promote it.
    bool stage_before_ack(const Frame& f,const native_guest_role::Frame& issued,std::uint32_t ack_floor,std::uint64_t received){
        if(retired_||issued.op!=native_guest_role::Op::grant||!exact_ack(f,issued)||f.ack_sequence<=ack_floor||f.ack_sequence<=suspended_through_||
           (scope_&&(!native_guest_role::same_owner(*scope_,f.scope)||role_!=f.solved.role))||f.ordinal<=seen_||(seen_&&received<seen_at_)||
           (before_ack_&&(!native_guest_role::same_owner(before_ack_->frame.scope,f.scope)||before_ack_->frame.solved.role!=f.solved.role||
               f.ordinal<=before_ack_->frame.ordinal||f.ack_sequence<before_ack_->frame.ack_sequence||received<before_ack_->received_at)))return false;
        before_ack_=Sample{f,received,{}};return true;
    }
    bool confirm_ack(const native_guest_role::Frame& ack,std::uint64_t now){
        if(retired_||!before_ack_||ack.op!=native_guest_role::Op::acknowledge||!native_guest_role::valid(ack)||
           ack.sequence<before_ack_->frame.ack_sequence)return false;
        const auto candidate=*before_ack_;before_ack_.reset();
        if(!exact_ack(candidate.frame,ack)||now<candidate.received_at||now-candidate.received_at>=companion_input::hold_ms)return false;
        // The arrival time is never replaced with the later ACK time.
        // push retains the existing ordinal/rate/edge high-water checks.
        return push(candidate.frame,candidate.received_at);
    }
    std::optional<Sample> take(std::uint64_t now){
        if(retired_||!sample_)return {};
        auto out=*sample_;sample_.reset();
        if(now<out.received_at||now-out.received_at>=companion_input::hold_ms){jump_at_.reset();return {};}
        if(jump_at_&&now>=*jump_at_&&now-*jump_at_<companion_input::hold_ms)out.jump_at=jump_at_;
        jump_at_.reset();return out;
    }
    // Pause native input without releasing this acknowledged role. A stock
    // sleep boundary fences every actually issued pre-terminal grant, even
    // a disposable intent still queued ahead of its ACK or delayed on LAN.
    // Never lower the fence or re-time an old sample; a later independently
    // admitted actual native role ACK is required to resume.
    void suspend_through(std::uint32_t issued){
        suspended_through_=(std::max)(suspended_through_,issued);discard_pending();
    }
    void discard_pending(){sample_.reset();before_ack_.reset();jump_at_.reset();held_=false;}
    void retire(){retired_=true;sample_.reset();before_ack_.reset();jump_at_.reset();}
};
// Only the actual host Endpoint can mint this after exact current local
// paired lease + acknowledged host role + arrival validation. No peer can
// submit a prepared actor pose or a fake native solver acknowledgement.
class AcceptedWish final {
    friend class ::oxrmp::Endpoint;
    observer_control::Lease lease_;Sample sample_;
    AcceptedWish(const observer_control::Lease& lease,const Sample& sample):lease_(lease),sample_(sample){}
public:
    const observer_control::Lease& lease()const noexcept{return lease_;}
    const Sample& sample()const noexcept{return sample_;}
    bool live(std::uint64_t now)const noexcept{return lease_.alive()&&now>=sample_.received_at&&now-sample_.received_at<companion_input::hold_ms;}
};
}

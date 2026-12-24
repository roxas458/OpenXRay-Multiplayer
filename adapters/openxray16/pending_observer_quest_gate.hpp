#pragma once
#include "oxrmp/observer_control.hpp"
#include "oxrmp/personal_profile.hpp"
#include <chrono>

namespace oxrmp::pending_observer_quest {
// No raw CGameObject pointer, script, task ID, reward or inventory command.
// This local value names a previously validated stock story NPC incarnation.
struct Npc {
    std::uint16_t native_id{};std::uint64_t agent{};std::uint32_t story{};std::uint64_t section{};
    bool valid()const noexcept{return native_id&&native_id!=UINT16_MAX&&agent&&story!=UINT32_MAX&&section;}
    bool same(const Npc& b)const noexcept{return native_id==b.native_id&&agent==b.agent&&story==b.story&&section==b.section;}
};
inline bool same_binding(const personal::Binding& a,const personal::Binding& b)noexcept{
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
struct Prompt {
    observer_control::Lease lease;personal::Binding member;Npc npc;
    std::chrono::steady_clock::time_point created;
    bool valid()const noexcept{return lease.alive()&&npc.valid()&&member.manifest()==lease.offer().target.manifest&&
        member.campaign()==lease.offer().campaign&&member.player()!=personal::Guid{}&&member.player()!=member.campaign();}
    bool matches(const observer_control::Lease& live,const personal::Binding& binding,const Npc& contact)const noexcept{
        return valid()&&lease.same_lifetime(live)&&same_binding(member,binding)&&npc.same(contact);
    }
};
enum class Admission { accepted,unavailable,busy };
class Consent {
    std::optional<Prompt> awaiting_,confirmed_;
    std::chrono::steady_clock::time_point confirmed_at_{};
public:
    using Clock=std::chrono::steady_clock;
    static constexpr auto duration=std::chrono::seconds(8);
    static constexpr auto dispatch_window=std::chrono::milliseconds(500);
    bool raw()const noexcept{return awaiting_.has_value()||confirmed_.has_value();}
    bool confirmed()const noexcept{return confirmed_.has_value();}
    void clear()noexcept{awaiting_.reset();confirmed_.reset();confirmed_at_={};}
    const Prompt* pending(Clock::time_point now)const noexcept{
        return awaiting_&&awaiting_->valid()&&now>=awaiting_->created&&now-awaiting_->created<duration?&*awaiting_:nullptr;
    }
    Admission submit(const observer_control::Lease& lease,const personal::Binding& binding,const Npc& npc,Clock::time_point now){
        if(confirmed_||pending(now))return Admission::busy;
        clear();Prompt p{lease,binding,npc,now};if(!p.valid())return Admission::unavailable;
        awaiting_=std::move(p);return Admission::accepted;
    }
    // Only the explicit host input path may arm a prompt. Input can precede
    // this frame's native body update, so never reuse its previous proof.
    bool confirm(Clock::time_point now){
        if(confirmed_)return true;
        if(!awaiting_)return false;
        if(!pending(now)){clear();return true;}
        confirmed_=std::move(awaiting_);awaiting_.reset();confirmed_at_=now;return true;
    }
    // Only the next normal host owner frame may consume consent. No implicit
    // input, stale contact, delayed retry, or repeated native callback.
    std::optional<Prompt> dispatch(Clock::time_point now){
        if(!confirmed_)return {};
        auto p=std::move(confirmed_);const auto at=confirmed_at_;clear();
        if(!p||!p->valid()||now<at||now-at>=dispatch_window||now<p->created||now-p->created>=duration)return {};
        return p;
    }
};
}

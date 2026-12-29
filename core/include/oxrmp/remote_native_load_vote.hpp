#pragma once
#include "oxrmp/cop_campaign_maps.hpp"
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/remote_native_motion.hpp"
#include <array>

namespace oxrmp::remote_native_load_vote {
namespace nr=native_guest_role;using Clock=std::chrono::steady_clock;using Digest=checkpoint_transfer::Digest;
constexpr auto vote_ttl=std::chrono::seconds(30);
constexpr auto pulse_period=std::chrono::milliseconds(500);
enum class Phase:std::uint8_t {voting=1,unanimous,declined,cancelled};
enum class Choice:std::uint8_t {pending=0,yes,no};
struct State{
    std::uint64_t ticket{};bootstrap::BaselineId target;Phase phase=Phase::cancelled;Choice local=Choice::pending;
    std::uint8_t accepted{},required{};
    bool operator==(const State& b)const noexcept{return ticket==b.ticket&&target==b.target&&phase==b.phase&&local==b.local&&accepted==b.accepted&&required==b.required;}
};
inline bool target_ok(const bootstrap::BaselineId& b){return b.epoch&&b.level&&b.receipt&&checkpoint_size::valid_image(b.byte_count)&&b.generation;}
// Only catalogued original CoP campaign maps; the selected target is a
// host-local immutable checkpoint, not a network route command.
inline const char* stock_map(std::uint64_t level)noexcept{
    for(auto adapter:cop_campaign_maps::adapters)
        if(level==campaign_level_id(adapter))return cop_campaign_maps::name_of(adapter).data();
    return nullptr;
}
inline bool campaign_target(const Profile& current,const bootstrap::BaselineId& b)noexcept{
    return current.game==Game::call_of_pripyat&&bootstrap::campaign_profile(current)&&
        stock_map(campaign_level_id(current.adapter))&&stock_map(b.level)&&target_ok(b);
}
inline bool active(Phase p)noexcept{return p==Phase::voting||p==Phase::unanimous;}
inline bool valid(const State& s){
    if(!s.ticket||!target_ok(s.target)||s.phase<Phase::voting||s.phase>Phase::cancelled||s.local>Choice::no||
       !s.required||s.required>bootstrap::max_managed_guests||s.accepted>s.required)return false;
    if(s.local==Choice::yes&&!s.accepted)return false;
    if(s.phase==Phase::voting)return s.local!=Choice::no; // host summary may have all yes while delivery is still pending
    if(s.phase==Phase::unanimous)return s.accepted==s.required&&s.local==Choice::yes;
    if(s.phase==Phase::declined)return s.accepted<s.required;
    return true;
}
inline bool valid_answer(const State& s){return s.ticket&&target_ok(s.target)&&s.phase==Phase::voting&&
    (s.local==Choice::yes||s.local==Choice::no)&&!s.accepted&&!s.required;}
inline bool follows_ack(const nr::Frame& a,const nr::Frame& b){
    return nr::valid(a)&&nr::valid(b)&&a.op==nr::Op::acknowledge&&b.op==nr::Op::acknowledge&&nr::follows(a.scope,b.scope)&&
        a.solved.role==b.solved.role&&a.solved.step<=b.solved.step&&a.sequence<=b.sequence;
}
// A vote names a saved image, not a particular solver tick. Admit only an
// exact, still-fresh acknowledgement already observed for this same role by
// the host. A later tick cannot invalidate it or extend either freshness clock.
inline bool confirmed_answer(const remote_native_motion::ConfirmedAcks& confirmed,const nr::Frame& answer,
        const nr::Frame& current,Clock::time_point now)noexcept{
    if(!follows_ack(answer,current))return false;
    const auto& row=confirmed[answer.sequence%confirmed.size()];
    return row&&row->ack.op==nr::Op::acknowledge&&row->ack.sequence==answer.sequence&&
        row->ack.solved==answer.solved&&native_guest_motion::exact_scope(row->ack.scope,answer.scope)&&
        remote_native_motion::ack_fresh(now,row->issued,row->received);
}
// Waiting for an already-started unanimous decision is not authority to
// execute it. A brief OR acknowledgement gap may retain only the complete
// exact native/socket/member cohort. An irreversible consumed load or
// executing stock sleep still requires all original owners' fresh proofs.
inline bool cohort_continuity(bool exact,bool all_fresh,bool irreversible)noexcept{
    return exact&&(!irreversible||all_fresh);
}
// Pure bounded decision machine. Transport must independently prove the
// complete distinct live native cohort before every decision/consumption.
// This type has no filesystem or stock load capability.
class Ballot{
    State state_{};Clock::time_point started_{};std::array<Choice,bootstrap::max_managed_guests> choices_{};bool consumed_{};
public:
    bool started()const noexcept{return state_.ticket!=0;}
    std::uint64_t ticket()const noexcept{return state_.ticket;}
    bool blocked()const noexcept{return started()&&active(state_.phase);}
    bool live(Clock::time_point now)const noexcept{return started()&&now>=started_&&now-started_<vote_ttl;}
    bool consumed()const noexcept{return consumed_;}
    const bootstrap::BaselineId& target()const noexcept{return state_.target;}
    std::uint8_t required()const noexcept{return state_.required;}
    State report(std::optional<std::size_t> member={})const noexcept{
        auto out=state_;out.local=member&&*member<state_.required?choices_[*member]:Choice::yes;
        // Host's explicit request is NOT one of the remote yes votes.
        if(!member&&!out.accepted)out.local=Choice::pending;
        return out;
    }
    void expire(Clock::time_point now)noexcept{if(blocked()&&!live(now))state_.phase=Phase::cancelled;}
    bool begin(std::uint64_t ticket,const bootstrap::BaselineId& target,std::size_t count,Clock::time_point now)noexcept{
        expire(now);if(blocked()||!ticket||ticket<=state_.ticket||!target_ok(target)||!count||count>choices_.size())return false;
        state_={ticket,target,Phase::voting,Choice::pending,0,static_cast<std::uint8_t>(count)};choices_.fill(Choice::pending);started_=now;consumed_=false;return true;
    }
    bool answer(std::size_t member,const State& answer,Clock::time_point now)noexcept{
        expire(now);if(state_.phase!=Phase::voting||!valid_answer(answer)||answer.ticket!=state_.ticket||!(answer.target==state_.target)||
           member>=state_.required||choices_[member]!=Choice::pending)return false;
        choices_[member]=answer.local;if(answer.local==Choice::no)state_.phase=Phase::declined;
        else if(++state_.accepted==state_.required)state_.phase=Phase::unanimous;return true;
    }
    bool cancel(std::uint64_t ticket)noexcept{
        if(ticket!=state_.ticket||!blocked())return false;state_.phase=Phase::cancelled;return true;
    }
    bool consume(std::uint64_t ticket,Clock::time_point now)noexcept{
        expire(now);if(ticket!=state_.ticket||state_.phase!=Phase::unanimous||consumed_||state_.accepted!=state_.required)return false;
        consumed_=true;return true;
    }
};
// OU1: only signed host ballot state or one recipient's yes/no. No save
// filename, path, arbitrary level command, stock dispatcher or local load.
enum class Op:std::uint8_t {state=1,answer};
struct Frame{
    Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{};nr::Frame ack;State state;Digest tag{};
};
inline bool valid(const Frame& f){return bootstrap::wire::codec::token_ok(f.checkpoint)&&bootstrap::wire::codec::token_ok(f.native)&&
    !(f.checkpoint==f.native)&&f.request&&f.serial&&nr::valid(f.ack)&&f.ack.op==nr::Op::acknowledge&&f.ack.scope.token==f.native&&
    (f.op==Op::state?valid(f.state):f.op==Op::answer&&valid_answer(f.state));}
struct Prompt{std::uint64_t ticket;nr::Frame ack;};
// The recipient's actual offered target/ticket, still unanswered. The
// independently classified ordered ACK is supplied by the transport;
// this identity test alone cannot establish consent or freshness.
inline bool matches_prompt(const Prompt& prompt,const Frame& answer,const State& offered){
    return valid(answer)&&answer.op==Op::answer&&valid(offered)&&prompt.ticket==offered.ticket&&
        offered.ticket==answer.state.ticket&&offered.target==answer.state.target&&
        offered.local==Choice::pending&&follows_ack(prompt.ack,answer.ack);
}
// An authenticated reply may arrive after another guest refused, the cohort
// changed or the ballot expired. This is a discard receipt only: no old ACK
// can create consent, revive the ballot, or open a stock loader.
inline bool closed_answer(const Prompt& prompt,const Frame& answer,const State& closed,const nr::Frame& current){
    return valid(answer)&&answer.op==Op::answer&&valid(closed)&&(closed.phase==Phase::declined||closed.phase==Phase::cancelled)&&
        prompt.ticket==closed.ticket&&closed.ticket==answer.state.ticket&&closed.target==answer.state.target&&
        closed.local==Choice::pending&&follows_ack(prompt.ack,answer.ack)&&follows_ack(answer.ack,current);
}
inline bool host_to_guest(Op op)noexcept{return op==Op::state;}
inline bool advances(const State& before,const State& after){
    if(!valid(before)||!valid(after)||after.ticket<before.ticket)return false;
    if(after.ticket>before.ticket)return true; // new exact ticket never inherits consent
    if(!(after.target==before.target)||after.required!=before.required||after.accepted<before.accepted||
       (before.local!=Choice::pending&&after.local!=before.local))return false;
    if(before.phase==Phase::voting)return true;
    if(before.phase==Phase::unanimous)return after.phase==Phase::unanimous||after.phase==Phase::cancelled;
    return after.phase==before.phase&&after.local==before.local&&after.accepted==before.accepted;
}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t size=4+32+32+8+8+nr::wire::size+8+8*4+4+4+32;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='U'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','U',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};b.insert(b.end(),ack.begin(),ack.end());
    const auto& s=f.state;c::put(b,s.ticket,8);c::put(b,s.target.epoch,8);c::put(b,s.target.level,8);c::put(b,s.target.receipt,8);
    c::put(b,s.target.byte_count,8);c::put(b,s.target.generation,4);b.push_back(std::uint8_t(s.phase));b.push_back(std::uint8_t(s.local));b.push_back(s.accepted);b.push_back(s.required);return b;
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||b.size()+32!=size||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};const auto checkpoint=r.token(),native=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};r.d+=nr::wire::size;r.n-=nr::wire::size;
    State s;s.ticket=r.get(8);s.target={r.get(8),r.get(8),r.get(8),r.get(8),std::uint32_t(r.get(4))};
    s.phase=Phase(r.get(1));s.local=Choice(r.get(1));s.accepted=std::uint8_t(r.get(1));s.required=std::uint8_t(r.get(1));
    Frame f{Op(d[3]),checkpoint,native,request,serial,*ack,s};std::copy(r.d,r.d+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};const auto canonical=payload(f);
    if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};return f;
}
}
}

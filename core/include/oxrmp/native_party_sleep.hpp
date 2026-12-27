#pragma once
#include "oxrmp/native_player_names.hpp"
#include <array>
#include <vector>

namespace oxrmp::native_party_sleep {
// OV16: a vote on the host's actual stock UI intention, not a time command.
// No guest can propose, start, change hours, or commit a sleep.
using Clock=std::chrono::steady_clock;
namespace nr=native_guest_role;
constexpr auto vote_ttl=std::chrono::seconds(30);
enum class Vote:std::uint8_t {idle=0,pending=1,consented=2,declined=3,cancelled=4,executing=5,committed=6};
enum class Op:std::uint8_t {subscribe=1,snapshot=2,answer=3};
struct State{
    std::uint64_t ticket{};std::uint8_t hours{};Vote vote{Vote::idle};
    bool operator==(const State& b)const{return ticket==b.ticket&&hours==b.hours&&vote==b.vote;}
};
inline bool active(Vote v){return v==Vote::pending||v==Vote::consented||v==Vote::executing;}
inline bool terminal(Vote v){return v==Vote::declined||v==Vote::cancelled||v==Vote::committed;}
inline bool valid_hours(std::uint8_t hours){return hours>=1&&hours<=24;}
inline bool advances(Vote older,Vote newer){
    switch(older){
        case Vote::pending:return newer==Vote::pending||newer==Vote::consented||newer==Vote::declined||newer==Vote::cancelled||newer==Vote::executing||newer==Vote::committed;
        case Vote::consented:return newer==Vote::consented||newer==Vote::executing||newer==Vote::cancelled||newer==Vote::committed;
        case Vote::executing:return newer==Vote::executing||newer==Vote::cancelled||newer==Vote::committed;
        default:return false;
    }
}
inline bool valid(const State& s){
    if(s.vote==Vote::idle)return !s.ticket&&!s.hours;
    return s.ticket&&valid_hours(s.hours)&&(active(s.vote)||terminal(s.vote));
}
struct Frame{nr::Frame ack;Op op{};std::uint32_t sequence{};State state;};
inline bool valid(const Frame& f){
    if(!nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge||!valid(f.state))return false;
    switch(f.op){
        case Op::subscribe:return !f.sequence&&f.state.vote==Vote::idle;
        case Op::snapshot:return f.sequence!=0;
        case Op::answer:return !f.sequence&&(f.state.vote==Vote::consented||f.state.vote==Vote::declined);
    }
    return false;
}
inline bool follows(const nr::Frame& older,const nr::Frame& newer){return native_player_names::follows(older,newer);}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t size=4+nr::wire::size+4+8+1+1;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==16;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};
    Bytes b{'O','V',16,std::uint8_t(f.op)};b.insert(b.end(),ack.begin(),ack.end());
    c::put(b,f.sequence,4);c::put(b,f.state.ticket,8);c::put(b,f.state.hours,1);c::put(b,std::uint8_t(f.state.vote),1);return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size)return {};
    const auto ack=nr::wire::decode(d+4,nr::wire::size);if(!ack)return {};
    c::Reader r{d+4+nr::wire::size,n-4-nr::wire::size};
    Frame f{*ack,Op(d[3]),std::uint32_t(r.get(4)),{r.get(8),std::uint8_t(r.get(1)),Vote(r.get(1))}};
    return !r.n&&valid(f)?std::optional<Frame>(f):std::nullopt;
}
}
// Pure exact ticket machine. Monotone IDs are minted by host only, and the
// native owner consumes consent *before* entering its real stock callback.
// A timeout never finishes or silently releases an executing stock sleep.
class Ballot {
    State state_{};Clock::time_point started_{};
    std::optional<Frame> pending_answer_;
    bool matches_answer(const State& vote)const noexcept{
        return state_.vote==Vote::pending&&vote.ticket==state_.ticket&&vote.hours==state_.hours&&
            (vote.vote==Vote::consented||vote.vote==Vote::declined);
    }
public:
    const State& state()const noexcept{return state_;}
    bool blocked()const noexcept{return active(state_.vote);}
    Vote current(Clock::time_point now)const noexcept{
        return (state_.vote==Vote::pending||state_.vote==Vote::consented)&&
            (now<started_||now-started_>=vote_ttl)?Vote::cancelled:state_.vote;
    }
    void expire(Clock::time_point now,bool same_party){
        if(state_.vote==Vote::pending||state_.vote==Vote::consented)
            if(!same_party||current(now)==Vote::cancelled){state_.vote=Vote::cancelled;pending_answer_.reset();}
    }
    bool request(std::uint64_t ticket,std::uint8_t hours,Clock::time_point now){
        expire(now,true);
        if(blocked()||!ticket||ticket<=state_.ticket||!valid_hours(hours))return false;
        pending_answer_.reset();state_={ticket,hours,Vote::pending};started_=now;return true;
    }
    bool answer(const State& vote,Clock::time_point now){
        expire(now,true);
        if(pending_answer_||!matches_answer(vote))return false;
        state_.vote=vote.vote;return true;
    }
    // The host transport already checked the exact original recipient socket and
    // found a real issued grant copy. Retain the answer without admitting a
    // vote or advancing its original host deadline. Only a fresh actual ACK
    // covering that grant may settle it; a different decision never replaces it.
    bool retain_answer(const Frame& f,const nr::Frame& issued,Clock::time_point now){
        expire(now,true);
        if(pending_answer_||!valid(f)||f.op!=Op::answer||!matches_answer(f.state)||
           !nr::valid(issued)||issued.op!=nr::Op::grant||!follows(f.ack,issued)||!follows(issued,f.ack))return false;
        pending_answer_=f;return true;
    }
    bool confirm_answer(const nr::Frame& current_ack,Clock::time_point now){
        expire(now,true);
        if(!pending_answer_||!nr::valid(current_ack)||current_ack.op!=nr::Op::acknowledge||
           !follows(pending_answer_->ack,current_ack))return false;
        const auto vote=pending_answer_->state;pending_answer_.reset();return answer(vote,now);
    }
    bool begin(std::uint64_t ticket,Clock::time_point now){
        expire(now,true);
        if(ticket!=state_.ticket||state_.vote!=Vote::consented)return false;
        state_.vote=Vote::executing;return true;
    }
    bool finish(std::uint64_t ticket,bool committed){
        if(ticket!=state_.ticket||!active(state_.vote)||(committed&&state_.vote!=Vote::executing))return false;
        pending_answer_.reset();state_.vote=committed?Vote::committed:Vote::cancelled;return true;
    }
};
// A single host ticket, independently owned ballot per recipient. Stage
// copies before changing any live ballot: a refusal or a missing consent
// cannot start a subset of the party. No allocations or callbacks after
// successful staging. The endpoint separately proves the exact roster.
template<class Transition>bool transition_party(const std::vector<Ballot*>& owners,Transition&& transition){
    if(owners.empty()||owners.size()>bootstrap::max_managed_guests)return false;
    std::array<Ballot,bootstrap::max_managed_guests> staged{};
    for(std::size_t n=0;n<owners.size();++n){
        if(!owners[n])return false;
        for(std::size_t j=0;j<n;++j)if(owners[n]==owners[j])return false;
        staged[n]=*owners[n];if(!transition(staged[n]))return false;
    }
    for(std::size_t n=0;n<owners.size();++n)*owners[n]=staged[n];
    return true;
}
class Mirror{
    std::optional<Frame> frame_;bool answered_{};
public:
    bool confirmed()const noexcept{return bool(frame_);}
    bool blocked()const noexcept{return frame_&&active(frame_->state.vote);}
    bool answered()const noexcept{return answered_;}
    bool apply(const nr::Frame& requested,const nr::Frame& retained,const Frame& f){
        if(!valid(f)||f.op!=Op::snapshot||!follows(requested,f.ack)||!follows(f.ack,retained))return false;
        if(frame_){
            const auto& old=frame_->state;
            if(f.sequence<=frame_->sequence||!follows(frame_->ack,f.ack)||f.state.ticket<old.ticket||
                (f.state.ticket==old.ticket&&(f.state.hours!=old.hours||!advances(old.vote,f.state.vote))))return false;
            if(f.state.ticket!=old.ticket)answered_=false;
        }
        frame_=f;return true;
    }
    std::optional<State> view(const nr::Frame& current)const{
        return frame_&&nr::valid(current)&&current.op==nr::Op::acknowledge&&follows(frame_->ack,current)?std::optional<State>(frame_->state):std::nullopt;
    }
    bool mark_answer(std::uint64_t ticket){
        if(!frame_||answered_||frame_->state.ticket!=ticket||frame_->state.vote!=Vote::pending)return false;
        answered_=true;return true;
    }
};
}

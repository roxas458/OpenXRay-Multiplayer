#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_party_sleep.hpp"
#include "oxrmp/remote_native_load_vote.hpp"

namespace oxrmp::remote_native_sleep {
namespace nr=native_guest_role;namespace ns=native_party_sleep;
using Clock=ns::Clock;using Digest=checkpoint_transfer::Digest;using State=ns::State;using Vote=ns::Vote;
constexpr auto pulse_period=std::chrono::milliseconds(500);
enum class Op:std::uint8_t {state=1,answer};
struct Frame {Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{};nr::Frame ack;State state;Digest tag{};};
inline bool valid(const Frame& f){
    return bootstrap::wire::codec::token_ok(f.checkpoint)&&bootstrap::wire::codec::token_ok(f.native)&&!(f.checkpoint==f.native)&&
        f.request&&f.serial&&nr::valid(f.ack)&&f.ack.op==nr::Op::acknowledge&&f.ack.scope.token==f.native&&
        ns::valid(f.state)&&f.state.vote!=Vote::idle&&(f.op==Op::state||
        (f.op==Op::answer&&(f.state.vote==Vote::consented||f.state.vote==Vote::declined)));
}
inline bool advances(const State& old,const State& next){
    return ns::valid(old)&&ns::valid(next)&&next.ticket>=old.ticket&&
        (next.ticket>old.ticket?(next.vote==Vote::pending||next.vote==Vote::cancelled):
        next.hours==old.hours&&(next.vote==old.vote||ns::advances(old.vote,next.vote)));
}
inline bool follows_ack(const nr::Frame& a,const nr::Frame& b){return remote_native_load_vote::follows_ack(a,b);}
// Negative terminal receipt only. This deliberately does not grant consent.
struct Prompt {std::uint64_t ticket;nr::Frame ack;};
inline bool matches_prompt(const Prompt& prompt,const Frame& answer,const State& offered){
    return valid(answer)&&answer.op==Op::answer&&ns::valid(offered)&&
        (offered.vote==Vote::pending||offered.vote==Vote::cancelled)&&
        offered.ticket==answer.state.ticket&&offered.hours==answer.state.hours&&prompt.ticket==offered.ticket&&
        follows_ack(prompt.ack,answer.ack);
}
inline bool cancelled_reply(const Prompt& prompt,const Frame& answer,const State& closed,const nr::Frame& current){
    return valid(answer)&&answer.op==Op::answer&&closed.vote==Vote::cancelled&&
        closed.ticket==answer.state.ticket&&closed.hours==answer.state.hours&&prompt.ticket==closed.ticket&&
        follows_ack(prompt.ack,answer.ack)&&follows_ack(answer.ack,current);
}
// OS1 is only one authenticated guest's explicit decision or actual host
// ballot state. There is no clock/time command, sleep pose or save payload.
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t size=4+32+32+8+8+nr::wire::size+8+1+1+32;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='S'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','S',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);
    c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};b.insert(b.end(),ack.begin(),ack.end());
    c::put(b,f.state.ticket,8);b.push_back(f.state.hours);b.push_back(std::uint8_t(f.state.vote));return b;
}
inline Bytes encode(const Frame& f){
    auto b=payload(f);if(b.empty()||b.size()+32!=size||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};const auto checkpoint=r.token(),native=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};r.d+=nr::wire::size;r.n-=nr::wire::size;
    State state{r.get(8),std::uint8_t(r.get(1)),Vote(r.get(1))};Frame f{Op(d[3]),checkpoint,native,request,serial,*ack,state};
    std::copy(r.d,r.d+32,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);return canonical.size()==n-32&&std::equal(canonical.begin(),canonical.end(),d)?std::optional<Frame>(f):std::nullopt;
}
}
}

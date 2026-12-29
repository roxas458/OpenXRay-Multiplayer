#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_guest_dialogue.hpp"
#include "oxrmp/remote_member_auth.hpp"

namespace oxrmp::remote_native_dialogue {
namespace nd=native_guest_dialogue;
using Digest=checkpoint_transfer::Digest;
// OL1 is a closed authenticated dialogue vocabulary, not arbitrary OV/OX
// tunnelling: only the already bounded native Request, Reply, speech Event.
enum class Op:std::uint8_t {intent=1,receipt,event};
constexpr auto provider_ttl=std::chrono::milliseconds(750);
constexpr auto request_ttl=std::chrono::milliseconds(1800);
constexpr auto deferred_owner_ttl=std::chrono::seconds(12); // action ceiling; actual original stock custody deadline may be shorter
constexpr auto offer_ttl=std::chrono::seconds(20);
constexpr auto event_ttl=std::chrono::seconds(10);
constexpr std::size_t max_events=8;
// A retained accepted utterance has one immutable creation stamp and
// global event identity. The caller supplies the actual fresh destination
// ACK. This projection can replace only the exact same live role's proof;
// it cannot synthesize an utterance, refresh age or change visit/speaker.
inline std::optional<nd::Event> rebase_speech(const nd::Event& retained,const native_guest_role::Frame& current,
        std::chrono::steady_clock::time_point created,std::chrono::steady_clock::time_point now){
    if(now<created||now-created>=event_ttl||!nd::valid(retained)||
       !nd::receipt_ack_follows(retained.ack,current))return {};
    auto projected=retained;projected.ack=current;return projected;
}
struct Frame{
    Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{},basis{};
    std::optional<nd::Request> intent;std::optional<nd::Reply> receipt;std::optional<nd::Event> event;Digest tag{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||
       f.checkpoint==f.native||!f.request||!f.serial)return false;
    switch(f.op){
    case Op::intent:return f.intent&&nd::valid(*f.intent)&&f.intent->ack.scope.token==f.native&&!f.receipt&&!f.event&&
        f.intent->verb!=nd::Verb::subscribe_host_speech&&((f.intent->verb==nd::Verb::subscribe)==!f.basis);
    case Op::receipt:return !f.intent&&f.receipt&&nd::valid(*f.receipt)&&f.receipt->ack.scope.token==f.native&&f.basis&&!f.event;
    case Op::event:return !f.intent&&!f.receipt&&f.event&&nd::valid(*f.event)&&f.event->ack.scope.token==f.native&&!f.basis;
    }return false;
}
inline bool host_to_guest(Op op)noexcept{return op!=Op::intent;}
inline bool follows(const nd::Request& request,const nd::Outcome& before,const nd::Reply& reply){
    if(!nd::valid(request)||!nd::valid(before)||!nd::valid(reply)||!nd::receipt_ack_follows(request.ack,reply.ack)||request.ordinal!=reply.request)return false;
    return request.verb==nd::Verb::subscribe?reply.value.status==nd::Status::idle:nd::follows_request(request,before,reply.value);
}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+32+8+8+8,ordinary_limit=header+nd::wire::ordinary_limit+32,limit=header+nd::wire::limit+32;
static_assert(limit<=checkpoint_transfer::packet_limit&&limit<=remote_member_auth::authenticated_body_limit,
    "Authenticated full opening must fit actual checkpoint ENet and application authentication caps");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='L'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','L',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.basis,8);
    const auto body=f.intent?nd::wire::encode(*f.intent):f.receipt?nd::wire::encode(*f.receipt):nd::wire::encode(*f.event);
    if(body.empty()||b.size()+body.size()+32>limit)return {};
    b.insert(b.end(),body.begin(),body.end());return b;
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<=header+32||n>limit||d[3]<1||d[3]>3)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.token(),r.get(8),r.get(8),r.get(8)};
    const auto body=r.n-32;
    if(f.op==Op::intent)f.intent=nd::wire::request(r.d,body);
    else if(f.op==Op::receipt)f.receipt=nd::wire::reply(r.d,body);
    else f.event=nd::wire::event(r.d,body);
    std::copy(r.d+body,r.d+body+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
}

#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/native_solved_body.hpp"
#include <array>

namespace oxrmp::remote_native_motion {
namespace nr=native_guest_role;namespace ns=native_solved_body;namespace nm=native_guest_motion;
using Digest=checkpoint_transfer::Digest;
using Clock=std::chrono::steady_clock;
constexpr auto source_ttl=std::chrono::milliseconds(750);
constexpr auto feedback_period=std::chrono::milliseconds(250); // pending/setup OT publication unchanged
constexpr std::size_t pending_context_receipts=16;
// Before the one-shot role intent arrives, actual descriptors are emitted
// at feedback_period. Retain every still-eligible actual issued intent
// identity, including an old request held behind ENet retransmission.
static_assert((pending_context_receipts-1)*feedback_period.count()>=checkpoint_transfer::proof_ms,
    "pending context ring must cover the existing signed-link proof age");
// The stationary receipt of a waiting guest authorizes no input or movement:
// it only shows that the guest saw this exact spot and pose. Loading frames on
// either side easily exceed source_ttl, so it keeps the signed-link proof age.
constexpr auto pending_ack_ttl=std::chrono::milliseconds(checkpoint_transfer::proof_ms);
// Only a pending native role INTEREST can echo this older genuine issued
// context. It has no solved role or gameplay permission. The host must
// independently possess a fresh actual current descriptor of the SAME
// pending body, and the original issued token/scope must still exist in its
// per-peer ring. Subsequent role grants, solved ACKs, movement, inventory,
// scene and sleep all continue to require source_ttl (750 ms).
inline bool pending_role_interest(const nr::Frame& interest,const nr::Scope& issued,Clock::time_point issued_at,
        const nr::Scope& current,Clock::time_point current_at,Clock::time_point now)noexcept{
    const auto grace=std::chrono::milliseconds(checkpoint_transfer::proof_ms);
    return nr::valid(interest)&&interest.op==nr::Op::request&&nr::valid(issued)&&nr::valid(current)&&
        nm::exact_scope(interest.scope,issued)&&nr::follows(interest.scope,current)&&
        issued_at!=Clock::time_point{}&&current_at>=issued_at&&now>=current_at&&
        now-issued_at<grace&&now-current_at<source_ttl;
}
// The already admitted real native OR lane is independent of the slower
// setup/role-grant stream. At 100 ms an actual solved sample is available
// twice as often as 200 ms RTT, without increasing the authority lifetime.
constexpr auto active_feedback_period=std::chrono::milliseconds(100);
constexpr std::size_t active_feedback_receipts=10;
// Even the oldest still-fresh ACK remains in its exact per-role ring when
// a later packet is issued at the new cadence. No freshness budget added.
static_assert((active_feedback_receipts-1)*active_feedback_period.count()>=source_ttl.count(),"active OR receipt ring must cover all fresh issued samples");
// The live actor/Game descriptor still gets re-read each actual owner frame.
// Once the native OR role has been installed/ACKed, its wire cadence only
// needs to match the actual 10Hz solved feedback instead of duplicating 20Hz.
constexpr auto descriptor_period(bool active_ack,bool requested)noexcept{
    return active_ack?active_feedback_period:(requested?std::chrono::milliseconds(50):feedback_period);
}
inline bool ack_fresh(Clock::time_point now,Clock::time_point issued,Clock::time_point arrived)noexcept{
    return now>=issued&&now>=arrived&&now-issued<source_ttl&&now-arrived<source_ttl;
}
// Exact previously CONFIRMED body-grant receipts, not merely issued
// samples. Reliable ACK and disposable wishes have independent arrival
// order. A newer ACK of this same role cannot retroactively invalidate a
// still-fresh old exact wish, or turn an issued-only ordinal into proof.
struct ConfirmedAck{nr::Frame ack;Clock::time_point issued,received;};
// Host transport lifetime only, after the generic checkpoint reader
// deadline. A previously confirmed exact OR receipt may survive a bounded
// asymmetric retransmission gap while the actual local owner/body and
// signed native heartbeat stay current. Original issue/receipt clocks are
// immutable; no old sample regains the shorter gameplay authority TTL.
inline bool retain_confirmed_transport(const ConfirmedAck& receipt,const nr::Frame& issued,
        Clock::time_point issued_at,Clock::time_point arrived_at,Clock::time_point now)noexcept{
    const auto grace=std::chrono::milliseconds(checkpoint_transfer::proof_ms);
    return nr::valid(issued)&&issued.op==nr::Op::grant&&nr::valid(receipt.ack)&&receipt.ack.op==nr::Op::acknowledge&&
        receipt.ack.sequence==issued.sequence&&receipt.ack.solved==issued.solved&&nm::exact_scope(receipt.ack.scope,issued.scope)&&
        receipt.issued==issued_at&&receipt.received==arrived_at&&ack_fresh(arrived_at,issued_at,arrived_at)&&
        now>=issued_at&&now>=arrived_at&&now-issued_at<grace&&now-arrived_at<grace;
}
using ConfirmedAcks=std::array<std::optional<ConfirmedAck>,active_feedback_receipts>;
inline bool confirmed_wish(const ConfirmedAcks& confirmed,const nm::Frame& wish,Clock::time_point now)noexcept{
    const auto& receipt=confirmed[wish.ack_sequence%confirmed.size()];
    return receipt&&receipt->ack.op==nr::Op::acknowledge&&nm::exact_ack(wish,receipt->ack)&&
        ack_fresh(now,receipt->issued,receipt->received);
}
enum class AckDisposition{invalid,stale,fresh};
struct AckDecision{AckDisposition kind=AckDisposition::invalid;std::size_t slot{};};
// Ordered signed control ACKs may have been held behind a retransmission.
// A stale genuine same-role ordinal may consume its transport serial, but
// only an EXACT still-fresh previously issued sample can authorize input.
// Never let an expired/overwritten/repeated sample renew either timestamp.
template<class Ring>AckDecision classify_ack(const nr::Frame& ack,const nr::Scope& latest,const nr::Solved& actual,
        std::uint32_t first,std::uint32_t last,std::uint32_t confirmed,const Ring& issued,Clock::time_point now){
    if(!first||last<first||ack.sequence<first||ack.sequence>last||ack.op!=nr::Op::acknowledge||!nr::valid(ack)||
       !nr::follows(ack.scope,latest)||ack.solved.role!=actual.role||ack.solved.step>actual.step)return {};
    std::uint32_t floor=UINT32_MAX;
    for(std::size_t i=0;i<issued.size();++i)if(issued[i]){
        const auto& original=*issued[i];floor=(std::min)(floor,original.frame.sequence);
        if(original.frame.sequence!=ack.sequence)continue;
        if(now<original.at||original.frame.op!=nr::Op::grant||!nr::valid(original.frame)||
           !(ack.solved==original.frame.solved)||!nm::exact_scope(ack.scope,original.frame.scope))return {};
        return {ack.sequence<=confirmed||now-original.at>=source_ttl?AckDisposition::stale:AckDisposition::fresh,i};
    }
    // The ring is sized to retain every still-fresh issue. An authenticated
    // older same-owner ordinal below its actual retained floor is harmless
    // to discard, never evidence of a role install or input permission.
    return floor!=UINT32_MAX&&ack.sequence<floor?AckDecision{AckDisposition::stale,0}:AckDecision{};
}
// Signed ordered application traffic can follow an ACK that the motion
// handler legitimately discarded after expiry. Retain the application's
// serial and settle it without native mutation; never promote an issued-
// only ACK to current or renew an existing controller proof here.
template<class Ring>AckDisposition ordered_ack(const nr::Frame& wanted,const std::optional<nr::Frame>& current,
        const nr::Scope& latest,const nr::Solved& actual,std::uint32_t first,std::uint32_t last,
        std::uint32_t confirmed,const Ring& issued,Clock::time_point now){
    const auto classified=classify_ack(wanted,latest,actual,first,last,confirmed,issued,now);
    if(classified.kind==AckDisposition::invalid)return AckDisposition::invalid;
    if(current&&nr::valid(*current)&&current->op==nr::Op::acknowledge&&wanted.sequence==confirmed&&
       wanted.sequence==current->sequence&&wanted.solved==current->solved&&nm::exact_scope(wanted.scope,current->scope)){
        const auto& witness=issued[classified.slot];
        if(witness&&witness->frame.sequence==wanted.sequence&&now>=witness->at&&now-witness->at<source_ttl)
            return AckDisposition::fresh; // caller also checks actual receipt arrival freshness
    }
    return classified.kind==AckDisposition::stale?AckDisposition::stale:AckDisposition::invalid;
}
constexpr auto wish_period=std::chrono::milliseconds(50);
constexpr auto subscribe_timeout=std::chrono::seconds(5);
// Closed typed movement protocol. No arbitrary inner packet, stock packet,
// world/inventory action, role creation or Ready. The two tokens are separate:
// an authenticated immutable checkpoint and an independently admitted live role.
enum class Op:std::uint8_t {subscribe=1,feedback,ack,wish};
struct Feedback{nr::Frame grant;ns::Frame body;};
inline bool valid(const Feedback& f){
    return nr::valid(f.grant)&&f.grant.op==nr::Op::grant&&ns::valid(f.body)&&f.body.op==ns::Op::snapshot&&
        nm::exact_scope(f.grant.scope,f.body.scope)&&f.grant.solved==f.body.solved; // pre-role solved and grant streams have independent ordinals
}
inline bool same(const Feedback& a,const Feedback& b){
    return valid(a)&&valid(b)&&nm::exact_scope(a.grant.scope,b.grant.scope)&&a.grant.sequence==b.grant.sequence&&
        a.grant.solved==b.grant.solved&&a.body.sequence==b.body.sequence&&
        a.body.psyche_protocol==b.body.psyche_protocol&&a.body.sample==b.body.sample;
}
// Admission OT and established OR describe the same actual native owner,
// but are independent sequence streams. Once the first newer OR body was
// actually installed and acknowledged, its own fresh source is the live
// witness; an expired, redundant OT setup observation must not kill it.
// The caller still proves exact physical/local ownership and actor+Game.
inline bool installed_role_fresh(const Feedback& setup,const Feedback& acknowledged,const Feedback& live,
        Clock::time_point now,Clock::time_point installed_at,Clock::time_point received_at)noexcept{
    return ack_fresh(now,installed_at,received_at)&&valid(setup)&&valid(acknowledged)&&valid(live)&&
        nr::follows(setup.grant.scope,acknowledged.grant.scope)&&nr::follows(acknowledged.grant.scope,live.grant.scope)&&
        acknowledged.grant.solved.role==setup.grant.solved.role&&live.grant.solved.role==setup.grant.solved.role&&
        acknowledged.grant.sequence>setup.grant.sequence&&acknowledged.body.sequence>setup.body.sequence&&
        acknowledged.grant.sequence==acknowledged.body.sequence&&live.grant.sequence==live.body.sequence&&
        acknowledged.grant.scope.actor_sequence>setup.grant.scope.actor_sequence&&
        acknowledged.grant.scope.game_sequence>setup.grant.scope.game_sequence&&
        acknowledged.grant.solved.step>setup.grant.solved.step&&
        live.grant.sequence>=acknowledged.grant.sequence&&live.grant.solved.step>=acknowledged.grant.solved.step&&
        (live.grant.sequence==acknowledged.grant.sequence?same(acknowledged,live):
         live.grant.solved.step>acknowledged.grant.solved.step);
}
inline bool matched_offer(const bootstrap::Offer& selected,const bootstrap::Offer& admitted){
    return checkpoint_transfer::offer_ok(selected)&&bootstrap::wire::codec::offer_ok(admitted)&&
        admitted.basis==bootstrap::Basis::live_after_save&&!(selected.token==admitted.token)&&selected.base==admitted.base&&
        selected.campaign==admitted.campaign&&selected.target.game==admitted.target.game&&selected.target.protocol==admitted.target.protocol&&
        selected.target.adapter==admitted.target.adapter&&selected.target.manifest==admitted.target.manifest;
}
struct Frame{
    Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{};
    std::optional<Feedback> feedback;std::optional<nr::Frame> ack;std::optional<nm::Frame> wish;Digest tag{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||
       f.checkpoint==f.native||!f.request||!f.serial)return false;
    switch(f.op){
    case Op::subscribe:return !f.feedback&&!f.ack&&!f.wish;
    case Op::feedback:return f.feedback&&valid(*f.feedback)&&f.feedback->grant.sequence==f.feedback->body.sequence&&
        f.feedback->grant.scope.token==f.native&&!f.ack&&!f.wish;
    case Op::ack:return !f.feedback&&f.ack&&nr::valid(*f.ack)&&f.ack->op==nr::Op::acknowledge&&f.ack->scope.token==f.native&&!f.wish;
    case Op::wish:return !f.feedback&&!f.ack&&f.wish&&nm::valid(*f.wish)&&f.wish->scope.token==f.native;
    }
    return false;
}
inline bool host_to_guest(Op op)noexcept{return op==Op::feedback;}
inline constexpr unsigned channel(Op op)noexcept{return op==Op::wish?checkpoint_transfer::party_channel:checkpoint_transfer::control_channel;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+32+8+8,limit=512;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='R'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','R',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);
    auto append=[&](const Bytes& part){if(part.empty())return false;b.insert(b.end(),part.begin(),part.end());return true;};
    if(f.feedback&&(!append(nr::wire::encode(f.feedback->grant))||!append(ns::wire::encode(f.feedback->body))))return {};
    if(f.ack&&!append(nr::wire::encode(*f.ack)))return {};
    if(f.wish&&!append(nm::wire::encode(*f.wish)))return {};
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>4)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.token(),r.get(8),r.get(8)};
    const auto body=r.n-32;
    if(f.op==Op::feedback){
        if(body<=nr::wire::size)return {};
        const auto grant=nr::wire::decode(r.d,nr::wire::size);
        const auto solved=ns::wire::decode(r.d+nr::wire::size,body-nr::wire::size);
        if(!grant||!solved)return {};f.feedback=Feedback{*grant,*solved};
    }else if(f.op==Op::ack)f.ack=nr::wire::decode(r.d,body);
    else if(f.op==Op::wish)f.wish=nm::wire::decode(r.d,body);
    else if(body)return {};
    std::copy(r.d+body,r.d+body+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);
    if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
}

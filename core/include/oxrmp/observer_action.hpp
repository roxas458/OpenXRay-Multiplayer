#pragma once
#include "oxrmp/observer_control.hpp"
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::observer_action {
// Explicit additional local pairing/action capability. Not Internet auth,
// Ready, a gameplay player ID or an authorization to dispatch stock packets.
constexpr std::uint32_t capability=0x4e505339;
enum class Kind:std::uint8_t { use_nearby=1,inspect,drop_medkit,pickup_medkit };
enum class Result:std::uint8_t { denied=1,no_target,inspected,talk_requested,dropped,picked_up,host_too_far,busy };
struct Outcome {
    Result result=Result::denied;std::uint8_t medkits{};bool inventory_known{};
    constexpr Outcome(Result r=Result::denied,std::uint8_t n=0,bool known=false):result(r),medkits(n),inventory_known(known){}
};
struct Receipt {std::uint32_t sequence{};Kind kind{};Result result=Result::denied;std::uint8_t medkits{};bool inventory_known{};};
inline bool valid(Kind k){return k>=Kind::use_nearby&&k<=Kind::pickup_medkit;}
inline bool valid(Kind k,Outcome o){
    if(!valid(k)||o.result<Result::denied||o.result>Result::busy||(!o.inventory_known&&o.medkits))return false;
    // The existing one-byte receipt can now report the real managed bag's
    // bounded medkit stack on a successful read-only inspection. No legacy
    // drop/pick operation or failure receives extended mutation authority.
    if(o.medkits>1&&!(k==Kind::inspect&&o.result==Result::inspected&&o.inventory_known&&o.medkits<=personal::capacity))return false;
    if(k==Kind::use_nearby)return !o.inventory_known&&(o.result==Result::denied||o.result==Result::no_target||
        o.result==Result::inspected||o.result==Result::talk_requested||o.result==Result::host_too_far||o.result==Result::busy);
    if(o.result==Result::denied||o.result==Result::no_target||o.result==Result::busy)return true;
    if(k==Kind::inspect)return o.result==Result::inspected&&o.inventory_known;
    if(k==Kind::drop_medkit)return o.result==Result::dropped&&o.inventory_known&&!o.medkits;
    return k==Kind::pickup_medkit&&o.result==Result::picked_up&&o.inventory_known&&o.medkits==1;
}
inline bool same(const personal::Binding& a,const personal::Binding& b){
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
inline bool matches(const personal::Binding& b,const bootstrap::Offer& o){
    return bootstrap::wire::codec::offer_ok(o)&&o.basis==bootstrap::Basis::live_after_save&&
        b.manifest()==o.target.manifest&&b.campaign()==o.campaign&&b.player()!=b.campaign();
}
// No target, world position, object ID, section, dialogue choice, quantity or
// script command can follow a guest verb. Results contain a closed local HUD
// status and at most 64 known private medkits on inspection, never host inventory.
enum class Op:std::uint8_t { claim=1,pair_result,request,receipt,unpair };
struct Frame {
    bootstrap::Token token;
    companion_input::Permit permit;
    Op op;
    personal::Guid member{};
    bool paired{};
    Receipt receipt{};
};
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t common=60,max_frame=76;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=2&&d[0]=='O'&&d[1]=='A';}
inline Bytes encode(const Frame& f){
    if(!c::token_ok(f.token)||!companion_input::valid(f.permit.key)||f.permit.key.session!=f.token.session||
       !f.permit.window||f.op<Op::claim||f.op>Op::unpair)return {};
    Bytes b{'O','A',1,static_cast<std::uint8_t>(f.op)};c::put_token(b,f.token);
    c::put(b,f.permit.key.session,8);c::put(b,f.permit.key.serial,8);c::put(b,f.permit.key.epoch,4);c::put(b,f.permit.window,4);
    if(f.op==Op::claim){
        if(f.member==personal::Guid{})return {};
        for(auto g:f.member)c::put(b,g,8);
    }else if(f.op==Op::pair_result)b.push_back(f.paired?1:0);
    else if(f.op==Op::request||f.op==Op::receipt){
        const auto& r=f.receipt;if(!r.sequence||!valid(r.kind))return {};
        c::put(b,r.sequence,4);b.push_back(static_cast<std::uint8_t>(r.kind));
        if(f.op==Op::receipt){
            if(!valid(r.kind,{r.result,r.medkits,r.inventory_known}))return {};
            b.push_back(static_cast<std::uint8_t>(r.result));b.push_back(r.medkits);b.push_back(r.inventory_known?1:0);
        }
    }
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<common||n>max_frame||d[2]!=1)return {};
    const auto op=static_cast<Op>(d[3]);if(op<Op::claim||op>Op::unpair)return {};
    const auto size=op==Op::claim?16u:op==Op::pair_result?1u:op==Op::request?5u:op==Op::receipt?8u:0u;
    if(n!=common+size)return {};
    c::Reader r{d+4,n-4};const auto token=r.token();
    companion_input::Permit p{{r.get(8),r.get(8),static_cast<std::uint32_t>(r.get(4))},static_cast<std::uint32_t>(r.get(4))};
    if(!c::token_ok(token)||!companion_input::valid(p.key)||p.key.session!=token.session||!p.window)return {};
    Frame f{token,p,op};
    if(op==Op::claim){for(auto& g:f.member)g=r.get(8);if(f.member==personal::Guid{})return {};}
    else if(op==Op::pair_result){const auto v=r.get(1);if(v>1)return {};f.paired=v!=0;}
    else if(op==Op::request||op==Op::receipt){
        f.receipt.sequence=static_cast<std::uint32_t>(r.get(4));f.receipt.kind=static_cast<Kind>(r.get(1));
        if(!f.receipt.sequence||!valid(f.receipt.kind))return {};
        if(op==Op::receipt){
            f.receipt.result=static_cast<Result>(r.get(1));f.receipt.medkits=static_cast<std::uint8_t>(r.get(1));
            const auto v=r.get(1);if(v>1)return {};f.receipt.inventory_known=v!=0;
            if(!valid(f.receipt.kind,{f.receipt.result,f.receipt.medkits,f.receipt.inventory_known}))return {};
        }
    }
    return f;
}
}
}

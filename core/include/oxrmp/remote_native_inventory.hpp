#pragma once
#include "oxrmp/remote_native_motion.hpp"
#include "oxrmp/native_guest_action.hpp"

namespace oxrmp::remote_native_inventory {
namespace na=native_guest_action;namespace nr=native_guest_role;namespace rm=remote_native_motion;
using Digest=checkpoint_transfer::Digest;
using Clock=std::chrono::steady_clock;
constexpr auto provider_ttl=std::chrono::milliseconds(250);
constexpr auto subscription_period=std::chrono::milliseconds(750);
constexpr na::Caps supported_caps=na::refresh_weapon_cap|na::pickup_medkit_cap|na::drop_medkit_cap|na::drop_bandage_cap|na::pickup_bandage_cap|na::drop_extended_cap|na::pickup_extended_cap|na::use_medkit_cap|na::use_bandage_cap|na::take_box_medkit_cap|na::take_box_bandage_cap|na::equip_pm_cap|na::holster_pm_cap|na::reload_pm_cap|na::flight_pm_cap;
constexpr bool drop_supply(na::Verb op)noexcept{return op==na::Verb::drop_medkit||op==na::Verb::drop_bandage||(na::extended_verb(op)&&na::extended_drop(op));}
constexpr bool drop_equipment(na::Verb op)noexcept{return na::jacket_drop_verb(op)||na::echo_drop_verb(op);}
constexpr bool pickup_supply(na::Verb op)noexcept{return op==na::Verb::pickup_medkit||op==na::Verb::pickup_bandage||(na::extended_verb(op)&&!na::extended_drop(op));}
constexpr personal::Kind supply_kind(na::Verb op)noexcept{
    return op==na::Verb::drop_medkit||op==na::Verb::pickup_medkit?personal::Kind::medkit:op==na::Verb::drop_bandage||op==na::Verb::pickup_bandage?personal::Kind::bandage:
        na::extended_verb(op)?na::extended_kinds[na::extended_index(op)]:personal::Kind{};
}
constexpr bool box_action(na::Verb op)noexcept{return op==na::Verb::take_box_medkit||op==na::Verb::take_box_bandage||na::expanded_box_verb(op)||na::corpse_echo_verb(op)||na::corpse_sunrise_verb(op)||na::corpse_medusa_verb(op)||na::typed_box_verb(op);}
constexpr personal::Kind box_kind(na::Verb op)noexcept{
    return na::typed_box_weapon_verb(op)?personal::Kind::weapon:na::typed_box_ammo_verb(op)?personal::Kind::ammo:na::corpse_medusa_verb(op)?personal::Kind::medusa:na::corpse_sunrise_verb(op)?personal::Kind::jacket:na::corpse_echo_verb(op)?personal::Kind::echo:op==na::Verb::take_box_medkit?personal::Kind::medkit:op==na::Verb::take_box_bandage?personal::Kind::bandage:
        na::expanded_box_verb(op)?na::extended_kinds[na::expanded_box_index(op)]:personal::Kind{};
}
inline bool box_ready(const na::Outcome& o)noexcept{return (o.capabilities&(na::take_box_medkit_cap|na::take_box_bandage_cap))||o.box_mask||o.box_weapon_available||o.box_ammo_available;}
constexpr bool supported(na::Verb op)noexcept{
    return drop_supply(op)||pickup_supply(op)||drop_equipment(op)||na::consume_verb(op)||op==na::Verb::subscribe||op==na::Verb::refresh_weapon||na::shared_quest_pickup_verb(op)||na::repair_verb(op)||op==na::Verb::pickup_medkit||op==na::Verb::use_medkit||op==na::Verb::use_bandage||
        op==na::Verb::equip_pm||op==na::Verb::holster_pm||op==na::Verb::reload_pm||op==na::Verb::fire_pm_flight||na::jacket_active_verb(op)||op==na::Verb::pickup_weapon||op==na::Verb::pickup_ammo||op==na::Verb::cycle_weapon||na::weapon_mode_verb(op)||na::echo_active_verb(op)||na::echo_verb(op)||na::medusa_verb(op)||na::medusa_belt_verb(op)||na::jacket_verb(op)||box_action(op);
}
inline bool source_ready(const na::Outcome& o){return box_ready(o)||o.shared_quest_pickup_available||bool(o.repair_quote);}
constexpr bool source_action(na::Verb op)noexcept{return box_action(op)||na::shared_quest_pickup_verb(op)||na::repair_verb(op);}

// Only these real native providers retain a queued physical operation.
// A pending status is never a wire outcome or a generic new action grant.
constexpr bool deferred(na::Verb op)noexcept{
    return na::shared_quest_pickup_verb(op)||drop_supply(op)||pickup_supply(op)||drop_equipment(op)||na::consume_verb(op)||op==na::Verb::pickup_medkit||op==na::Verb::use_medkit||op==na::Verb::use_bandage||op==na::Verb::pickup_weapon||op==na::Verb::pickup_ammo||
        na::echo_verb(op)||na::medusa_verb(op)||na::jacket_verb(op)||box_action(op);
}
// Closed inventory vocabulary. Readiness is projected only DOWN from a
// real native owner callback. Unexpected mutation receipts are rejected,
// never stripped into a plausible success.
inline bool restricted(const na::Outcome& o){
    return na::valid(o)&&!(o.capabilities&~supported_caps)&&(!o.native_discharge||o.status==na::Status::applied)&&
        (!o.native_extended_code||na::extended_verb(na::extended_from_code(o.native_extended_code)));
}
inline std::optional<na::Outcome> project(na::Outcome o){
    if(!na::valid(o))return {};
    o.capabilities&=supported_caps;
    return restricted(o)?std::optional<na::Outcome>{o}:std::nullopt;
}
inline bool available(na::Verb verb,const na::Outcome& o){
    return supported(verb)&&restricted(o)&&o.status!=na::Status::recovery&&
        (verb==na::Verb::subscribe||(na::action_available(verb,o)&&na::weapon_available(verb,o)&&
        ((verb!=na::Verb::use_medkit&&verb!=na::Verb::drop_medkit)||o.medkits>0)&&
        (verb!=na::Verb::drop_bandage||(o.bandages_known&&o.bandages>0))&&na::bandage_available(verb,o)&&
        ((!pickup_supply(verb)&&!box_action(verb))||na::extended_units(o)<personal::capacity)));
}
inline bool same_bag(const na::Outcome& a,const na::Outcome& b){
    return a.inventory_known&&b.inventory_known&&a.medkits==b.medkits&&a.bandages_known==b.bandages_known&&a.bandages==b.bandages&&
        a.weapon.known==b.weapon.known&&a.weapon.present==b.weapon.present&&a.weapon.hand==b.weapon.hand&&a.weapon.rounds==b.weapon.rounds&&na::same_reserves(a.weapon,b.weapon)&&a.weapon.reserve==b.weapon.reserve&&a.weapon.section==b.weapon.section&&a.weapon.capacity==b.weapon.capacity&&a.weapon.owned==b.weapon.owned&&a.weapon.selected==b.weapon.selected&&a.weapon.fire_mode==b.weapon.fire_mode&&
        a.extended.known==b.extended.known&&a.extended.counts==b.extended.counts&&
        a.jacket_known==b.jacket_known&&a.jacket_carried==b.jacket_carried&&a.jacket_active==b.jacket_active&&
        a.echo_known==b.echo_known&&a.echo_carried==b.echo_carried&&a.echo_active==b.echo_active&&a.medusa_known==b.medusa_known&&a.medusa_carried==b.medusa_carried&&a.medusa_belt_active==b.medusa_belt_active;
}
inline na::Receipt receipt(nr::Frame ack,std::uint32_t ordinal,na::Outcome value){
    // One explicit current typed receipt version, never arbitrary OV traffic.
    return {ack,ordinal,std::move(value),true,true,true,true,true,true,true,true,true,true,true,true,true,true,true};
}
inline bool exact_receipt(const na::Receipt& r){
    return r.jacket_active&&r.medusa&&r.echo_active&&r.echo_drop&&r.echo&&r.jacket_drop&&r.expanded_boxes&&r.gear&&r.consumption&&r.extended&&
        r.flight&&r.treatment&&r.combat&&r.weapon&&r.supplies&&na::valid(r)&&restricted(r.value);
}
inline bool follows(const na::Request& req,const na::Receipt& reply,const na::Outcome& before){
    if(!supported(req.verb)||!na::valid(req)||!exact_receipt(reply)||req.ordinal!=reply.ordinal||
       !nr::follows(req.ack.scope,reply.ack.scope)||req.ack.sequence>reply.ack.sequence||
       req.ack.solved.role!=reply.ack.solved.role||req.ack.solved.step>reply.ack.solved.step||!na::matches_verb(req.verb,reply.value))return false;
    if(reply.value.status!=na::Status::applied)return true;
    if(!available(req.verb,before))return false;
    auto projected=before;
    if(req.verb==na::Verb::use_medkit){if(!before.medkits)return false;--projected.medkits;}
    else if(req.verb==na::Verb::use_bandage){
        if(!before.bandages_known||!before.bandages||reply.value.native_bandage_before!=before.bandages)return false;
        --projected.bandages;
    }
    else if(na::consume_verb(req.verb)){
        const auto n=na::consume_index(req.verb);
        if(!na::consumption_receipt_follows(req,reply,before)||!before.extended.counts[n]||
           reply.value.native_consumed_before!=before.extended.counts[n])return false;
        --projected.extended.counts[n];
    }
    else if(req.verb==na::Verb::pickup_weapon||na::typed_box_weapon_verb(req.verb)){
        if(na::typed_box_weapon_verb(req.verb)&&reply.value.native_box_weapon_section!=before.box_weapon_section)return false;
        if(!reply.value.native_weapon_pickup||!na::same_reserves(reply.value.weapon,before.weapon)||reply.value.weapon.hand!=before.weapon.hand||
           na::weapon_count(reply.value.weapon)!=na::weapon_count(before.weapon)+1u)return false;
        if(before.weapon.hand&&(reply.value.weapon.section!=before.weapon.section||reply.value.weapon.capacity!=before.weapon.capacity||reply.value.weapon.rounds!=before.weapon.rounds||reply.value.weapon.fire_mode!=before.weapon.fire_mode||
           (before.weapon.selected&&reply.value.weapon.selected!=before.weapon.selected)))return false;
        projected.weapon=reply.value.weapon;
    }
    else if(req.verb==na::Verb::pickup_ammo||na::typed_box_ammo_verb(req.verb)){
        if(na::typed_box_ammo_verb(req.verb)&&(reply.value.native_ammo_pickup!=before.box_ammo_type||reply.value.native_ammo_count!=before.box_ammo_count))return false;
        const auto idx=native_weapon::private_cartridge_index(reply.value.native_ammo_pickup);
        if(!idx||!reply.value.native_ammo_count||!reply.value.weapon.reserves_known)return false;
        auto expected=na::reserve_counts(before.weapon);if(expected[*idx])return false;
        expected[*idx]=reply.value.native_ammo_count;if(expected!=na::reserve_counts(reply.value.weapon))return false;
        projected.weapon.reserves_known=true;projected.weapon.reserves=expected;projected.weapon.reserve=expected[na::reserve_channel(projected.weapon)];
    }
    else if(req.verb==na::Verb::drop_medkit){if(!before.medkits)return false;--projected.medkits;}
    else if(req.verb==na::Verb::drop_bandage){if(!before.bandages_known||!before.bandages)return false;--projected.bandages;}
    else if(req.verb==na::Verb::pickup_bandage){if(!before.bandages_known||before.bandages>=personal::capacity)return false;++projected.bandages;}
    else if(na::extended_verb(req.verb)){
        const auto n=na::extended_index(req.verb);
        if(!na::extended_receipt_follows(req,reply,before)||reply.value.native_extended_before!=before.extended.counts[n])return false;
        if(na::extended_drop(req.verb)){if(!projected.extended.counts[n])return false;--projected.extended.counts[n];}
        else{if(projected.extended.counts[n]>=personal::capacity)return false;++projected.extended.counts[n];}
    }
    else if(req.verb==na::Verb::pickup_medkit||req.verb==na::Verb::take_box_medkit){if(before.medkits>=personal::capacity)return false;++projected.medkits;}
    else if(req.verb==na::Verb::take_box_bandage){if(!before.bandages_known||before.bandages>=personal::capacity)return false;++projected.bandages;}
    else if(na::expanded_box_verb(req.verb)){
        const auto n=na::expanded_box_index(req.verb);
        if(!na::expanded_box_receipt_follows(req,reply,before)||reply.value.native_box_before!=before.extended.counts[n]||
           before.extended.counts[n]>=personal::capacity)return false;
        ++projected.extended.counts[n];
    }
    else if(req.verb==na::Verb::equip_pm||req.verb==na::Verb::holster_pm){
        if(!na::weapon_follows(req.verb,before,reply.value))return false;projected.weapon=reply.value.weapon;
    }else if(req.verb==na::Verb::reload_pm||req.verb==na::Verb::fire_pm_flight||req.verb==na::Verb::cycle_weapon||na::weapon_mode_verb(req.verb)){
        // No requested ammo amount, target, muzzle, hit or damage. The
        // actual settled stock source is the only evidence for one spend.
        if(!na::weapon_follows(req.verb,before,reply.value))return false;
        projected.weapon=reply.value.weapon;
    }else if(na::corpse_sunrise_verb(req.verb)){
        if(reply.value.native_box_code!=na::corpse_sunrise_code||!reply.value.native_jacket_pickup||before.jacket_carried||!reply.value.jacket_carried)return false;
        projected.jacket_carried=reply.value.jacket_carried;
    }else if(na::jacket_verb(req.verb)){
        if(!na::jacket_receipt_follows(req,reply,before))return false;projected.jacket_carried=reply.value.jacket_carried;
    }else if(na::jacket_drop_verb(req.verb)){
        if(!na::jacket_drop_receipt_follows(req,reply,before))return false;
        projected.jacket_carried=false;
    }else if(na::echo_drop_verb(req.verb)){
        if(!na::echo_drop_receipt_follows(req,reply,before))return false;
        projected.echo_carried=false;
    }else if(na::jacket_active_verb(req.verb)){
        if(!na::jacket_active_receipt_follows(req,reply,before))return false;projected.jacket_active=reply.value.jacket_active;
    }else if(na::corpse_echo_verb(req.verb)){
        if(reply.value.native_box_code!=na::corpse_echo_code||!reply.value.native_echo_pickup||before.echo_carried||!reply.value.echo_carried)return false;
        projected.echo_carried=reply.value.echo_carried;
    }else if(na::echo_verb(req.verb)){
        if(!na::echo_receipt_follows(req,reply,before))return false;projected.echo_carried=reply.value.echo_carried;
    }else if(na::corpse_medusa_verb(req.verb)){
        if(reply.value.native_box_code!=na::corpse_medusa_code||!reply.value.native_medusa_pickup||before.medusa_carried||!reply.value.medusa_carried)return false;
        projected.medusa_carried=reply.value.medusa_carried;
    }else if(na::medusa_verb(req.verb)){
        if(!na::medusa_receipt_follows(req,reply,before))return false;projected.medusa_carried=reply.value.medusa_carried;
    }else if(na::medusa_belt_verb(req.verb)){
        if(reply.value.medusa_belt_active!=(req.verb==na::Verb::belt_medusa))return false;
        projected.medusa_belt_active=reply.value.medusa_belt_active;
    }else if(na::echo_active_verb(req.verb)){
        if(!na::echo_active_receipt_follows(req,reply,before))return false;projected.echo_active=reply.value.echo_active;
    }else if(na::repair_verb(req.verb)){
        if(!before.repair_quote||!reply.value.native_repair_paid||!(*before.repair_quote==*reply.value.native_repair_paid)||
           reply.value.repair_money_after!=before.repair_quote->money-before.repair_quote->price)return false;
    }else if(na::shared_quest_pickup_verb(req.verb)){
        if(!reply.value.native_shared_quest_pickup)return false; // actual canonical stock item; guest bag unchanged
    }else if(req.verb==na::Verb::refresh_weapon)return true; // actual new readback, not a local mutation
    else return false;
    return same_bag(projected,reply.value);
}
enum class Op:std::uint8_t {intent=1,receipt};
struct Frame{
    Op op;bootstrap::Token checkpoint,native;
    std::uint64_t request{},serial{},basis{};
    std::optional<na::Request> intent;std::optional<na::Receipt> result;Digest tag{};
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||
       f.checkpoint==f.native||!f.request||!f.serial)return false;
    if(f.op==Op::intent)return f.intent&&!f.result&&supported(f.intent->verb)&&na::valid(*f.intent)&&
        f.intent->ack.scope.token==f.native&&bool(f.basis)==bool(f.intent->ordinal);
    return f.op==Op::receipt&&!f.intent&&f.result&&f.basis&&exact_receipt(*f.result)&&f.result->ack.scope.token==f.native;
}
inline bool host_to_guest(Op op)noexcept{return op==Op::receipt;}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+32+8+8+8,limit=512;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='I'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','I',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.basis,8);
    // Canonical closed Request or full op17 Receipt only. No opaque
    // payload accepted by a legacy action/stock packet dispatcher.
    const auto body=f.intent?na::wire::encode(*f.intent):na::wire::encode(*f.result);
    if(body.empty()||b.size()+body.size()+32>limit)return {};
    b.insert(b.end(),body.begin(),body.end());return b;
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.token(),r.get(8),r.get(8),r.get(8)};
    const auto size=r.n-32;
    if(f.op==Op::intent)f.intent=na::wire::request(r.d,size);
    else f.result=na::wire::receipt(r.d,size);
    std::copy(r.d+size,r.d+size+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);
    if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
}

#include "managed_action_panel.hpp"
#include "oxrmp/remote_native_inventory.hpp"
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_native_held_hud.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include <iostream>
using namespace oxrmp;namespace na=native_guest_action;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};nr::Scope s{token,16,5,3,4,{17,91,3,{5,17}}};
    const nr::Frame ack{nr::Op::acknowledge,s,7,{77,12}};
    auto req=na::Request{ack,na::Verb::use_medkit,1};const auto bytes=na::wire::encode(req);
    CHECK(bytes.size()==na::wire::header+5&&na::wire::request(bytes.data(),bytes.size())->ordinal==1);
    CHECK(!na::wire::request(bytes.data(),bytes.size()-1));
    auto bad=bytes;bad.push_back(1);CHECK(!na::wire::request(bad.data(),bad.size()));
    bad=bytes;bad.back()=88;CHECK(!na::wire::request(bad.data(),bad.size()));
    req.ordinal=0;CHECK(na::wire::encode(req).empty());
    req.verb=na::Verb::subscribe;CHECK(!na::wire::encode(req).empty());
    req.verb=na::Verb::subscribe_pickup;CHECK(!na::wire::encode(req).empty());
    req.ordinal=1;CHECK(na::wire::encode(req).empty());
    req.verb=na::Verb::drop_medkit;CHECK(!na::wire::encode(req).empty());
    req.verb=na::Verb::pickup_medkit;const auto pickup=na::wire::encode(req);
    CHECK(pickup.size()==na::wire::header+5&&na::wire::request(pickup.data(),pickup.size())->verb==na::Verb::pickup_medkit);
    CHECK(!(na::all_caps&na::pickup_medkit_cap)&&(na::full_caps&na::pickup_medkit_cap));
    CHECK(na::negotiated_caps(na::full_caps,false)==na::all_caps&&na::negotiated_caps(na::full_caps,true)==na::full_caps);
    CHECK(na::negotiated_caps(na::supply_caps,false)==na::all_caps&&na::negotiated_caps(na::supply_caps,true)==na::full_caps&&
        na::negotiated_caps(na::supply_caps,true,true)==na::supply_caps);
    CHECK(na::bandage_verb(na::Verb::drop_bandage)&&na::bandage_verb(na::Verb::pickup_bandage)&&!na::bandage_verb(na::Verb::pickup_medkit));
    CHECK(na::negotiated_caps(na::box_caps,false)==na::all_caps&&na::negotiated_caps(na::box_caps,true)==na::full_caps&&
        na::negotiated_caps(na::box_caps,true,true)==na::supply_caps&&na::negotiated_caps(na::box_caps,true,true,true)==na::box_caps);
    CHECK(na::box_verb(na::Verb::take_box_medkit)&&na::box_verb(na::Verb::take_box_bandage)&&!na::box_verb(na::Verb::pickup_medkit));
    CHECK(na::world_verb(na::Verb::take_box_medkit)&&na::bandage_verb(na::Verb::take_box_bandage));
    req.verb=na::Verb::subscribe_boxes;req.ordinal=0;CHECK(!na::wire::encode(req).empty());
    req.ordinal=1;CHECK(na::wire::encode(req).empty());
    req.verb=na::Verb::take_box_medkit;const auto from_box=na::wire::encode(req);
    CHECK(from_box.size()==na::wire::header+5&&na::wire::request(from_box.data(),from_box.size())->verb==na::Verb::take_box_medkit);
    req.verb=na::Verb::take_box_bandage;CHECK(!na::wire::encode(req).empty());
    req.verb=na::Verb::subscribe_supplies;req.ordinal=0;CHECK(!na::wire::encode(req).empty());
    req.ordinal=1;CHECK(na::wire::encode(req).empty());
    req.verb=na::Verb::drop_bandage;const auto bandage=na::wire::encode(req);
    CHECK(bandage.size()==na::wire::header+5&&na::wire::request(bandage.data(),bandage.size())->verb==na::Verb::drop_bandage);
    req.verb=na::Verb::pickup_bandage;CHECK(!na::wire::encode(req).empty());
    req.ack.solved.step++;CHECK(!na::same_ack(req.ack,ack));
    auto result=na::Receipt{ack,1,{na::Status::applied,2,true,na::all_caps}};
    auto reply=na::wire::encode(result);CHECK(reply.size()==na::wire::header+8&&na::wire::receipt(reply.data(),reply.size())->value.medkits==2);
    result.value.inventory_known=false;CHECK(na::wire::encode(result).empty());
    result.value={na::Status::pending};CHECK(na::wire::encode(result).empty());
    result.value={na::Status::waiting};CHECK(na::wire::encode(result).empty());
    result.value={na::Status::applied,1,true,128};CHECK(na::wire::encode(result).empty());
    result.value={na::Status::idle,0,true,na::use_medkit_cap};CHECK(na::wire::encode(result).empty());
    result.ordinal=0;CHECK(!na::wire::encode(result).empty());
    result.value={na::Status::idle,0,true,na::full_caps};const auto enabled=na::wire::encode(result);
    CHECK(na::wire::receipt(enabled.data(),enabled.size())->value.capabilities==na::full_caps);
    CHECK(enabled.size()==na::wire::receipt_size(false)&&enabled[3]==2&&!na::wire::receipt(enabled.data(),enabled.size())->supplies);
    // Legacy receipt bytes cannot acquire new bits or a second count.
    result.value={na::Status::idle,2,true,na::supply_caps,3,true};CHECK(na::wire::encode(result).empty());
    result.supplies=true;const auto supply_ready=na::wire::encode(result);
    CHECK(supply_ready.size()==na::wire::receipt_size(true)&&supply_ready[3]==3);
    const auto decoded=na::wire::receipt(supply_ready.data(),supply_ready.size());
    CHECK(decoded&&decoded->supplies&&decoded->value.medkits==2&&decoded->value.bandages==3&&decoded->value.bandages_known);
    auto wrong_size=supply_ready;wrong_size[3]=2;CHECK(!na::wire::receipt(wrong_size.data(),wrong_size.size()));
    auto wrong_known=supply_ready;wrong_known.back()=2;CHECK(!na::wire::receipt(wrong_known.data(),wrong_known.size()));
    CHECK(!na::wire::receipt(supply_ready.data(),supply_ready.size()-1));
    result.value.bandages_known=false;CHECK(na::wire::encode(result).empty());
    result.value={na::Status::idle,64,true,na::supply_caps,1,true};CHECK(na::wire::encode(result).empty());
    CHECK(!na::matches_verb(na::Verb::drop_bandage,{na::Status::applied,2,true}));
    CHECK(na::matches_verb(na::Verb::drop_bandage,{na::Status::applied,2,true,0,0,true}));
    CHECK(na::matches_verb(na::Verb::pickup_bandage,{na::Status::denied,2,true}));
    CHECK(!na::matches_verb(na::Verb::take_box_bandage,{na::Status::applied,2,true}));
    CHECK(na::matches_verb(na::Verb::take_box_bandage,{na::Status::applied,2,true,0,1,true}));
    CHECK(na::matches_verb(na::Verb::take_box_medkit,{na::Status::applied,3,true,0,1,true}));
    result.value={na::Status::idle,2,true,na::box_caps,3,true};result.supplies=false;CHECK(na::wire::encode(result).empty());
    result.supplies=true;const auto boxes=na::wire::encode(result);
    CHECK(boxes.size()==supply_ready.size()&&na::wire::receipt(boxes.data(),boxes.size())->value.capabilities==na::box_caps);
    // Explicit weapon negotiation: older receipt shapes/masks are unchanged.
    req.verb=na::Verb::subscribe_weapon;req.ordinal=0;CHECK(!na::wire::encode(req).empty());
    req.ordinal=1;CHECK(na::wire::encode(req).empty());
    for(auto verb:{na::Verb::reload_pm,na::Verb::equip_pm,na::Verb::holster_pm}){
        req.verb=verb;const auto b=na::wire::encode(req);CHECK(b.size()==na::wire::header+5&&na::wire::request(b.data(),b.size())->verb==verb);}
    CHECK(na::negotiated_caps(na::weapon_caps,true,true,true)==na::box_caps&&na::negotiated_caps(na::weapon_caps,true,true,true,true)==na::weapon_caps);
    auto carried=personal::managed_armed_starter();const auto weapon=na::weapon_state(carried);
    CHECK(weapon&&weapon->known&&weapon->present&&!weapon->hand&&!weapon->rounds&&weapon->reserve==8);
    na::Outcome armed{na::Status::idle,1,true,na::weapon_caps,2,true,*weapon};
    result.value=armed;CHECK(na::wire::encode(result).empty()); // old op3 cannot carry new count/caps
    result.weapon=true;const auto weapon_ready=na::wire::encode(result);CHECK(weapon_ready.size()==na::wire::receipt_size(true,true)&&weapon_ready[3]==4);
    const auto weapon_row=na::wire::receipt(weapon_ready.data(),weapon_ready.size());
    CHECK(weapon_row&&weapon_row->weapon&&weapon_row->value.capabilities==na::weapon_caps&&weapon_row->value.weapon.reserve==8);
    auto malformed=weapon_ready;malformed[malformed.size()-4]=8;CHECK(!na::wire::receipt(malformed.data(),malformed.size()));
    CHECK(!na::wire::receipt(weapon_ready.data(),weapon_ready.size()-1));
    CHECK(na::weapon_available(na::Verb::reload_pm,armed)&&na::weapon_available(na::Verb::equip_pm,armed)&&!na::weapon_available(na::Verb::holster_pm,armed));
    auto refilled=armed;refilled.status=na::Status::applied;refilled.weapon.rounds=8;refilled.weapon.reserve=0;
    CHECK(na::weapon_follows(na::Verb::reload_pm,armed,refilled)&&!na::weapon_available(na::Verb::reload_pm,refilled));
    auto wrong_refill=refilled;wrong_refill.weapon.reserve=1;CHECK(!na::weapon_follows(na::Verb::reload_pm,armed,wrong_refill));
    auto in_hand=refilled;in_hand.weapon.hand=true;CHECK(na::weapon_follows(na::Verb::equip_pm,refilled,in_hand)&&na::weapon_follows(na::Verb::holster_pm,in_hand,refilled));
    CHECK(!na::matches_verb(na::Verb::equip_pm,refilled)&&!na::matches_verb(na::Verb::holster_pm,in_hand));
    CHECK(!na::matches_verb(na::Verb::reload_pm,{na::Status::applied,2,true}));
    // Staged fire contract: this is a wire/receipt fixture only, NOT an
    // actual native projectile, target receiver or authorized firing route.
    static_assert(na::request_ttl_ms(na::Verb::fire_pm)==250&&na::request_ttl_ms(na::Verb::reload_pm)==1800,"one-shot arrival budget");
    CHECK(na::combat_verb(na::Verb::fire_pm)&&!na::weapon_verb(na::Verb::fire_pm)); // cannot become the old holster dispatcher
    CHECK(!(na::weapon_caps&na::fire_pm_cap)&&na::negotiated_caps(na::combat_caps,true,true,true,true)==na::weapon_caps);
    CHECK(na::negotiated_caps(na::combat_caps,true,true,true,true,true)==na::combat_caps);
    const na::Request fire_req{ack,na::Verb::fire_pm,91};const auto fire_wire=na::wire::encode(fire_req);
    CHECK(fire_wire.size()==na::wire::header+5&&na::wire::request(fire_wire.data(),fire_wire.size())->verb==na::Verb::fire_pm);
    auto fire_before=in_hand;fire_before.capabilities=na::combat_caps;
    CHECK(na::weapon_available(na::Verb::fire_pm,fire_before)&&!na::weapon_available(na::Verb::fire_pm,refilled));
    auto fire_after=fire_before;fire_after.weapon.rounds=7;fire_after.native_discharge=123;
    const na::Receipt fire_reply{ack,91,fire_after,true,true,true};const auto fire_bytes=na::wire::encode(fire_reply);
    CHECK(fire_bytes.size()==na::wire::receipt_size(true,true,true)&&fire_bytes[3]==5);
    const auto fire_decoded=na::wire::receipt(fire_bytes.data(),fire_bytes.size());
    CHECK(fire_decoded&&fire_decoded->combat&&fire_decoded->value.native_discharge==123&&na::fire_receipt_follows(fire_req,*fire_decoded,fire_before,122));
    CHECK(!na::fire_receipt_follows(fire_req,*fire_decoded,fire_before,123)); // serial replay on same exact role
    auto false_fire=fire_reply;false_fire.value.native_discharge=0;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0)); // ammo decrement is not a discharge
    false_fire=fire_reply;false_fire.value.weapon.rounds=6;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;false_fire.value.weapon.reserve=1;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;false_fire.value.weapon.hand=false;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;++false_fire.ordinal;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;++false_fire.ack.solved.role;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;++false_fire.ack.scope.identity.birth;CHECK(!na::fire_receipt_follows(fire_req,false_fire,fire_before,0));
    false_fire=fire_reply;false_fire.combat=false;CHECK(na::wire::encode(false_fire).empty()); // old op4 cannot advertise staged combat
    CHECK(!na::matches_verb(na::Verb::holster_pm,fire_after));
    auto denied_fire=fire_reply;denied_fire.value={na::Status::stale};CHECK(na::fire_receipt_follows(fire_req,denied_fire,fire_before,123));
    auto prior_ack=denied_fire;--prior_ack.ack.sequence;CHECK(!na::fire_receipt_follows(fire_req,prior_ack,fire_before,123));
    auto newer_ack=denied_fire;++newer_ack.ack.sequence;CHECK(na::fire_receipt_follows(fire_req,newer_ack,fire_before,123));
    // Exact original grant-copy identity is retention-only: altered actor,
    // role, step or sequence never proves an unacknowledged ordinal.
    auto issued=ack;issued.op=nr::Op::grant;CHECK(na::issued_ack_copy(issued,ack));
    auto wrong_issued=issued;++wrong_issued.sequence;CHECK(!na::issued_ack_copy(wrong_issued,ack));
    wrong_issued=issued;++wrong_issued.solved.step;CHECK(!na::issued_ack_copy(wrong_issued,ack));
    wrong_issued=issued;++wrong_issued.scope.identity.birth;CHECK(!na::issued_ack_copy(wrong_issued,ack));
    CHECK(!na::issued_ack_copy(ack,ack));
    // Exact readback is a new nonmutating ordinal, not a resubmitted PM
    // operation or an invented state from a definitive stale receipt.
    req.verb=na::Verb::refresh_weapon;req.ordinal=2;
    CHECK(na::wire::request(na::wire::encode(req).data(),na::wire::header+5)->verb==na::Verb::refresh_weapon);
    CHECK(!(na::box_caps&na::refresh_weapon_cap)&&!na::weapon_verb(na::Verb::refresh_weapon));
    CHECK(na::matches_verb(na::Verb::refresh_weapon,refilled)&&!na::matches_verb(na::Verb::refresh_weapon,{na::Status::applied,2,true}));
    static_surface::ManagedActionPanel panel;const na::Outcome ready{na::Status::idle,3,true,na::use_medkit_cap};
    panel.focus(true);panel.key(na::Verb::use_medkit,true);panel.update(ready,true);CHECK(!panel.take()); // no pre-capability key replay
    panel.key(na::Verb::use_medkit,false);panel.key(na::Verb::use_medkit,true);CHECK(panel.take()==na::Verb::use_medkit);
    panel.key(na::Verb::use_medkit,true);CHECK(!panel.take()); // held key is not a new intention
    panel.key(na::Verb::drop_medkit,true);CHECK(!panel.take()); // unavailable operation
    panel.key(na::Verb::use_medkit,false);panel.key(na::Verb::use_medkit,true);panel.update({},false);CHECK(!panel.take());
    panel.update(ready,true);panel.key(na::Verb::use_medkit,true);CHECK(!panel.take()); // stale role gap did not replay
    panel.key(na::Verb::use_medkit,false);panel.key(na::Verb::use_medkit,true);panel.focus(false);CHECK(!panel.take());
    panel.focus(true);panel.update(ready,true);panel.key(na::Verb::use_medkit,false);panel.key(na::Verb::use_medkit,true);CHECK(panel.take()==na::Verb::use_medkit);
    panel.update(na::Outcome{na::Status::waiting},true);panel.key(na::Verb::use_medkit,false);panel.key(na::Verb::use_medkit,true);CHECK(!panel.take());
    // Pickup is an independent physical key edge and never a queued old F.
    panel.update(ready,true);panel.key(na::Verb::pickup_medkit,true);CHECK(!panel.take());
    panel.update(na::Outcome{na::Status::idle,0,true,na::full_caps},true);panel.key(na::Verb::pickup_medkit,true);CHECK(!panel.take());
    panel.key(na::Verb::pickup_medkit,false);panel.key(na::Verb::pickup_medkit,true);CHECK(panel.take()==na::Verb::pickup_medkit);
    panel.key(na::Verb::drop_medkit,false);panel.key(na::Verb::drop_medkit,true);CHECK(panel.take()==na::Verb::drop_medkit);
    panel.key(na::Verb::pickup_medkit,true);CHECK(!panel.take()); // releasing G never releases F
    panel.key(na::Verb::pickup_bandage,true);CHECK(!panel.take()); // not negotiated on the previous host
    panel.update(na::Outcome{na::Status::idle,2,true,na::supply_caps,0,true},true);
    panel.key(na::Verb::pickup_bandage,true);CHECK(!panel.take()); // negotiation never replays old N
    panel.key(na::Verb::pickup_bandage,false);panel.key(na::Verb::pickup_bandage,true);CHECK(panel.take()==na::Verb::pickup_bandage);
    panel.key(na::Verb::drop_bandage,true);CHECK(panel.take()==na::Verb::drop_bandage);
    panel.key(na::Verb::pickup_bandage,true);CHECK(!panel.take());
    panel.key(na::Verb::take_box_bandage,true);CHECK(!panel.take()); // V/M unavailable for the prior supplies-only protocol
    panel.update(na::Outcome{na::Status::idle,2,true,na::box_caps,0,true},true);
    panel.key(na::Verb::take_box_bandage,true);CHECK(!panel.take()); // no replay on capability upgrade
    panel.key(na::Verb::take_box_bandage,false);panel.key(na::Verb::take_box_bandage,true);CHECK(panel.take()==na::Verb::take_box_bandage);
    panel.key(na::Verb::take_box_medkit,true);CHECK(panel.take()==na::Verb::take_box_medkit);
    panel.key(na::Verb::take_box_bandage,true);CHECK(!panel.take());

    panel.clear();panel.focus(true);panel.key(na::Verb::reload_pm,true);panel.update(armed,true);CHECK(!panel.take());
    panel.key(na::Verb::reload_pm,false);panel.key(na::Verb::reload_pm,true);CHECK(panel.take()==na::Verb::reload_pm);
    panel.sent(na::Verb::reload_pm);panel.key(na::Verb::equip_pm,true);CHECK(!panel.take());
    panel.update(refilled,true);panel.key(na::Verb::equip_pm,true);CHECK(!panel.take());
    panel.key(na::Verb::equip_pm,false);panel.key(na::Verb::equip_pm,true);CHECK(panel.take()==na::Verb::equip_pm);
    panel.sent(na::Verb::equip_pm);panel.update(in_hand,true);panel.key(na::Verb::holster_pm,true);CHECK(panel.take()==na::Verb::holster_pm);
    panel.sent(na::Verb::holster_pm);panel.focus(false);panel.focus(true);panel.update(refilled,true);
    CHECK(panel.last()==na::Verb::holster_pm); // journal/focus cannot relabel a PM receipt as medkit use
    panel.sent(na::Verb::holster_pm);panel.key(na::Verb::refresh_weapon,true);CHECK(!panel.take());
    na::Outcome stale{na::Status::stale,0,false,na::weapon_caps};panel.update(stale,true);
    panel.key(na::Verb::refresh_weapon,true);CHECK(!panel.take()); // no held U replay
    panel.key(na::Verb::refresh_weapon,false);panel.key(na::Verb::refresh_weapon,true);CHECK(panel.take()==na::Verb::refresh_weapon);
    panel.key(na::Verb::equip_pm,false);panel.key(na::Verb::equip_pm,true);CHECK(!panel.take()); // no mutation from unknown state
    // Left mouse uses the same discrete input panel: unavailable down edge
    // is never replayed after actual capability arrives. Holding does not
    // trigger a second request, even after the first native receipt.
    panel.clear();panel.focus(true);panel.update(in_hand,true);
    panel.key(na::Verb::fire_pm,true);CHECK(!panel.take());
    panel.update(fire_before,true);panel.key(na::Verb::fire_pm,true);CHECK(!panel.take());
    panel.key(na::Verb::fire_pm,false);panel.key(na::Verb::fire_pm,true);CHECK(panel.take()==na::Verb::fire_pm);
    panel.sent(na::Verb::fire_pm);panel.update(fire_after,true);panel.key(na::Verb::fire_pm,true);CHECK(!panel.take());
    panel.key(na::Verb::fire_pm,false);panel.key(na::Verb::fire_pm,true);panel.update({},false);CHECK(!panel.take());
    panel.update(fire_after,true);panel.key(na::Verb::fire_pm,true);CHECK(!panel.take());
    CHECK(!na::fire_receipt_follows(fire_req,fire_reply,fire_before,fire_reply.value.native_discharge));
    // K uses a distinct negotiated vocabulary and exact native pre-debit
    // count. A previous local HUD count may be older than a quest handoff.
    CHECK(na::treatment_verb(na::Verb::use_medkit)&&na::treatment_verb(na::Verb::use_bandage)&&!na::world_verb(na::Verb::use_bandage));
    CHECK(na::negotiated_caps(na::treatment_caps,true,true,true,true,true)==na::combat_caps);
    CHECK(na::negotiated_caps(na::treatment_caps,true,true,true,true,true,true)==na::treatment_caps);
    const na::Request treatment_sub{ack,na::Verb::subscribe_treatment,0};CHECK(!na::wire::encode(treatment_sub).empty());
    const na::Request k{ack,na::Verb::use_bandage,92};CHECK(!na::wire::encode(k).empty());
    auto old_hud=fire_before;old_hud.capabilities=na::treatment_caps;old_hud.bandages_known=true;old_hud.bandages=1;
    auto k_actual=old_hud;k_actual.status=na::Status::applied;k_actual.native_bandage_before=3;k_actual.bandages=2;
    const na::Receipt k_receipt{ack,92,k_actual,true,true,true,true};
    const auto k_wire=na::wire::encode(k_receipt);CHECK(k_wire.size()==na::wire::receipt_size(true,true,true,true)&&k_wire[3]==6);
    const auto k_decoded=na::wire::receipt(k_wire.data(),k_wire.size());CHECK(k_decoded&&na::bandage_receipt_follows(k,*k_decoded,old_hud));
    auto bad_k=k_receipt;bad_k.value.native_bandage_before=2;CHECK(!na::bandage_receipt_follows(k,bad_k,old_hud));
    bad_k=k_receipt;bad_k.value.native_bandage_before=0;CHECK(!na::bandage_receipt_follows(k,bad_k,old_hud));
    bad_k=k_receipt;bad_k.treatment=false;CHECK(na::wire::encode(bad_k).empty()); // old op5 remains unchanged and cannot carry K pre-count
    bad_k=k_receipt;++bad_k.ordinal;CHECK(!na::bandage_receipt_follows(k,bad_k,old_hud));
    bad_k=k_receipt;--bad_k.ack.sequence;CHECK(!na::bandage_receipt_follows(k,bad_k,old_hud));
    CHECK(!na::matches_verb(na::Verb::drop_bandage,k_actual)&&!na::matches_verb(na::Verb::use_medkit,k_actual));
    auto empty=old_hud;empty.bandages=0;CHECK(!na::bandage_available(na::Verb::use_bandage,empty));
    panel.clear();panel.focus(true);panel.update(fire_before,true);panel.key(na::Verb::use_bandage,true);CHECK(!panel.take());
    panel.update(old_hud,true);panel.key(na::Verb::use_bandage,true);CHECK(!panel.take());
    panel.key(na::Verb::use_bandage,false);panel.key(na::Verb::use_bandage,true);CHECK(panel.take()==na::Verb::use_bandage);
    panel.sent(na::Verb::use_bandage);panel.update(k_actual,true);panel.key(na::Verb::use_bandage,true);CHECK(!panel.take());
    // A native source-only actual flight is not a hit. It has a distinct
    // exact owner intent and receipt; old op5/6 must not carry or display it.
    CHECK(na::negotiated_caps(na::flight_caps,true,true,true,true,true,true)==na::treatment_caps);
    CHECK(na::negotiated_caps(na::flight_caps,true,true,true,true,true,true,true)==na::flight_caps);
    const na::Request flight_req{ack,na::Verb::fire_pm_flight,93};CHECK(!na::wire::encode(flight_req).empty());
    const na::Request flight_sub{ack,na::Verb::subscribe_flight,0};CHECK(!na::wire::encode(flight_sub).empty());
    auto flight_before=fire_before;flight_before.capabilities=na::flight_caps;
    auto actual_flight=flight_before;actual_flight.weapon.rounds=7;actual_flight.native_discharge=124;actual_flight.native_discharge_flight=true;
    actual_flight.status=na::Status::applied;
    const na::Receipt flight_receipt{ack,93,actual_flight,true,true,true,true,true};
    const auto flight_wire=na::wire::encode(flight_receipt);CHECK(flight_wire.size()==na::wire::receipt_size(true,true,true,true,true)&&flight_wire[3]==7);
    const auto decoded_flight=na::wire::receipt(flight_wire.data(),flight_wire.size());CHECK(decoded_flight&&na::fire_receipt_follows(flight_req,*decoded_flight,flight_before,123));
    CHECK(!na::fire_receipt_follows(flight_req,flight_receipt,flight_before,124));
    auto bad_flight=flight_receipt;bad_flight.flight=false;CHECK(na::wire::encode(bad_flight).empty());
    bad_flight=flight_receipt;bad_flight.value.native_discharge=0;CHECK(!na::valid(bad_flight));
    auto invalid_flag=flight_wire;invalid_flag.back()=2;CHECK(!na::wire::receipt(invalid_flag.data(),invalid_flag.size()));
    auto legacy_intent=flight_req;legacy_intent.verb=na::Verb::fire_pm;CHECK(!na::fire_receipt_follows(legacy_intent,flight_receipt,flight_before,122));
    auto terminal_from_new=flight_receipt;terminal_from_new.value.native_discharge_flight=false;
    CHECK(na::fire_receipt_follows(flight_req,terminal_from_new,flight_before,123));
    panel.clear();panel.focus(true);panel.update(fire_before,true);panel.trigger(true);CHECK(panel.take()==na::Verb::fire_pm);
    panel.sent(na::Verb::fire_pm);panel.update(flight_before,true);panel.trigger(true);CHECK(!panel.take()); // cap upgrade cannot replay one held LMB
    panel.trigger(false);panel.trigger(true);CHECK(panel.take()==na::Verb::fire_pm_flight);
    panel.focus(false);panel.focus(true);panel.update(flight_before,true);panel.trigger(true);CHECK(!panel.take());
    panel.trigger(false);panel.trigger(true);CHECK(panel.take()==na::Verb::fire_pm_flight);
    // Op8 keeps the same targetless five-byte intent; each fixed recipe
    // and direction has its own verb. Old op7 cannot encode any new fields.
    CHECK(na::negotiated_caps(na::extended_caps,true,true,true,true,true,true,true)==na::flight_caps);
    CHECK(na::negotiated_caps(na::extended_caps,true,true,true,true,true,true,true,true)==na::extended_caps);
    const na::Request extra_sub{ack,na::Verb::subscribe_extended,0};CHECK(!na::wire::encode(extra_sub).empty());
    auto extra=flight_before;extra.capabilities=na::extended_caps;extra.extended={true,{1,2,0,1}};extra.extended_mask=15;
    CHECK(na::valid(extra));
    // Bounded preferred retry before legacy fallback; a cached idle is
    // disposable only before the first actual action, never any receipt.
    CHECK(na::subscription_candidate(0)==na::Verb::subscribe_extended&&na::subscription_candidate(1)==na::Verb::subscribe_extended&&
          na::subscription_candidate(2)==na::Verb::subscribe_extended&&na::subscription_candidate(3)==na::Verb::subscribe_flight&&
          na::subscription_candidate(9)==na::Verb::subscribe_pickup&&na::subscription_candidate(10)==na::Verb::subscribe);
    auto legacy_idle=extra;legacy_idle.status=na::Status::idle;legacy_idle.capabilities=na::flight_caps;legacy_idle.extended={};legacy_idle.extended_mask=0;
    auto extended_idle=extra;extended_idle.status=na::Status::idle;
    CHECK(na::cached_idle_disposable(0,extended_idle)&&!na::cached_idle_disposable(1,extended_idle)&&!na::cached_idle_disposable(0,na::Outcome{na::Status::stale}));
    na::Receipt prior_idle{ack,0,legacy_idle,true,true,true,true,true};
    na::Receipt upper_idle{ack,0,extended_idle,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(prior_idle,upper_idle)&&!na::upgrades_extended_idle(upper_idle,prior_idle)&&!na::upgrades_extended_idle(upper_idle,upper_idle));
    // Known exact read-only inventory is an idle snapshot even with zero
    // mutation capabilities. Only newer same-owner/dialect readback replaces
    // it, never an old/reordered receipt or a successor role.
    auto readonly=upper_idle;readonly.value.capabilities=0;readonly.value.extended_mask=0;
    const auto ro_bytes=na::wire::encode(readonly);CHECK(!ro_bytes.empty()&&na::wire::receipt(ro_bytes.data(),ro_bytes.size()));
    auto updated=readonly;++updated.ack.sequence;++updated.ack.solved.step;
    CHECK(na::fresh_same_idle(readonly,updated)&&!na::fresh_same_idle(updated,readonly)&&!na::fresh_same_idle(readonly,readonly));
    ++updated.ack.solved.role;CHECK(!na::fresh_same_idle(readonly,updated));
    auto invalid_upgrade=upper_idle;--invalid_upgrade.ack.sequence;CHECK(!na::upgrades_extended_idle(prior_idle,invalid_upgrade));
    invalid_upgrade=upper_idle;++invalid_upgrade.ack.scope.identity.birth;CHECK(!na::upgrades_extended_idle(prior_idle,invalid_upgrade));
    auto filled=extended_idle;filled.medkits=0;filled.bandages=0;filled.extended.counts={63,0,0,0};filled.weapon={true,true,true,8,1};
    CHECK(!na::valid(filled)); // 63 supplies plus PM and one actual box exceed 64 units
    filled.extended.counts[0]=62;CHECK(na::valid(filled)&&!na::extended_available(na::Verb::pickup_antirad,filled)&&na::extended_available(na::Verb::drop_antirad,filled));
    auto overflow_drop=filled;overflow_drop.status=na::Status::applied;overflow_drop.native_extended_code=na::extended_code(na::Verb::drop_antirad);
    overflow_drop.native_extended_before=63;CHECK(!na::valid(overflow_drop)); // impossible pre-drop total
    filled.extended.counts[0]=1;filled.weapon.reserve=65;CHECK(!na::valid(filled));
    for(unsigned index=0;index<4;++index)for(bool drop:{true,false}){
        const auto verb=na::extended_action(index,drop);
        CHECK(na::extended_verb(verb)&&na::world_verb(verb)&&na::extended_index(verb)==index&&na::extended_drop(verb)==drop&&na::extended_from_code(na::extended_code(verb))==verb);
        CHECK(na::capability(verb)==(drop?na::drop_extended_cap:na::pickup_extended_cap));
        const na::Request request{ack,verb,94};const auto wire=na::wire::encode(request);
        CHECK(wire.size()==na::wire::header+5&&na::wire::request(wire.data(),wire.size())->verb==verb);
    }
    const na::Request take_food{ack,na::Verb::pickup_sausage,95};CHECK(na::extended_available(take_food.verb,extra));
    auto actual_extra=extra;actual_extra.status=na::Status::applied;actual_extra.extended.counts[2]=1;
    actual_extra.native_extended_code=na::extended_code(take_food.verb);actual_extra.native_extended_before=0;
    const na::Receipt extra_receipt{ack,95,actual_extra,true,true,true,true,true,true};
    const auto extra_wire=na::wire::encode(extra_receipt);CHECK(extra_wire.size()==na::wire::receipt_size(true,true,true,true,true,true)&&extra_wire[3]==8);
    const auto decoded_extra=na::wire::receipt(extra_wire.data(),extra_wire.size());CHECK(decoded_extra&&na::extended_receipt_follows(take_food,*decoded_extra,extra));
    auto wrong_extra=extra_receipt;wrong_extra.extended=false;CHECK(na::wire::encode(wrong_extra).empty());
    wrong_extra=extra_receipt;wrong_extra.value.native_extended_before=1;CHECK(!na::extended_receipt_follows(take_food,wrong_extra,extra));
    wrong_extra=extra_receipt;wrong_extra.value.native_extended_code=na::extended_code(na::Verb::pickup_bread);CHECK(!na::extended_receipt_follows(take_food,wrong_extra,extra));
    wrong_extra=extra_receipt;wrong_extra.value.native_extended_code=0;CHECK(!na::extended_receipt_follows(take_food,wrong_extra,extra));
    wrong_extra=extra_receipt;++wrong_extra.ordinal;CHECK(!na::extended_receipt_follows(take_food,wrong_extra,extra));
    auto invalid_extra=extra;invalid_extra.extended_mask=16;CHECK(!na::valid(invalid_extra));
    invalid_extra=extra;invalid_extra.extended.known=false;CHECK(!na::valid(invalid_extra));
    auto unavailable=extra;unavailable.extended_mask=1;CHECK(!na::extended_available(take_food.verb,unavailable));
    CHECK(!na::extended_available(na::Verb::drop_sausage,extra)); // zero known actual count cannot drop
    auto drop_food=extra;drop_food.status=na::Status::applied;drop_food.extended.counts[1]=1;drop_food.native_extended_code=na::extended_code(na::Verb::drop_bread);drop_food.native_extended_before=2;
    CHECK(na::matches_verb(na::Verb::drop_bread,drop_food)&&!na::matches_verb(na::Verb::drop_antirad,drop_food)&&!na::matches_verb(na::Verb::drop_medkit,drop_food));
    panel.clear();panel.focus(true);panel.update(flight_before,true);panel.extended_key(true,true);CHECK(!panel.take());
    panel.update(extra,true);panel.extended_key(true,true);CHECK(!panel.take()); // old held key never replays after negotiation
    panel.extended_key(true,false);panel.extended_key(true,true);CHECK(panel.take()==na::Verb::drop_antirad);
    panel.cycle_extended(true);CHECK(panel.selected_extended()==1);
    panel.cycle_extended(true);CHECK(panel.selected_extended()==1);
    panel.extended_key(true,true);CHECK(!panel.take()); // selection change does not replay held Z
    panel.extended_key(true,false);panel.extended_key(true,true);CHECK(panel.take()==na::Verb::drop_bread);
    panel.extended_key(false,true);CHECK(panel.take()==na::Verb::pickup_bread); // distinct L physical edge
    panel.focus(false);panel.focus(true);panel.update(extra,true);panel.extended_key(false,true);CHECK(!panel.take());
    panel.extended_key(false,false);panel.extended_key(false,true);CHECK(panel.take()==na::Verb::pickup_bread);
    // Op9 has a separate capability domain: no old 16-bit direction
    // cap grants consumption, no new fields can appear in an old receipt.
    CHECK(na::consumption_candidate(0)==na::Verb::subscribe_consumption&&na::consumption_candidate(2)==na::Verb::subscribe_consumption&&
          na::consumption_candidate(3)==na::Verb::subscribe_extended&&na::consumption_candidate(13)==na::Verb::subscribe);
    const auto metabolic=managed_metabolism::capture(.25f,.125f,.5f,.75f);CHECK(metabolic);
    auto consume_before=extended_idle;consume_before.metabolism=metabolic;consume_before.metabolic_health=900;consume_before.consume_mask=2;
    CHECK(na::valid(consume_before)&&na::action_available(na::Verb::consume_bread,consume_before));
    CHECK(!na::capability(na::Verb::consume_bread)&&!na::action_available(na::Verb::consume_bread,extended_idle)&&
          !na::action_available(na::Verb::consume_antirad,consume_before));
    na::Receipt consume_idle{ack,0,consume_before,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(upper_idle,consume_idle)&&!na::upgrades_extended_idle(consume_idle,upper_idle));
    auto old_consume=consume_idle;old_consume.consumption=false;CHECK(na::wire::encode(old_consume).empty());
    const na::Request consume_request{ack,na::Verb::consume_bread,96};const auto consume_wire=na::wire::encode(consume_request);
    CHECK(consume_wire.size()==na::wire::header+5&&na::wire::request(consume_wire.data(),consume_wire.size())->verb==consume_request.verb);
    auto consumed=consume_before;consumed.status=na::Status::applied;consumed.extended.counts[1]=1;consumed.native_consumed_code=na::consume_code(consume_request.verb);
    consumed.native_consumed_before=2;consumed.metabolism=managed_metabolism::capture(.75f,.125f,.6f,.75f);consumed.metabolic_health=950;
    const na::Receipt consumed_receipt{ack,96,consumed,true,true,true,true,true,true,true};
    const auto consumed_bytes=na::wire::encode(consumed_receipt);CHECK(consumed_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true)&&consumed_bytes[3]==9);
    const auto decoded_consumed=na::wire::receipt(consumed_bytes.data(),consumed_bytes.size());
    CHECK(decoded_consumed&&decoded_consumed->value.metabolism==consumed.metabolism&&na::consumption_receipt_follows(consume_request,*decoded_consumed,consume_before));
    auto wrong_consumed=consumed_receipt;wrong_consumed.value.native_consumed_before=1;CHECK(!na::consumption_receipt_follows(consume_request,wrong_consumed,consume_before));
    wrong_consumed=consumed_receipt;wrong_consumed.value.native_consumed_code=na::consume_code(na::Verb::consume_tin);CHECK(!na::consumption_receipt_follows(consume_request,wrong_consumed,consume_before));
    wrong_consumed=consumed_receipt;wrong_consumed.value.metabolism.reset();CHECK(!na::valid(wrong_consumed));
    wrong_consumed=consumed_receipt;wrong_consumed.value.metabolism->radiation_bits=0x7fc00000;CHECK(!na::valid(wrong_consumed));
    wrong_consumed=consumed_receipt;++wrong_consumed.ordinal;CHECK(!na::consumption_receipt_follows(consume_request,wrong_consumed,consume_before));
    panel.clear();panel.focus(true);panel.update(extended_idle,true);panel.consume_key(true);CHECK(!panel.take());
    panel.update(consume_before,true);panel.cycle_extended(true);CHECK(panel.selected_extended()==1);
    panel.consume_key(true);CHECK(!panel.take()); // older held O cannot replay after op9 negotiation
    panel.consume_key(false);panel.consume_key(true);CHECK(panel.take()==na::Verb::consume_bread);
    panel.cycle_extended(false);panel.cycle_extended(true);panel.consume_key(true);CHECK(!panel.take());
    // Op10 is only genuine passive jacket pickup, not an equip operation.
    // Op11 independently negotiates fixed actual ordinary box recipes.
    CHECK(na::gear_box_candidate(0)==na::Verb::subscribe_expanded_boxes&&na::gear_box_candidate(2)==na::Verb::subscribe_expanded_boxes&&
          na::gear_box_candidate(3)==na::Verb::subscribe_gear&&na::gear_box_candidate(5)==na::Verb::subscribe_gear&&
          na::gear_box_candidate(6)==na::Verb::subscribe_consumption&&na::gear_box_candidate(na::gear_box_last_attempt)==na::Verb::subscribe);
    auto jacket_ready=consume_before;jacket_ready.jacket_known=true;jacket_ready.jacket_pickup_available=true;
    CHECK(na::valid(jacket_ready)&&na::action_available(na::Verb::pickup_jacket,jacket_ready)&&!na::action_available(na::Verb::pickup_jacket,consume_before));
    CHECK(!na::capability(na::Verb::pickup_jacket)&&na::world_verb(na::Verb::pickup_jacket));
    na::Receipt gear_idle{ack,0,jacket_ready,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(consume_idle,gear_idle)&&!na::upgrades_extended_idle(gear_idle,consume_idle));
    CHECK(na::gear_box_upgrade_candidate(gear_idle,7)==na::Verb::subscribe_expanded_boxes);
    const na::Request jacket_intent{ack,na::Verb::pickup_jacket,97};
    const auto jacket_request_bytes=na::wire::encode(jacket_intent);
    CHECK(jacket_request_bytes.size()==na::wire::header+5&&na::wire::request(jacket_request_bytes.data(),jacket_request_bytes.size())->verb==jacket_intent.verb);
    auto jacket_applied=jacket_ready;jacket_applied.status=na::Status::applied;jacket_applied.jacket_carried=true;
    jacket_applied.jacket_pickup_available=false;jacket_applied.native_jacket_pickup=true;
    const na::Receipt jacket_reply{ack,97,jacket_applied,true,true,true,true,true,true,true,true};
    const auto jacket_bytes=na::wire::encode(jacket_reply);
    CHECK(jacket_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true)&&jacket_bytes[3]==10);
    const auto jacket_decoded=na::wire::receipt(jacket_bytes.data(),jacket_bytes.size());
    CHECK(jacket_decoded&&na::jacket_receipt_follows(jacket_intent,*jacket_decoded,jacket_ready)&&!na::action_available(na::Verb::pickup_jacket,jacket_applied));
    auto wrong_jacket=jacket_reply;wrong_jacket.value.jacket_carried=false;CHECK(!na::valid(wrong_jacket));
    wrong_jacket=jacket_reply;wrong_jacket.value.native_jacket_pickup=false;CHECK(!na::jacket_receipt_follows(jacket_intent,wrong_jacket,jacket_ready));
    wrong_jacket=jacket_reply;wrong_jacket.gear=false;CHECK(na::wire::encode(wrong_jacket).empty());
    wrong_jacket=jacket_reply;++wrong_jacket.ack.scope.identity.birth;CHECK(!na::jacket_receipt_follows(jacket_intent,wrong_jacket,jacket_ready));
    auto invalid_jacket_bytes=jacket_bytes;invalid_jacket_bytes.back()|=16;CHECK(!na::wire::receipt(invalid_jacket_bytes.data(),invalid_jacket_bytes.size()));
    auto bag_full=extended_idle;bag_full.medkits=0;bag_full.bandages=0;bag_full.extended.counts={62,0,0,0};bag_full.weapon={true,true,true,8,1};
    bag_full.jacket_known=true;bag_full.jacket_carried=true;CHECK(!na::valid(bag_full)); // include actual jacket in 64 physical units
    --bag_full.extended.counts[0];CHECK(na::valid(bag_full)&&!na::extended_available(na::Verb::pickup_antirad,bag_full));
    auto box_ready=jacket_ready;box_ready.box_mask=5;
    const na::Receipt box_idle{ack,0,box_ready,true,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(gear_idle,box_idle)&&!na::upgrades_extended_idle(box_idle,gear_idle));
    CHECK(!na::action_available(na::Verb::take_box_antirad,jacket_ready)&&na::action_available(na::Verb::take_box_antirad,box_ready)&&
          na::action_available(na::Verb::take_box_sausage,box_ready)&&!na::action_available(na::Verb::take_box_bread,box_ready));
    for(unsigned n=0;n<4;++n){const auto verb=na::expanded_box_action(n);CHECK(na::expanded_box_index(verb)==n&&na::world_verb(verb)&&
        na::expanded_box_from_code(na::expanded_box_code(verb))==verb&&!na::capability(verb));}
    const na::Request box_intent{ack,na::Verb::take_box_sausage,98};
    auto box_applied=box_ready;box_applied.status=na::Status::applied;box_applied.extended.counts[2]=1;
    box_applied.native_box_code=na::expanded_box_code(box_intent.verb);box_applied.native_box_before=0;
    const na::Receipt box_reply{ack,98,box_applied,true,true,true,true,true,true,true,true,true};
    const auto box_bytes=na::wire::encode(box_reply);CHECK(box_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true,true)&&box_bytes[3]==11);
    const auto box_decoded=na::wire::receipt(box_bytes.data(),box_bytes.size());CHECK(box_decoded&&na::expanded_box_receipt_follows(box_intent,*box_decoded,box_ready));
    auto wrong_box=box_reply;wrong_box.value.native_box_before=1;CHECK(!na::expanded_box_receipt_follows(box_intent,wrong_box,box_ready));
    wrong_box=box_reply;wrong_box.value.native_box_code=na::expanded_box_code(na::Verb::take_box_bread);CHECK(!na::expanded_box_receipt_follows(box_intent,wrong_box,box_ready));
    wrong_box=box_reply;wrong_box.expanded_boxes=false;CHECK(na::wire::encode(wrong_box).empty());
    wrong_box=box_reply;wrong_box.value.native_extended_code=na::extended_code(na::Verb::pickup_sausage);CHECK(!na::valid(wrong_box));
    wrong_box=box_reply;++wrong_box.ordinal;CHECK(!na::expanded_box_receipt_follows(box_intent,wrong_box,box_ready));
    CHECK(!na::matches_verb(na::Verb::pickup_sausage,box_applied));
    panel.clear();panel.focus(true);panel.update(consume_before,true);panel.jacket_key(true);CHECK(!panel.take());
    panel.update(jacket_ready,true);panel.jacket_key(true);CHECK(!panel.take()); // older held 0 never replays on op10
    panel.jacket_key(false);panel.jacket_key(true);CHECK(panel.take()==na::Verb::pickup_jacket);
    panel.sent(na::Verb::pickup_jacket);panel.update(jacket_applied,true);panel.jacket_key(true);CHECK(!panel.take());
    panel.clear();panel.focus(true);panel.update(consume_before,true);panel.expanded_box_key(true);CHECK(!panel.take());
    // Select using only box capabilities to prove C/Q do not reuse the old
    // ground or consumption flags/keys. Holding Q across selection is not a request.
    auto box_only=box_ready;box_only.capabilities=na::weapon_caps;box_only.extended_mask=0;box_only.consume_mask=0;
    panel.update(box_only,true);panel.expanded_box_key(true);CHECK(!panel.take()); // older held Q never replays on op11
    panel.expanded_box_key(false);panel.expanded_box_key(true);CHECK(panel.take()==na::Verb::take_box_antirad);
    panel.cycle_extended(true);CHECK(panel.selected_extended()==2);panel.expanded_box_key(true);CHECK(!panel.take());
    panel.expanded_box_key(false);panel.expanded_box_key(true);CHECK(panel.take()==na::Verb::take_box_sausage);
    // An actual Q release while the journal owns focus clears only the
    // old physical edge. Reopening gameplay needs a new press, not two.
    panel.focus(false);panel.expanded_box_key(false);CHECK(!panel.take());
    panel.focus(true);panel.update(box_only,true);CHECK(!panel.take());
    panel.expanded_box_key(true);CHECK(panel.take()==na::Verb::take_box_sausage);

    panel.extended_key(false,true);CHECK(!panel.take()); // L is not Q
    panel.focus(false);panel.focus(true);panel.update(box_only,true);panel.expanded_box_key(true);CHECK(!panel.take());
    panel.expanded_box_key(false);panel.expanded_box_key(true);CHECK(panel.take()==na::Verb::take_box_sausage);
    CHECK(na::wire::encode(consumed_receipt)==consumed_bytes); // op9 old exact byte layout unchanged
    // Independent op12 exact passive jacket promotion. No legacy pickup,
    // box or equip bit can grant a drop, and old op11 cannot carry proof.
    CHECK(na::jacket_drop_candidate(0)==na::Verb::subscribe_jacket_drop&&na::jacket_drop_candidate(2)==na::Verb::subscribe_jacket_drop&&
          na::jacket_drop_candidate(3)==na::Verb::subscribe_expanded_boxes&&na::jacket_drop_candidate(na::jacket_drop_last_attempt)==na::Verb::subscribe);
    CHECK(na::jacket_drop_upgrade_candidate(box_idle,4)==na::Verb::subscribe_jacket_drop);
    auto drop_ready_new=jacket_applied;drop_ready_new.status=na::Status::idle;drop_ready_new.native_jacket_pickup=false;drop_ready_new.jacket_drop_available=true;
    CHECK(na::valid(drop_ready_new)&&na::action_available(na::Verb::drop_jacket,drop_ready_new)&&!na::action_available(na::Verb::drop_jacket,jacket_applied));
    CHECK(!na::capability(na::Verb::drop_jacket)&&na::world_verb(na::Verb::drop_jacket)&&!na::jacket_verb(na::Verb::drop_jacket));
    const na::Receipt drop_idle{ack,0,drop_ready_new,true,true,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(box_idle,drop_idle)&&!na::upgrades_extended_idle(drop_idle,box_idle));
    const na::Request jacket_drop_intent{ack,na::Verb::drop_jacket,99};const auto drop_intent_bytes=na::wire::encode(jacket_drop_intent);
    CHECK(drop_intent_bytes.size()==na::wire::header+5&&na::wire::request(drop_intent_bytes.data(),drop_intent_bytes.size())->verb==jacket_drop_intent.verb);
    auto drop_applied_new=drop_ready_new;drop_applied_new.status=na::Status::applied;drop_applied_new.jacket_carried=false;drop_applied_new.native_jacket_drop=true;drop_applied_new.jacket_drop_available=false;
    const na::Receipt jacket_drop_reply{ack,99,drop_applied_new,true,true,true,true,true,true,true,true,true,true};
    const auto jacket_drop_bytes=na::wire::encode(jacket_drop_reply);
    CHECK(jacket_drop_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true,true,true)&&jacket_drop_bytes[3]==12);
    const auto native_drop_decoded=na::wire::receipt(jacket_drop_bytes.data(),jacket_drop_bytes.size());
    CHECK(native_drop_decoded&&na::jacket_drop_receipt_follows(jacket_drop_intent,*native_drop_decoded,drop_ready_new)&&!na::action_available(na::Verb::drop_jacket,drop_applied_new));
    auto bad_jacket_drop=jacket_drop_reply;bad_jacket_drop.jacket_drop=false;CHECK(na::wire::encode(bad_jacket_drop).empty());
    bad_jacket_drop=jacket_drop_reply;bad_jacket_drop.value.native_jacket_drop=false;CHECK(!na::jacket_drop_receipt_follows(jacket_drop_intent,bad_jacket_drop,drop_ready_new));
    bad_jacket_drop=jacket_drop_reply;bad_jacket_drop.value.jacket_carried=true;CHECK(!na::valid(bad_jacket_drop));
    bad_jacket_drop=jacket_drop_reply;++bad_jacket_drop.ack.scope.identity.birth;CHECK(!na::jacket_drop_receipt_follows(jacket_drop_intent,bad_jacket_drop,drop_ready_new));
    bad_jacket_drop=jacket_drop_reply;++bad_jacket_drop.ordinal;CHECK(!na::jacket_drop_receipt_follows(jacket_drop_intent,bad_jacket_drop,drop_ready_new));
    CHECK(!na::matches_verb(na::Verb::pickup_jacket,drop_applied_new)&&!na::matches_verb(na::Verb::take_box_antirad,drop_applied_new));
    auto full_after=bag_full;full_after.jacket_carried=false;full_after.status=na::Status::applied;full_after.native_jacket_drop=true;
    ++full_after.extended.counts[0];CHECK(!na::valid(full_after)); // impossible pre-promotion total 65
    auto malformed_drop=jacket_drop_bytes;malformed_drop.back()|=4;CHECK(!na::wire::receipt(malformed_drop.data(),malformed_drop.size()));
    CHECK(na::wire::encode(box_reply)==box_bytes); // exact older op11 bytes
    panel.clear();panel.focus(true);panel.update(jacket_applied,true);panel.jacket_drop_key(true);CHECK(!panel.take());
    panel.update(drop_ready_new,true);panel.jacket_drop_key(true);CHECK(!panel.take()); // older held 9 cannot replay on op12
    panel.jacket_drop_key(false);panel.jacket_drop_key(true);CHECK(panel.take()==na::Verb::drop_jacket);
    panel.jacket_key(true);CHECK(!panel.take()); // 0 is not 9, already carrying
    panel.focus(false);panel.focus(true);panel.update(drop_ready_new,true);panel.jacket_drop_key(true);CHECK(!panel.take());
    panel.jacket_drop_key(false);panel.jacket_drop_key(true);CHECK(panel.take()==na::Verb::drop_jacket);
    panel.sent(na::Verb::drop_jacket);panel.update(drop_applied_new,true);panel.jacket_drop_key(true);CHECK(!panel.take());
    // OP13 is a passive detector credit, not an equipped/working detector.
    CHECK(na::echo_candidate(0)==na::Verb::subscribe_echo&&na::echo_candidate(2)==na::Verb::subscribe_echo&&
          na::echo_candidate(3)==na::Verb::subscribe_jacket_drop&&na::echo_candidate(na::echo_last_attempt)==na::Verb::subscribe);
    CHECK(na::echo_upgrade_candidate(drop_idle,3)==na::Verb::subscribe_echo);
    auto echo_ready=drop_ready_new;echo_ready.echo_known=true;echo_ready.echo_pickup_available=true;
    CHECK(na::valid(echo_ready)&&na::action_available(na::Verb::pickup_echo,echo_ready)&&!na::action_available(na::Verb::pickup_echo,drop_ready_new));
    CHECK(!na::capability(na::Verb::pickup_echo)&&na::world_verb(na::Verb::pickup_echo));
    const na::Receipt echo_idle{ack,0,echo_ready,true,true,true,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(drop_idle,echo_idle)&&!na::upgrades_extended_idle(echo_idle,drop_idle));
    const na::Request echo_intent{ack,na::Verb::pickup_echo,100};
    const auto echo_intent_bytes=na::wire::encode(echo_intent);
    CHECK(echo_intent_bytes.size()==na::wire::header+5&&na::wire::request(echo_intent_bytes.data(),echo_intent_bytes.size())->verb==echo_intent.verb);
    auto echo_applied=echo_ready;echo_applied.status=na::Status::applied;echo_applied.echo_carried=true;
    echo_applied.echo_pickup_available=false;echo_applied.native_echo_pickup=true;
    const na::Receipt echo_reply{ack,100,echo_applied,true,true,true,true,true,true,true,true,true,true,true};
    const auto echo_bytes=na::wire::encode(echo_reply);
    CHECK(echo_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true,true,true,true)&&echo_bytes[3]==13);
    const auto echo_decoded=na::wire::receipt(echo_bytes.data(),echo_bytes.size());
    CHECK(echo_decoded&&na::echo_receipt_follows(echo_intent,*echo_decoded,echo_ready)&&!na::action_available(na::Verb::pickup_echo,echo_applied));
    auto bad_echo=echo_reply;bad_echo.echo=false;CHECK(na::wire::encode(bad_echo).empty());
    bad_echo=echo_reply;bad_echo.value.echo_carried=false;CHECK(!na::valid(bad_echo));
    bad_echo=echo_reply;bad_echo.value.native_echo_pickup=false;CHECK(!na::echo_receipt_follows(echo_intent,bad_echo,echo_ready));
    bad_echo=echo_reply;bad_echo.value.native_jacket_pickup=true;CHECK(!na::valid(bad_echo)); // distinct native receipt
    bad_echo=echo_reply;++bad_echo.ack.scope.identity.birth;CHECK(!na::echo_receipt_follows(echo_intent,bad_echo,echo_ready));
    bad_echo=echo_reply;++bad_echo.ordinal;CHECK(!na::echo_receipt_follows(echo_intent,bad_echo,echo_ready));
    auto malformed_echo=echo_bytes;malformed_echo.back()|=16;CHECK(!na::wire::receipt(malformed_echo.data(),malformed_echo.size()));
    auto full_echo=bag_full;full_echo.echo_known=true;full_echo.echo_carried=true;
    CHECK(!na::valid(full_echo)); // passive Echo is another real physical unit
    --full_echo.extended.counts[0];CHECK(na::valid(full_echo)&&na::extended_units(full_echo)==personal::capacity);
    CHECK(na::wire::encode(jacket_drop_reply)==jacket_drop_bytes); // exact older op12 bytes
    panel.clear();panel.focus(true);panel.update(drop_ready_new,true);panel.echo_key(true);CHECK(!panel.take());
    panel.update(echo_ready,true);panel.echo_key(true);CHECK(!panel.take()); // older held ] cannot replay
    panel.echo_key(false);panel.echo_key(true);CHECK(panel.take()==na::Verb::pickup_echo);
    panel.echo_key(false);panel.update({},false);panel.echo_key(true);CHECK(!panel.take()); // action disarmed while dialogue is open
    panel.update(echo_ready,true);panel.echo_key(true);CHECK(!panel.take()); // ending dialogue cannot submit held key
    panel.echo_key(false);panel.echo_key(true);CHECK(panel.take()==na::Verb::pickup_echo);
    panel.sent(na::Verb::pickup_echo);panel.update(echo_applied,true);panel.echo_key(true);CHECK(!panel.take());
    // OP14 distinct passive detector promotion; no previous pickup
    // affordance can grant a drop. The historical pre-state is carried.
    CHECK(na::echo_drop_candidate(0)==na::Verb::subscribe_echo_drop&&na::echo_drop_candidate(2)==na::Verb::subscribe_echo_drop&&
          na::echo_drop_candidate(3)==na::Verb::subscribe_echo&&na::echo_drop_candidate(na::echo_drop_last_attempt)==na::Verb::subscribe);
    CHECK(na::echo_drop_upgrade_candidate(echo_idle,3)==na::Verb::subscribe_echo_drop);
    auto echo_drop_ready=echo_applied;echo_drop_ready.status=na::Status::idle;
    echo_drop_ready.native_echo_pickup=false;echo_drop_ready.echo_drop_available=true;
    CHECK(na::valid(echo_drop_ready)&&na::action_available(na::Verb::drop_echo,echo_drop_ready)&&!na::action_available(na::Verb::drop_echo,echo_applied));
    CHECK(!na::capability(na::Verb::drop_echo)&&na::world_verb(na::Verb::drop_echo)&&!na::echo_verb(na::Verb::drop_echo));
    const na::Receipt echo_drop_idle{ack,0,echo_drop_ready,true,true,true,true,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(echo_idle,echo_drop_idle)&&!na::upgrades_extended_idle(echo_drop_idle,echo_idle));
    const na::Request echo_drop_intent{ack,na::Verb::drop_echo,101};const auto echo_drop_intent_bytes=na::wire::encode(echo_drop_intent);
    CHECK(echo_drop_intent_bytes.size()==na::wire::header+5&&na::wire::request(echo_drop_intent_bytes.data(),echo_drop_intent_bytes.size())->verb==echo_drop_intent.verb);
    auto echo_dropped=echo_drop_ready;echo_dropped.status=na::Status::applied;echo_dropped.echo_carried=false;
    echo_dropped.echo_drop_available=false;echo_dropped.native_echo_drop=true;
    const na::Receipt echo_drop_reply{ack,101,echo_dropped,true,true,true,true,true,true,true,true,true,true,true,true};
    const auto echo_drop_bytes=na::wire::encode(echo_drop_reply);
    CHECK(echo_drop_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true,true,true,true,true)&&echo_drop_bytes[3]==14);
    const auto echo_drop_decoded=na::wire::receipt(echo_drop_bytes.data(),echo_drop_bytes.size());
    CHECK(echo_drop_decoded&&na::echo_drop_receipt_follows(echo_drop_intent,*echo_drop_decoded,echo_drop_ready)&&!na::action_available(na::Verb::drop_echo,echo_dropped));
    auto bad_echo_drop=echo_drop_reply;bad_echo_drop.echo_drop=false;CHECK(na::wire::encode(bad_echo_drop).empty());
    bad_echo_drop=echo_drop_reply;bad_echo_drop.value.echo_carried=true;CHECK(!na::valid(bad_echo_drop));
    bad_echo_drop=echo_drop_reply;bad_echo_drop.value.native_echo_drop=false;CHECK(!na::echo_drop_receipt_follows(echo_drop_intent,bad_echo_drop,echo_drop_ready));
    bad_echo_drop=echo_drop_reply;bad_echo_drop.value.native_echo_pickup=true;CHECK(!na::valid(bad_echo_drop));
    bad_echo_drop=echo_drop_reply;++bad_echo_drop.ack.scope.identity.birth;CHECK(!na::echo_drop_receipt_follows(echo_drop_intent,bad_echo_drop,echo_drop_ready));
    bad_echo_drop=echo_drop_reply;++bad_echo_drop.ordinal;CHECK(!na::echo_drop_receipt_follows(echo_drop_intent,bad_echo_drop,echo_drop_ready));
    CHECK(!na::echo_drop_receipt_follows(echo_drop_intent,echo_drop_reply,echo_ready)); // pre-state absent
    auto full_echo_after=full_echo;full_echo_after.status=na::Status::applied;full_echo_after.echo_carried=false;full_echo_after.native_echo_drop=true;
    ++full_echo_after.extended.counts[0];CHECK(!na::valid(full_echo_after)); // impossible pre-promotion total 65
    auto malformed_echo_drop=echo_drop_bytes;malformed_echo_drop.back()|=4;CHECK(!na::wire::receipt(malformed_echo_drop.data(),malformed_echo_drop.size()));
    CHECK(na::wire::encode(echo_reply)==echo_bytes); // exact older op13 bytes
    panel.clear();panel.focus(true);panel.update(echo_applied,true);panel.echo_drop_key(true);CHECK(!panel.take());
    panel.update(echo_drop_ready,true);panel.echo_drop_key(true);CHECK(!panel.take()); // older held [ cannot replay
    panel.echo_drop_key(false);panel.echo_drop_key(true);CHECK(panel.take()==na::Verb::drop_echo);
    panel.echo_key(true);CHECK(!panel.take()); // ] is independent, already carrying
    panel.echo_drop_key(false);panel.update({},false);panel.echo_drop_key(true);CHECK(!panel.take());
    panel.update(echo_drop_ready,true);panel.echo_drop_key(true);CHECK(!panel.take());
    panel.echo_drop_key(false);panel.echo_drop_key(true);CHECK(panel.take()==na::Verb::drop_echo);
    panel.sent(na::Verb::drop_echo);panel.update(echo_dropped,true);panel.echo_drop_key(true);CHECK(!panel.take());
    // OP15 keeps actual working detector custody distinct from its pickup
    // and ground promotion. No PM hand can coexist with the native slot.
    CHECK(na::echo_active_candidate(0)==na::Verb::subscribe_echo_active&&na::echo_active_candidate(3)==na::Verb::subscribe_echo_drop&&
          na::echo_active_candidate(na::echo_active_last_attempt)==na::Verb::subscribe);
    auto active_ready=echo_drop_ready;active_ready.weapon.hand=false;active_ready.echo_activation_available=true;
    CHECK(na::valid(active_ready)&&na::action_available(na::Verb::activate_echo,active_ready)&&!na::action_available(na::Verb::activate_echo,echo_drop_ready));
    const na::Receipt active_idle{ack,0,active_ready,true,true,true,true,true,true,true,true,true,true,true,true,true};
    CHECK(na::upgrades_extended_idle(echo_drop_idle,active_idle)&&!na::upgrades_extended_idle(active_idle,echo_drop_idle));
    const na::Request activate{ack,na::Verb::activate_echo,102};auto active_after=active_ready;
    active_after.status=na::Status::applied;active_after.echo_active=true;active_after.echo_drop_available=false;active_after.native_echo_activate=true;
    CHECK(na::extended_units(active_after)==na::extended_units(active_ready));
    const na::Receipt active_receipt{ack,102,active_after,true,true,true,true,true,true,true,true,true,true,true,true,true};
    const auto echo_active_bytes=na::wire::encode(active_receipt);
    CHECK(echo_active_bytes.size()==na::wire::receipt_size(true,true,true,true,true,true,true,true,true,true,true,true,true)&&echo_active_bytes[3]==15);
    const auto active_decoded=na::wire::receipt(echo_active_bytes.data(),echo_active_bytes.size());
    CHECK(active_decoded&&na::echo_active_receipt_follows(activate,*active_decoded,active_ready));
    CHECK(!na::echo_drop_available(na::Verb::drop_echo,active_after)&&!na::weapon_available(na::Verb::equip_pm,active_after));
    CHECK(!na::echo_active_available(na::Verb::activate_echo,active_after)&&na::echo_active_available(na::Verb::deactivate_echo,active_after));
    auto bad_active=active_receipt;bad_active.echo_active=false;CHECK(!na::valid(bad_active));
    bad_active=active_receipt;bad_active.value.weapon.hand=true;CHECK(!na::valid(bad_active));
    bad_active=active_receipt;bad_active.value.echo_carried=false;CHECK(!na::valid(bad_active));
    bad_active=active_receipt;bad_active.value.native_echo_deactivate=true;CHECK(!na::valid(bad_active));
    bad_active=active_receipt;bad_active.value.native_echo_activate=false;CHECK(!na::echo_active_receipt_follows(activate,bad_active,active_ready));
    bad_active=active_receipt;++bad_active.ack.scope.identity.birth;CHECK(!na::echo_active_receipt_follows(activate,bad_active,active_ready));
    auto malformed_active=echo_active_bytes;malformed_active.back()|=16;CHECK(!na::wire::receipt(malformed_active.data(),malformed_active.size()));
    const na::Request deactivate{ack,na::Verb::deactivate_echo,103};auto inactive=active_after;
    inactive.echo_active=false;inactive.native_echo_activate=false;inactive.native_echo_deactivate=true;inactive.echo_drop_available=true;
    const na::Receipt inactive_receipt{ack,103,inactive,true,true,true,true,true,true,true,true,true,true,true,true,true};
    CHECK(na::echo_active_receipt_follows(deactivate,inactive_receipt,active_after)&&!na::echo_active_receipt_follows(deactivate,inactive_receipt,active_ready));
    CHECK(na::wire::encode(echo_drop_reply)==echo_drop_bytes); // exact older op14 bytes unchanged
    panel.clear();panel.focus(true);panel.update(echo_drop_ready,true);panel.echo_active_key(true);CHECK(!panel.take());
    panel.update(active_ready,true);panel.echo_active_key(true);CHECK(!panel.take()); // earlier held backslash cannot replay
    panel.echo_active_key(false);panel.echo_active_key(true);CHECK(panel.take()==na::Verb::activate_echo);
    panel.sent(na::Verb::activate_echo);panel.update(active_after,true);panel.echo_active_key(true);CHECK(!panel.take());
    panel.echo_active_key(false);panel.echo_active_key(true);CHECK(panel.take()==na::Verb::deactivate_echo);
    // OP16 is one passive pristine original Medusa artefact custody receipt,
    // separate from Echo/armor/drop/box and from any belt or effect action.
    CHECK(na::medusa_candidate(0)==na::Verb::subscribe_medusa&&na::medusa_candidate(3)==na::Verb::subscribe_echo_active&&
          na::medusa_candidate(na::medusa_last_attempt)==na::Verb::subscribe);
    CHECK(na::medusa_upgrade_candidate(active_idle,2)==na::Verb::subscribe_medusa);
    auto medusa_ready=active_ready;medusa_ready.medusa_known=true;medusa_ready.medusa_pickup_available=true;
    CHECK(na::valid(medusa_ready)&&na::action_available(na::Verb::pickup_medusa,medusa_ready)&&!na::action_available(na::Verb::pickup_medusa,active_ready));
    CHECK(!na::capability(na::Verb::pickup_medusa)&&na::world_verb(na::Verb::pickup_medusa));
    auto medusa_idle=active_idle;medusa_idle.medusa=true;medusa_idle.value=medusa_ready;
    CHECK(na::upgrades_extended_idle(active_idle,medusa_idle)&&!na::upgrades_extended_idle(medusa_idle,active_idle));
    const na::Request medusa_request{ack,na::Verb::pickup_medusa,104};
    const auto medusa_intent=na::wire::encode(medusa_request);CHECK(medusa_intent.size()==na::wire::header+5&&na::wire::request(medusa_intent.data(),medusa_intent.size())->verb==medusa_request.verb);
    auto medusa_reply=medusa_idle;medusa_reply.ordinal=104;medusa_reply.value.status=na::Status::applied;
    medusa_reply.value.medusa_carried=true;medusa_reply.value.medusa_pickup_available=false;medusa_reply.value.native_medusa_pickup=true;
    const auto medusa_bytes=na::wire::encode(medusa_reply);CHECK(medusa_bytes.size()==echo_active_bytes.size()+1&&medusa_bytes[3]==16);
    const auto medusa_decoded=na::wire::receipt(medusa_bytes.data(),medusa_bytes.size());
    CHECK(medusa_decoded&&na::medusa_receipt_follows(medusa_request,*medusa_decoded,medusa_ready)&&!na::action_available(na::Verb::pickup_medusa,medusa_reply.value));
    CHECK(na::extended_units(medusa_reply.value)==na::extended_units(medusa_ready)+1);
    auto bad_medusa=medusa_reply;bad_medusa.medusa=false;CHECK(!na::valid(bad_medusa));
    bad_medusa=medusa_reply;bad_medusa.value.medusa_known=false;CHECK(!na::valid(bad_medusa));
    bad_medusa=medusa_reply;bad_medusa.value.medusa_carried=false;CHECK(!na::valid(bad_medusa));
    bad_medusa=medusa_reply;bad_medusa.value.native_medusa_pickup=false;CHECK(!na::medusa_receipt_follows(medusa_request,bad_medusa,medusa_ready));
    bad_medusa=medusa_reply;bad_medusa.value.native_echo_deactivate=true;CHECK(!na::valid(bad_medusa));
    bad_medusa=medusa_reply;++bad_medusa.ack.scope.identity.birth;CHECK(!na::medusa_receipt_follows(medusa_request,bad_medusa,medusa_ready));
    bad_medusa=medusa_reply;++bad_medusa.ordinal;CHECK(!na::medusa_receipt_follows(medusa_request,bad_medusa,medusa_ready));
    auto malformed_medusa=medusa_bytes;malformed_medusa.back()|=16;CHECK(!na::wire::receipt(malformed_medusa.data(),malformed_medusa.size()));
    auto full_medusa=bag_full;full_medusa.echo_known=true;full_medusa.medusa_known=full_medusa.medusa_carried=true;CHECK(!na::valid(full_medusa));
    CHECK(na::wire::encode(active_receipt)==echo_active_bytes); // exact older OP15 bytes
    panel.clear();panel.focus(true);panel.update(active_ready,true);panel.medusa_key(true);CHECK(!panel.take());
    panel.update(medusa_ready,true);panel.medusa_key(true);CHECK(!panel.take()); // earlier held semicolon cannot replay
    panel.medusa_key(false);panel.medusa_key(true);CHECK(panel.take()==na::Verb::pickup_medusa);
    panel.medusa_key(false);panel.update({},false);panel.medusa_key(true);CHECK(!panel.take());
    panel.update(medusa_ready,true);panel.medusa_key(true);CHECK(!panel.take());
    panel.medusa_key(false);panel.medusa_key(true);CHECK(panel.take()==na::Verb::pickup_medusa);
    panel.sent(na::Verb::pickup_medusa);panel.update(medusa_reply.value,true);panel.medusa_key(true);CHECK(!panel.take());
    // OP17 negotiates the real jacket slot without changing any OP16 bytes.
    CHECK(na::jacket_active_candidate(0)==na::Verb::subscribe_jacket_active&&na::jacket_active_candidate(3)==na::Verb::subscribe_medusa);
    auto armor17_jacket_idle=medusa_idle;armor17_jacket_idle.jacket_active=true;
    auto& armor17_ready=armor17_jacket_idle.value;armor17_ready.weapon.hand=false;armor17_ready.echo_active=false;armor17_ready.echo_activation_available=false;
    armor17_ready.jacket_known=armor17_ready.jacket_carried=armor17_ready.jacket_activation_available=true;armor17_ready.jacket_pickup_available=false;
    armor17_ready.jacket_drop_available=false;armor17_ready.capabilities=0;armor17_ready.extended_mask=armor17_ready.consume_mask=armor17_ready.box_mask=0;
    CHECK(na::upgrades_extended_idle(medusa_idle,armor17_jacket_idle)&&na::jacket_active_available(na::Verb::activate_jacket,armor17_ready));
    const auto armor17_jacket_before=armor17_ready;
    const na::Request armor17_jacket_on{ack,na::Verb::activate_jacket,105};
    auto armor17_jacket_reply=armor17_jacket_idle;armor17_jacket_reply.ordinal=105;auto& armor17_worn=armor17_jacket_reply.value;armor17_worn.status=na::Status::applied;
    armor17_worn.jacket_active=armor17_worn.native_jacket_activate=true;armor17_worn.medusa_pickup_available=armor17_worn.echo_pickup_available=armor17_worn.echo_drop_available=false;
    const auto armor17_jacket_bytes=na::wire::encode(armor17_jacket_reply);
    CHECK(armor17_jacket_bytes.size()==medusa_bytes.size()+1&&armor17_jacket_bytes[3]==17);
    const auto armor17_jacket_decoded=na::wire::receipt(armor17_jacket_bytes.data(),armor17_jacket_bytes.size());
    CHECK(armor17_jacket_decoded&&na::jacket_active_receipt_follows(armor17_jacket_on,*armor17_jacket_decoded,armor17_jacket_before)&&na::jacket_active_available(na::Verb::deactivate_jacket,armor17_worn));
    CHECK(!na::jacket_active_available(na::Verb::activate_jacket,armor17_worn)&&!na::action_available(na::Verb::equip_pm,armor17_worn));
    auto worn_pm_ready=armor17_worn;worn_pm_ready.native_jacket_activate=false;worn_pm_ready.status=na::Status::idle;
    worn_pm_ready.weapon={true,true,false,3,7};worn_pm_ready.capabilities=na::equip_pm_cap;
    auto worn_pm_held=worn_pm_ready;worn_pm_held.status=na::Status::applied;worn_pm_held.weapon.hand=true;
    worn_pm_held.capabilities=na::holster_pm_cap;worn_pm_held.jacket_activation_available=false;
    CHECK(na::valid(worn_pm_ready)&&na::valid(worn_pm_held)&&na::weapon_follows(na::Verb::equip_pm,worn_pm_ready,worn_pm_held));
    CHECK(!na::jacket_active_available(na::Verb::deactivate_jacket,worn_pm_held)&&!na::action_available(na::Verb::fire_pm,worn_pm_held));
    auto worn_pm_again=worn_pm_ready;worn_pm_again.status=na::Status::applied;
    CHECK(na::weapon_follows(na::Verb::holster_pm,worn_pm_held,worn_pm_again));
    auto worn_pm_receipt=armor17_jacket_reply;worn_pm_receipt.value=worn_pm_held;
    const auto worn_pm_wire=na::wire::encode(worn_pm_receipt);CHECK(!worn_pm_wire.empty()&&na::wire::receipt(worn_pm_wire.data(),worn_pm_wire.size())->value.weapon.hand);
    {
        namespace hud=remote_native_held_hud;
        // Exact OH physical wear and same OI selected owner state, not just
        // a worn flag. The historical novice has no typed outfit extension.
        na::Outcome idle=worn_pm_held;idle.status=na::Status::idle;
        idle.weapon.reserves=na::reserve_counts(idle.weapon);idle.weapon.reserves_known=true;
        const personal::Item legacy_pm{1,personal::Kind::pm,1,1000,3};
        const personal::Item legacy_novice{3,personal::Kind::jacket,1,1000,0};
        const auto pm=remote_native_bag::observed_gear_row(legacy_pm,1.f,1.f);
        const auto novice=remote_native_bag::observed_gear_row(legacy_novice,1.f,1.f);
        CHECK(pm&&novice);
        remote_native_bag::Image bag;bag.hand=1;bag.outfit=3;
        bag.rows={*pm,{2,personal::Kind::ammo9x18,7,1000,0},*novice};
        CHECK(remote_native_bag::valid(bag));
        const auto a=hud::project(idle,&bag);CHECK(a&&a->arms==hud::Arms::novice);
        bag.rows.back().native_outfit=personal::OutfitSection::sunrise;
        const auto b=hud::project(idle,&bag);CHECK(b&&b->arms==hud::Arms::sunrise);
        CHECK(!hud::project(idle,nullptr));
        auto wrong=bag;wrong.rows[0].rounds=2;CHECK(!hud::project(idle,&wrong));
        wrong=bag;wrong.outfit=0;CHECK(!hud::project(idle,&wrong));
        wrong=bag;wrong.hand=0;CHECK(!hud::project(idle,&wrong));
        wrong=bag;wrong.rows.back().condition_bits.reset();CHECK(!hud::project(idle,&wrong));
        wrong=bag;wrong.rows.push_back(*novice);wrong.rows.back().id=4;CHECK(!hud::project(idle,&wrong));
        auto applied=idle;applied.status=na::Status::applied;CHECK(!hud::project(applied,&bag));
        auto unworn=idle;unworn.jacket_active=false;
        const auto c=hud::project(unworn,nullptr);CHECK(c&&c->arms==hud::Arms::unarmored);
        // A genuine applied receipt can select a finite stock pose. An
        // idle subscription, speculative debit, duplicate/foreign owner or
        // old selected item must never animate a new action.
        namespace ri=remote_native_inventory;
        const auto now=hud::Clock::now();
        auto before=unworn;before.capabilities=na::reload_pm_cap;
        auto after=before;after.status=na::Status::applied;after.weapon.rounds=8;
        after.weapon.reserve=2;after.weapon.reserves[0]=2;after.capabilities=na::flight_pm_cap;
        const na::Request reload{ack,na::Verb::reload_pm,201};
        const auto reload_receipt=ri::receipt(ack,201,after);
        const auto recharge=hud::action_receipt(reload,reload_receipt,before,now);
        CHECK(recharge&&recharge->kind==hud::ActionKind::reload&&recharge->before.rounds==3);
        CHECK(hud::current(*recharge,ack,after.weapon,now)&&hud::same_action(*recharge,*recharge));
        const auto finite=hud::project(after,nullptr,&*recharge);
        CHECK(finite&&finite->action&&finite->action->ordinal==201);
        CHECK(!hud::project(after,nullptr));
        auto stale=after;stale.weapon.rounds=7;
        CHECK(!hud::current(*recharge,ack,stale.weapon,now)&&!hud::project(stale,nullptr,&*recharge));
        CHECK(!hud::current(*recharge,ack,after.weapon,now+hud::action_window));
        auto foreign=ack;++foreign.scope.identity.birth;
        CHECK(!hud::current(*recharge,foreign,after.weapon,now));
        CHECK(!hud::action_receipt(reload,ri::receipt(ack,201,stale),before,now));
        auto no_effect=after;no_effect.status=na::Status::denied;
        CHECK(!hud::action_receipt(reload,ri::receipt(ack,201,no_effect),before,now));
        CHECK(!hud::action_receipt({ack,na::Verb::subscribe,0},ri::receipt(ack,0,unworn),before,now));
        before=after;before.status=na::Status::idle;
        auto discharged=before;discharged.status=na::Status::applied;--discharged.weapon.rounds;
        discharged.native_discharge=421;discharged.native_discharge_flight=true;
        const na::Request shot{ack,na::Verb::fire_pm_flight,202};
        const auto fire=hud::action_receipt(shot,ri::receipt(ack,202,discharged),before,now);
        CHECK(fire&&fire->kind==hud::ActionKind::discharge&&!hud::same_action(*fire,*recharge));
        discharged.native_discharge_flight=false;
        CHECK(hud::action_receipt(shot,ri::receipt(ack,202,discharged),before,now));
        discharged.native_discharge=0;
        CHECK(!hud::action_receipt(shot,ri::receipt(ack,202,discharged),before,now));
        // Original hands walking is distinct from physical drift.
        namespace ns=native_solved_body;
        ns::Sample motion;motion.body.health=750;motion.grounded=true;motion.moving=true;
        CHECK(hud::motion_current(motion)&&!hud::has_native_motion(motion)&&hud::moving(motion));
        motion.hud_motion=ns::HudMotion::idle;
        CHECK(hud::has_native_motion(motion)&&hud::motion_current(motion)&&!hud::moving(motion));
        motion.hud_motion=ns::HudMotion::sprint;
        CHECK(hud::sprinting(motion)&&hud::motion_current(motion));
        motion.grounded=false;motion.jumping=true;
        CHECK(!hud::sprinting(motion)&&!hud::motion_current(motion));
        motion.hud_motion=ns::HudMotion::moving;
        CHECK(hud::motion_current(motion)&&hud::moving(motion)&&!hud::sprinting(motion));
        motion.hud_motion=ns::HudMotion::unknown;
        CHECK(!hud::motion_current(motion)); // old unknown airborne remains fenced
        motion.hud_motion=ns::HudMotion::idle;motion.body.health=0;
        CHECK(!hud::motion_current(motion));
    }
    auto armor17_bad_jacket=armor17_jacket_reply;armor17_bad_jacket.jacket_active=false;CHECK(!na::valid(armor17_bad_jacket));
    armor17_bad_jacket=armor17_jacket_reply;armor17_bad_jacket.value.jacket_carried=false;CHECK(!na::valid(armor17_bad_jacket));
    armor17_bad_jacket=armor17_jacket_reply;armor17_bad_jacket.value.native_jacket_deactivate=true;CHECK(!na::valid(armor17_bad_jacket));
    // A worn jacket no longer forbids medicine. The capability is a
    // prospective action on the resulting loadout, not a second mutation.
    auto armor17_treatment=armor17_jacket_reply;armor17_treatment.value.capabilities=na::use_medkit_cap;
    CHECK(na::valid(armor17_treatment)&&na::jacket_active_receipt_follows(armor17_jacket_on,armor17_treatment,armor17_jacket_before));
    // Cargo drops remain disallowed while the jacket is active. Reject
    // the whole advertisement even when a supported bit is also present.
    armor17_bad_jacket=armor17_treatment;armor17_bad_jacket.value.capabilities|=na::drop_medkit_cap;
    CHECK(!na::valid(armor17_bad_jacket)&&na::wire::encode(armor17_bad_jacket).empty());
    armor17_bad_jacket=armor17_jacket_reply;++armor17_bad_jacket.ack.scope.identity.birth;CHECK(!na::jacket_active_receipt_follows(armor17_jacket_on,armor17_bad_jacket,armor17_jacket_before));
    const na::Request armor17_jacket_off{ack,na::Verb::deactivate_jacket,106};auto armor17_jacket_removed=armor17_jacket_reply;armor17_jacket_removed.ordinal=106;
    armor17_jacket_removed.value.jacket_active=armor17_jacket_removed.value.native_jacket_activate=false;armor17_jacket_removed.value.native_jacket_deactivate=true;
    CHECK(na::jacket_active_receipt_follows(armor17_jacket_off,armor17_jacket_removed,armor17_worn)&&!na::jacket_active_receipt_follows(armor17_jacket_off,armor17_jacket_removed,armor17_jacket_before));
    auto armor17_corrupt_jacket=armor17_jacket_bytes;armor17_corrupt_jacket.back()|=16;CHECK(!na::wire::receipt(armor17_corrupt_jacket.data(),armor17_corrupt_jacket.size()));
    CHECK(na::wire::encode(medusa_reply)==medusa_bytes);
    panel.clear();panel.focus(true);panel.update(armor17_jacket_before,true);panel.jacket_active_key(true);CHECK(panel.take()==na::Verb::activate_jacket);
    panel.sent(na::Verb::activate_jacket);panel.update(armor17_worn,true);panel.jacket_active_key(true);CHECK(!panel.take());
    panel.jacket_active_key(false);panel.jacket_active_key(true);CHECK(panel.take()==na::Verb::deactivate_jacket);
    // OP18 carries actual generic supported weapon identity, not a second
    // legacy PM or client-selected section. Old full OP17 remains canonical.
    namespace nw=native_weapon;namespace rb=remote_native_bag;
    auto generic_receipt=armor17_jacket_idle;generic_receipt.value.weapon={true,true,false,11,8,nw::Section::fort,12};
    const auto generic_bytes=na::wire::encode(generic_receipt);CHECK(generic_bytes.size()==na::wire::encode(armor17_jacket_idle).size()+3&&generic_bytes[3]==18);
    const auto generic_read=na::wire::receipt(generic_bytes.data(),generic_bytes.size());
    CHECK(generic_read&&generic_read->value.weapon.section==nw::Section::fort&&generic_read->value.weapon.capacity==12&&generic_read->value.weapon.rounds==11);
    auto bad_generic=generic_bytes;bad_generic.back()=8;CHECK(!na::wire::receipt(bad_generic.data(),bad_generic.size()));
    CHECK(!na::wire::receipt(generic_bytes.data(),generic_bytes.size()-1));
    auto pickup_ready=generic_receipt;pickup_ready.value.weapon={true,false,false,0,8};pickup_ready.value.weapon_pickup_available=true;
    pickup_ready.value=*remote_native_inventory::project(pickup_ready.value);
    CHECK(na::action_available(na::Verb::pickup_weapon,pickup_ready.value));
    auto ready_bytes=na::wire::encode(pickup_ready);CHECK(!ready_bytes.empty()&&ready_bytes[3]==19);
    CHECK(na::wire::receipt(ready_bytes.data(),ready_bytes.size())->value.weapon_pickup_available);
    auto pickup_done=generic_receipt;pickup_done.ordinal=107;pickup_done.value.status=na::Status::applied;pickup_done.value.native_weapon_pickup=true;
    pickup_done.value=*remote_native_inventory::project(pickup_done.value);
    const auto acquired=na::wire::encode(pickup_done);CHECK(!acquired.empty()&&acquired[3]==19);
    const auto acquired_read=na::wire::receipt(acquired.data(),acquired.size());CHECK(acquired_read&&acquired_read->value.native_weapon_pickup);
    CHECK(remote_native_inventory::follows({ack,na::Verb::pickup_weapon,107},*acquired_read,pickup_ready.value));
    auto fake_pickup=pickup_done;fake_pickup.value.weapon.reserve++;
    CHECK(!remote_native_inventory::follows({ack,na::Verb::pickup_weapon,107},fake_pickup,pickup_ready.value));
    fake_pickup=pickup_done;fake_pickup.value.native_weapon_pickup=false;CHECK(!remote_native_inventory::follows({ack,na::Verb::pickup_weapon,107},fake_pickup,pickup_ready.value));
    auto invalid_flags=acquired;invalid_flags.back()=4;CHECK(!na::wire::receipt(invalid_flags.data(),invalid_flags.size()));
    // OV27 distinguishes a contained item from the old loose-ground
    // pickup. Older packets and reserved flags are unchanged.
    auto box_weapon_before=pickup_ready;
    box_weapon_before.value.box_weapon_available=true;box_weapon_before.value.box_weapon_section=nw::Section::fort;
    const auto box_weapon_ready_bytes=na::wire::encode(box_weapon_before);
    CHECK(!box_weapon_ready_bytes.empty()&&box_weapon_ready_bytes[3]==27&&box_weapon_ready_bytes.back()==1);
    const auto box_weapon_ready_read=na::wire::receipt(box_weapon_ready_bytes.data(),box_weapon_ready_bytes.size());
    CHECK(box_weapon_ready_read&&remote_native_inventory::source_ready(box_weapon_ready_read->value)&&
          remote_native_inventory::available(na::Verb::take_box_weapon,box_weapon_ready_read->value));
    const na::Request box_weapon_request{ack,na::Verb::take_box_weapon,107};
    const auto box_weapon_request_bytes=na::wire::encode(box_weapon_request);
    CHECK(na::wire::request(box_weapon_request_bytes.data(),box_weapon_request_bytes.size()));
    auto box_weapon_after=pickup_done;
    box_weapon_after.value.native_box_code=na::box_weapon_code;box_weapon_after.value.native_box_weapon_section=nw::Section::fort;
    const auto box_weapon_bytes=na::wire::encode(box_weapon_after);
    CHECK(!box_weapon_bytes.empty()&&box_weapon_bytes[3]==27);
    const auto box_weapon_read=na::wire::receipt(box_weapon_bytes.data(),box_weapon_bytes.size());
    CHECK(box_weapon_read&&remote_native_inventory::follows(box_weapon_request,*box_weapon_read,box_weapon_before.value));
    CHECK(!na::matches_verb(na::Verb::pickup_weapon,box_weapon_after.value)&&
          !remote_native_inventory::follows(box_weapon_request,pickup_done,box_weapon_before.value));
    auto wrong_box_weapon=box_weapon_after;wrong_box_weapon.value.native_box_weapon_section=nw::Section::pm;
    CHECK(!remote_native_inventory::follows(box_weapon_request,wrong_box_weapon,box_weapon_before.value));
    auto forged_box_weapon=box_weapon_after;forged_box_weapon.value.native_box_code=na::box_ammo_code;
    CHECK(na::wire::encode(forged_box_weapon).empty());
    auto empty_box27=box_weapon_ready_bytes;empty_box27.back()=0;CHECK(!na::wire::receipt(empty_box27.data(),empty_box27.size()));
    empty_box27.back()=4;CHECK(!na::wire::receipt(empty_box27.data(),empty_box27.size()));
    CHECK(!na::wire::receipt(box_weapon_bytes.data(),box_weapon_bytes.size()-1));
    panel.clear();panel.focus(true);panel.update(box_weapon_before.value,true);CHECK(panel.open_box());
    panel.box_choose(9,true);CHECK(panel.take()==na::Verb::take_box_weapon);
    panel.update(box_weapon_before.value,true);panel.box_choose(9,true);CHECK(!panel.take());panel.close_box();
    // Existing armed starter acquires a second genuine carried sidearm,
    // while the actual original hand and ammo remain unchanged. The later
    // targetless cycle changes only the owner-selected native slot summary.
    auto pickup_armed_receipt=pickup_ready;pickup_armed_receipt.value.weapon={true,true,true,3,8};pickup_armed_receipt.value.jacket_activation_available=false;
    auto bank=pickup_armed_receipt;bank.ordinal=108;bank.value.status=na::Status::applied;bank.value.weapon.owned=2;bank.value.weapon.selected=1;
    bank.value.native_weapon_pickup=true;bank.value.weapon_cycle_available=true;
    const auto bank_bytes=na::wire::encode(bank);CHECK(!bank_bytes.empty()&&bank_bytes[3]==20);
    const auto bank_read=na::wire::receipt(bank_bytes.data(),bank_bytes.size());CHECK(bank_read&&bank_read->value.weapon.selected==1&&bank_read->value.weapon.owned==2);
    CHECK(remote_native_inventory::follows({ack,na::Verb::pickup_weapon,108},*bank_read,pickup_armed_receipt.value));
    auto cycle_before=bank.value;cycle_before.native_weapon_pickup=false;cycle_before.status=na::Status::idle;
    auto cycled=bank;cycled.ordinal=109;cycled.value.native_weapon_pickup=false;cycled.value.native_weapon_cycle=true;
    cycled.value.weapon={true,true,true,11,8,nw::Section::fort,12,2,7};
    const auto cycle_bytes=na::wire::encode(cycled);CHECK(!cycle_bytes.empty()&&cycle_bytes[3]==20);
    const auto cycle_read=na::wire::receipt(cycle_bytes.data(),cycle_bytes.size());CHECK(cycle_read&&remote_native_inventory::follows({ack,na::Verb::cycle_weapon,109},*cycle_read,cycle_before));
    auto false_cycle=cycled;false_cycle.value.weapon.selected=1;CHECK(!remote_native_inventory::follows({ack,na::Verb::cycle_weapon,109},false_cycle,cycle_before));
    auto over_bank=bank;over_bank.value.weapon.owned=nw::max_private_sidearms+1;CHECK(!na::valid(over_bank));
    for(const auto& spec:nw::private_specs){
        auto original=generic_receipt;original.value.weapon={true,true,false,std::uint8_t(spec.capacity-1),8,spec.section,spec.capacity};
        CHECK(na::valid(original));const auto native_bytes=na::wire::encode(original);
        CHECK(!native_bytes.empty()&&na::wire::receipt(native_bytes.data(),native_bytes.size())->value.weapon.section==spec.section);
        if(spec.ammo!=nw::Ammo::fmj9x18)CHECK(!na::weapon_available(na::Verb::reload_pm,original.value));
    }
    CHECK(na::wire::encode(armor17_jacket_reply)==armor17_jacket_bytes);
    personal::State held_generic;held_generic.money=1;held_generic.hand=1;
    personal::Item gear{1,personal::Kind::weapon,1,1000,11};gear.native_weapon=nw::Record{nw::Section::fort,nw::Family::pistol,nw::Slot::sidearm,nw::Ammo::fmj9x18,12,0,0,false};
    CHECK(personal::exact_pm_condition(gear,1.f));held_generic.items.push_back(gear);const auto image=rb::project(held_generic,2.f);CHECK(image);
    rb::Frame snapshot{rb::Op::snapshot,{45,72,3,8},1,2,1,ack,3,0,*image};snapshot.tag.fill(1);
    const auto bag_bytes=rb::wire::encode(snapshot);CHECK(!bag_bytes.empty()&&bag_bytes[2]==2);
    const auto bag_read=rb::wire::decode(bag_bytes.data(),bag_bytes.size());CHECK(bag_read&&bag_read->image&&*bag_read->image==*image);
    auto corrupt_bag=bag_bytes;corrupt_bag[2]=1;CHECK(!rb::wire::decode(corrupt_bag.data(),corrupt_bag.size()));
    {
        // Old private jacket/PM rows can be restored without exact saved
        // bits. The observed edition must still prove both native operands.
        const personal::Item novice{51,personal::Kind::jacket,1,1000,0};
        const auto novice_read=rb::observed_gear_row(novice,1.f,1.f);
        CHECK(novice_read&&novice_read->condition_bits&&!novice.condition_bits&&!novice_read->native_outfit);
        CHECK(!rb::observed_gear_row(novice,1.f,.99f)&&!rb::observed_gear_row(novice,.9999f,.9999f));
        CHECK(rb::matches_captured_rows({*novice_read},{novice})&&!rb::matches_captured_rows({novice},{novice}));
        auto forged_novice=*novice_read;CHECK(personal::exact_jacket_condition(forged_novice,.9999f));
        CHECK(forged_novice.condition==novice.condition&&!rb::matches_captured_rows({forged_novice},{novice}));
        forged_novice=*novice_read;++forged_novice.id;CHECK(!rb::matches_captured_rows({forged_novice},{novice}));
        const personal::Item old_pm{52,personal::Kind::pm,1,625,3};
        const auto old_pm_wear=personal::condition_float(old_pm);CHECK(old_pm_wear);
        const auto pm_read=rb::observed_gear_row(old_pm,*old_pm_wear,*old_pm_wear);CHECK(pm_read&&pm_read->condition_bits);
        CHECK(rb::matches_captured_rows({*novice_read,*pm_read},{novice,old_pm}));
        CHECK(!rb::matches_captured_rows({*novice_read},{novice,old_pm}));
        auto changed_pm=*pm_read;++changed_pm.rounds;CHECK(!rb::matches_captured_rows({changed_pm},{old_pm}));
        CHECK(!rb::matches_captured_rows({old_pm},{*pm_read}));
        auto legacy_owner=personal::managed_starter();legacy_owner.items.push_back(novice);
        CHECK(!rb::project(legacy_owner,1.f)); // unobserved values never go on OH
        auto projected_owner=legacy_owner;projected_owner.items.back()=*novice_read;
        CHECK(rb::project(projected_owner,1.f)&&!legacy_owner.items.back().condition_bits);
        namespace rg=remote_native_gift;
        const rg::Target guest_target{2,11,12},host_target{1,0,0};
        auto gift_view=rb::project(projected_owner,1.f);CHECK(gift_view);
        CHECK(rg::selectable_for(*gift_view,novice.id,guest_target)&&rg::selectable_for(*gift_view,novice.id,host_target));
        gift_view->outfit=novice.id;CHECK(!rg::selectable_for(*gift_view,novice.id,guest_target)&&!rg::selectable_for(*gift_view,novice.id,host_target));
        gift_view->outfit=0;gift_view->rows.back().native_outfit=personal::OutfitSection::sunrise;
        CHECK(personal::exact_jacket_condition(gift_view->rows.back(),.713f));
        CHECK(rg::selectable_for(*gift_view,novice.id,guest_target)&&rg::selectable_for(*gift_view,novice.id,host_target));
        CHECK(rg::public_gear_row(novice)&&rg::public_gear_row(gift_view->rows.back()));
        gift_view->rows.back().condition_bits.reset();CHECK(!rg::public_gear_row(gift_view->rows.back())&&!rg::selectable(*gift_view,novice.id));
        {
            auto state=personal::managed_starter();
            personal::Item echo{63,personal::Kind::echo,1,1000,0};state.items.push_back(echo);
            auto view=rb::project(state,2.f);CHECK(view&&rg::public_gear_row(echo)&&rg::selectable_for(*view,echo.id,host_target));
            view->detector=echo.id;CHECK(!rg::selectable_for(*view,echo.id,host_target));
            view->detector=0;view->rows.back().kind=personal::Kind::medusa;
            CHECK(!rg::public_gear_row(view->rows.back())&&rg::selectable_for(*view,echo.id,guest_target)&&!rg::selectable_for(*view,echo.id,host_target));
            echo.condition=999;CHECK(!rg::public_gear_row(echo));
        }
        // Exact OP/OH selection of inactive native equipment. Whole
        // original reserve boxes also have the host's public credit lane.
        for(const auto& spec:nw::private_specs){
            auto state=personal::managed_starter();
            personal::Item row{63,personal::Kind::weapon,1,1000,1};
            row.native_weapon=nw::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,std::uint8_t(spec.mode_count-1),false};
            CHECK(personal::exact_pm_condition(row,.8f));state.items.push_back(row);
            auto view=rb::project(state,2.f);CHECK(view&&rg::selectable_for(*view,row.id,guest_target)&&rg::selectable_for(*view,row.id,host_target));
            auto received=row;received.id=1;CHECK(rg::matches_public_carrier(row,received));
            received.rounds=0;CHECK(!rg::matches_public_carrier(row,received));received=row;
            CHECK(personal::exact_pm_condition(received,.81f)&&!rg::matches_public_carrier(row,received));
            view->hand=row.id;CHECK(!rg::selectable_for(*view,row.id,guest_target)&&!rg::selectable_for(*view,row.id,host_target));
            view->hand=0;
            if(spec.mode_count>1){
                view->rows.back().native_weapon->fire_mode=0;
                CHECK(rg::selectable_for(*view,row.id,guest_target)&&!rg::selectable_for(*view,row.id,host_target));
                view->rows.back().native_weapon->fire_mode=std::uint8_t(spec.mode_count-1);
            }
            view->rows.back().native_weapon->addons=1;CHECK(!rg::selectable_for(*view,row.id,guest_target)&&!rg::selectable_for(*view,row.id,host_target));
            view->rows.back().native_weapon->addons=0;view->rows.back().condition_bits.reset();CHECK(!rg::selectable_for(*view,row.id,guest_target));
        }
        for(const auto ammo:nw::private_cartridges){
            auto state=personal::managed_starter();
            personal::Item row{63,personal::Kind::ammo,7,1000,0};row.native_ammo=ammo;state.items.push_back(row);
            auto view=rb::project(state,2.f);CHECK(view&&rg::selectable_for(*view,row.id,guest_target)&&rg::selectable_for(*view,row.id,host_target));
            auto received=row;received.id=1;CHECK(rg::matches_public_ammo(row,received));
            received.count=8;CHECK(!rg::matches_public_ammo(row,received));
            received.count=7;received.condition=900;CHECK(!rg::matches_public_ammo(row,received));
            view->rows.back().count=0;CHECK(!rg::selectable_for(*view,row.id,guest_target)&&!rg::selectable_for(*view,row.id,host_target));
        }
        {
            auto state=personal::managed_armed_starter();
            CHECK(personal::exact_pm_condition(state.items.front(),1.f));
            const auto view=rb::project(state,2.f);CHECK(view);
            CHECK(rg::selectable_for(*view,1,guest_target)&&rg::selectable_for(*view,2,guest_target));
            CHECK(rg::selectable_for(*view,1,host_target)&&rg::selectable_for(*view,2,host_target));
            auto public_pm=view->rows[0];public_pm.kind=personal::Kind::weapon;
            public_pm.native_weapon=nw::Record{nw::Section::pm,nw::Family::pistol,nw::Slot::sidearm,nw::Ammo::fmj9x18,8,0,0,false};
            CHECK(rg::matches_public_carrier(view->rows[0],public_pm));
            const auto& legacy=view->rows[1];auto public_box=legacy;
            public_box.kind=personal::Kind::ammo;public_box.native_ammo=nw::Ammo::fmj9x18;public_box.id=17;
            CHECK(rg::matches_public_ammo(legacy,public_box));
            public_box.native_ammo=nw::Ammo::fmj9x19;CHECK(!rg::matches_public_ammo(legacy,public_box));
        }

    }
    auto sunrise_bag=snapshot;
    personal::Item sunrise_item{50,personal::Kind::jacket,1,1000,0};
    sunrise_item.native_outfit=personal::OutfitSection::sunrise;
    CHECK(personal::exact_jacket_condition(sunrise_item,1.f));
    sunrise_bag.image->rows.push_back(sunrise_item);
    const auto outfit_bytes=rb::wire::encode(sunrise_bag);
    CHECK(!outfit_bytes.empty()&&outfit_bytes[2]==3);
    const auto outfit_read=rb::wire::decode(outfit_bytes.data(),outfit_bytes.size());
    CHECK(outfit_read&&outfit_read->image&&*outfit_read->image==*sunrise_bag.image);
    auto wrong_outfit=sunrise_bag;wrong_outfit.image->rows.back().native_outfit=personal::OutfitSection(2);
    CHECK(rb::wire::encode(wrong_outfit).empty());

    auto belted_bag=sunrise_bag;belted_bag.image->outfit=50;
    belted_bag.image->rows.push_back({53,personal::Kind::medusa,1,1000,0});belted_bag.image->belt=53;
    const auto oh5=rb::wire::encode(belted_bag);CHECK(!oh5.empty()&&oh5[2]==5);
    const auto read_oh5=rb::wire::decode(oh5.data(),oh5.size());CHECK(read_oh5&&read_oh5->image&&*read_oh5->image==*belted_bag.image);
    for(std::size_t n=0;n<oh5.size();++n)CHECK(!rb::wire::decode(oh5.data(),n));
    auto fake_belt=belted_bag;fake_belt.image->belt=50;CHECK(rb::wire::encode(fake_belt).empty());
    fake_belt=belted_bag;fake_belt.image->outfit=0;CHECK(rb::wire::encode(fake_belt).empty());
    auto belted_fifth=rb::Image(*belted_bag.image);personal::Item fifth_box{54,personal::Kind::ammo,13,1000,0};fifth_box.native_ammo=nw::Ammo::ss190_556;
    belted_fifth.rows.push_back(fifth_box);auto belted_fifth_frame=belted_bag;belted_fifth_frame.image=belted_fifth;
    const auto oh5_fifth=rb::wire::encode(belted_fifth_frame);CHECK(oh5_fifth[2]==5&&rb::wire::decode(oh5_fifth.data(),oh5_fifth.size())->image==belted_fifth_frame.image);
    auto with_sixth=belted_fifth_frame;personal::Item sixth_box{55,personal::Kind::ammo,6,1000,0};sixth_box.native_ammo=nw::Ammo::h1_762;
    with_sixth.image->rows.push_back(sixth_box);const auto oh5_sixth=rb::wire::encode(with_sixth);
    CHECK(oh5_sixth[2]==5&&rb::wire::decode(oh5_sixth.data(),oh5_sixth.size())->image==with_sixth.image);
    CHECK(rb::wire::encode(belted_bag)==oh5);
    CHECK(rb::wire::encode(sunrise_bag)==outfit_bytes);

    auto ammo_bag=sunrise_bag;personal::Item original_ammo{51,personal::Kind::ammo,15,1000,0};original_ammo.native_ammo=nw::Ammo::fmj9x19;
    ammo_bag.image->rows.push_back(original_ammo);
    const auto oh4=rb::wire::encode(ammo_bag);CHECK(!oh4.empty()&&oh4[2]==4);
    const auto oh4_read=rb::wire::decode(oh4.data(),oh4.size());CHECK(oh4_read&&oh4_read->image&&*oh4_read->image==*ammo_bag.image);
    for(std::size_t n=0;n<oh4.size();++n)CHECK(!rb::wire::decode(oh4.data(),n));
    auto duplicate_box=ammo_bag;original_ammo.id=52;duplicate_box.image->rows.push_back(original_ammo);CHECK(rb::wire::encode(duplicate_box).empty());
    auto ammo_before=cycle_before;ammo_before.weapon.reserves_known=true;ammo_before.weapon.reserves={8,0,0};ammo_before.ammo_pickup_available=true;
    auto ammo_reply=remote_native_inventory::receipt(ack,110,ammo_before);ammo_reply.value.status=na::Status::applied;
    ammo_reply.value.weapon.reserves[1]=15;ammo_reply.value.native_ammo_pickup=nw::Ammo::fmj9x19;ammo_reply.value.native_ammo_count=15;
    const auto ov21=na::wire::encode(ammo_reply);CHECK(!ov21.empty()&&ov21[3]==21);
    const auto ov21_read=na::wire::receipt(ov21.data(),ov21.size());CHECK(ov21_read&&remote_native_inventory::follows({ack,na::Verb::pickup_ammo,110},*ov21_read,ammo_before));
    auto box_ammo_before=ammo_before;box_ammo_before.box_ammo_available=true;box_ammo_before.box_ammo_type=nw::Ammo::fmj9x19;box_ammo_before.box_ammo_count=15;
    const auto box_ammo_hello=na::wire::encode(remote_native_inventory::receipt(ack,0,box_ammo_before));
    CHECK(!box_ammo_hello.empty()&&box_ammo_hello[3]==27&&box_ammo_hello.back()==2);
    auto box_ammo_reply=ammo_reply;box_ammo_reply.value.native_box_code=na::box_ammo_code;
    const auto box_ammo_bytes=na::wire::encode(box_ammo_reply);CHECK(!box_ammo_bytes.empty()&&box_ammo_bytes[3]==27);
    const auto box_ammo_read=na::wire::receipt(box_ammo_bytes.data(),box_ammo_bytes.size());
    const na::Request box_ammo_request{ack,na::Verb::take_box_ammo,110};
    CHECK(box_ammo_read&&remote_native_inventory::follows(box_ammo_request,*box_ammo_read,box_ammo_before));
    CHECK(!na::matches_verb(na::Verb::pickup_ammo,box_ammo_reply.value)&&
          !remote_native_inventory::follows(box_ammo_request,ammo_reply,box_ammo_before));
    // Actual typed-box receipt while wearing independently verified gear:
    // same active outfit, belt and hand facts, new whole reserve only.
    {
        auto worn_box=box_ammo_before;auto worn_reply=box_ammo_reply;
        for(auto* o:{&worn_box,&worn_reply.value}){
            o->jacket_known=o->jacket_carried=o->jacket_active=true;o->jacket_activation_available=false;
            o->jacket_pickup_available=o->jacket_drop_available=o->echo_activation_available=o->echo_pickup_available=o->echo_drop_available=o->medusa_pickup_available=false;
            o->echo_active=false;o->box_mask=0;o->extended_mask=0;
            o->capabilities=na::refresh_weapon_cap;
            o->medusa_known=o->medusa_carried=o->medusa_belt_active=true;
            o->weapon_mode_available=o->weapon_cycle_available=false;
        }
        CHECK(na::valid(worn_box)&&na::valid(worn_reply));
        const auto signed_worn_box=na::wire::encode(worn_reply);CHECK(!signed_worn_box.empty());
        const auto read_worn_box=na::wire::receipt(signed_worn_box.data(),signed_worn_box.size());
        CHECK(read_worn_box&&remote_native_inventory::follows(box_ammo_request,*read_worn_box,worn_box));
        auto changed=worn_reply;changed.value.medusa_belt_active=false;
        CHECK(!remote_native_inventory::follows(box_ammo_request,changed,worn_box));
        auto illicit=worn_box;illicit.capabilities|=na::flight_pm_cap;
        CHECK(!na::valid(illicit));
        illicit=worn_box;illicit.box_mask=na::corpse_echo_bit;CHECK(!na::valid(illicit));
    }
    auto wrong_box_count=box_ammo_before;wrong_box_count.box_ammo_count=14;
    CHECK(!remote_native_inventory::follows(box_ammo_request,box_ammo_reply,wrong_box_count));
    auto duplicate_box_ammo=box_ammo_before;duplicate_box_ammo.weapon.reserves[1]=1;
    CHECK(!remote_native_inventory::follows(box_ammo_request,box_ammo_reply,duplicate_box_ammo));
    panel.clear();panel.focus(true);panel.update(box_ammo_before,true);CHECK(panel.open_box());
    panel.box_choose(10,true);CHECK(panel.take()==na::Verb::take_box_ammo);panel.close_box();
    auto counterfeit_ammo=ammo_reply;counterfeit_ammo.value.weapon.reserves[2]=1;counterfeit_ammo.value.ammo_pickup_available=false;CHECK(!remote_native_inventory::follows({ack,na::Verb::pickup_ammo,110},counterfeit_ammo,ammo_before));
    auto fourth_reply=remote_native_inventory::receipt(ack,111,ammo_before);fourth_reply.value.status=na::Status::applied;
    fourth_reply.value.weapon.reserves[3]=18;fourth_reply.value.native_ammo_pickup=nw::Ammo::fmj545;fourth_reply.value.native_ammo_count=18;
    const auto ov22=na::wire::encode(fourth_reply);CHECK(!ov22.empty()&&ov22[3]==22&&ov22.size()==ov21.size()+4);
    const auto ov22_read=na::wire::receipt(ov22.data(),ov22.size());CHECK(ov22_read&&remote_native_inventory::follows({ack,na::Verb::pickup_ammo,111},*ov22_read,ammo_before));
    CHECK(na::wire::encode(ammo_reply)==ov21); // old three-type receipt untouched
    auto bogus_extension=ov22;bogus_extension.back()=1;CHECK(!na::wire::receipt(bogus_extension.data(),bogus_extension.size()));
    auto mode22=remote_native_inventory::receipt(ack,0,ammo_before);mode22.value.weapon.section=nw::Section::mp5;mode22.value.weapon.capacity=30;
    mode22.value.weapon.fire_mode=2;mode22.value.weapon.reserve=0;mode22.value.weapon.rounds=15;mode22.value.status=na::Status::idle;
    const auto mode22_bytes=na::wire::encode(mode22);CHECK(!mode22_bytes.empty()&&mode22_bytes[3]==22);
    const auto mode22_read=na::wire::receipt(mode22_bytes.data(),mode22_bytes.size());
    CHECK(mode22_read&&mode22_read->value.weapon.fire_mode==2);
    auto idle_action=mode22;idle_action.ordinal=112;CHECK(na::wire::encode(idle_action).empty());
    auto wrong_mode22=mode22;wrong_mode22.value.weapon.fire_mode=3;CHECK(na::wire::encode(wrong_mode22).empty());
    auto mode_before=mode22.value;mode_before.weapon_mode_available=true;
    CHECK(remote_native_inventory::available(na::Verb::cycle_weapon_mode,mode_before));
    const na::Request mode_request{ack,na::Verb::cycle_weapon_mode,120};
    auto mode_ready=remote_native_inventory::receipt(ack,0,mode_before);
    const auto ov25_ready=na::wire::encode(mode_ready);CHECK(!ov25_ready.empty()&&ov25_ready[3]==25);
    const auto ready25_read=na::wire::receipt(ov25_ready.data(),ov25_ready.size());
    CHECK(ready25_read&&ready25_read->value.weapon_mode_available&&!ready25_read->value.native_weapon_mode);
    auto mode_applied=remote_native_inventory::receipt(ack,120,mode_before);mode_applied.value.status=na::Status::applied;
    mode_applied.value.weapon.fire_mode=0;mode_applied.value.native_weapon_mode=true;
    const auto ov25=na::wire::encode(mode_applied);CHECK(!ov25.empty()&&ov25[3]==25&&ov25.size()==ov22.size()+4);
    const auto mode25_read=na::wire::receipt(ov25.data(),ov25.size());
    CHECK(mode25_read&&remote_native_inventory::follows(mode_request,*mode25_read,mode_before));
    CHECK(!na::matches_verb(na::Verb::cycle_weapon,mode_applied.value)&&!na::matches_verb(na::Verb::fire_pm_flight,mode_applied.value));
    auto skipped_mode=mode_applied;skipped_mode.value.weapon.fire_mode=1;CHECK(!remote_native_inventory::follows(mode_request,skipped_mode,mode_before));
    auto forged_mode=mode_applied;forged_mode.value.native_weapon_mode=false;CHECK(!remote_native_inventory::follows(mode_request,forged_mode,mode_before));
    forged_mode=mode_applied;forged_mode.value.weapon.rounds--;CHECK(!remote_native_inventory::follows(mode_request,forged_mode,mode_before));
    forged_mode=mode_applied;forged_mode.value.weapon.reserves[4]=1;CHECK(!remote_native_inventory::follows(mode_request,forged_mode,mode_before));
    forged_mode=mode_applied;forged_mode.value.native_discharge=1;CHECK(na::wire::encode(forged_mode).empty());
    auto bad25=ov25;bad25.back()=0;CHECK(!na::wire::receipt(bad25.data(),bad25.size()));
    bad25=ov25;bad25.back()=16;CHECK(!na::wire::receipt(bad25.data(),bad25.size()));
    CHECK(!na::wire::receipt(ov25.data(),ov25.size()-1)&&na::wire::encode(mode22)==mode22_bytes);
    // Original mechanic repair: exact offered owner/condition/price and
    // observed native post-debit wallet. OV28 cannot be reinterpreted as
    // the old free pickup or fabricated equipment/medicine result.
    auto repair_before=mode_before;repair_before.repair_quote=native_repair::Quote{1,*personal::condition_word(.5f),300,1200};
    const auto repair_request=na::Request{ack,na::Verb::repair_passive,120};
    const auto repair_offer_bytes=na::wire::encode(remote_native_inventory::receipt(ack,0,repair_before));
    CHECK(!repair_offer_bytes.empty()&&repair_offer_bytes[3]==28&&repair_offer_bytes.back()==1);
    const auto offered_repair=na::wire::receipt(repair_offer_bytes.data(),repair_offer_bytes.size());
    CHECK(offered_repair&&remote_native_inventory::available(repair_request.verb,offered_repair->value));
    auto repair_after=remote_native_inventory::receipt(ack,120,repair_before);
    repair_after.value.status=na::Status::applied;repair_after.value.native_repair_paid=repair_before.repair_quote;
    repair_after.value.repair_quote.reset();repair_after.value.repair_money_after=900;
    const auto repair_paid_bytes=na::wire::encode(repair_after);
    CHECK(!repair_paid_bytes.empty()&&repair_paid_bytes[3]==28&&repair_paid_bytes.back()==2);
    const auto actual_repair=na::wire::receipt(repair_paid_bytes.data(),repair_paid_bytes.size());
    CHECK(actual_repair&&remote_native_inventory::follows(repair_request,*actual_repair,repair_before));
    CHECK(!na::matches_verb(na::Verb::refresh_weapon,repair_after.value));
    auto fake_repair=repair_after;fake_repair.value.native_repair_paid->price=301;fake_repair.value.repair_money_after=899;
    CHECK(!remote_native_inventory::follows(repair_request,fake_repair,repair_before));
    fake_repair=repair_after;fake_repair.value.repair_money_after=1200;CHECK(na::wire::encode(fake_repair).empty());
    fake_repair=repair_after;fake_repair.value.native_weapon_mode=true;CHECK(na::wire::encode(fake_repair).empty());
    auto wrong_repair_flags=repair_paid_bytes;wrong_repair_flags.back()=4;CHECK(!na::wire::receipt(wrong_repair_flags.data(),wrong_repair_flags.size()));
    CHECK(!na::wire::receipt(repair_paid_bytes.data(),repair_paid_bytes.size()-1));
    CHECK(native_repair::discount(7,1.)==std::optional<double>{.65}&&native_repair::discount(6,1.)==std::optional<double>{.8});
    CHECK(!native_repair::discount(0,.65)&&native_repair::discount(0,1.)==std::optional<double>{1.});
    CHECK(native_repair::price(1000,*personal::condition_word(.5f),1.)==std::optional<std::uint32_t>{300});
    auto repair_state=held_generic;repair_state.hand=0;repair_state.money=1200;
    CHECK(personal::exact_pm_condition(repair_state.items.front(),.5f));
    const auto repaired_state=native_repair::project(repair_state,*repair_before.repair_quote);
    CHECK(repaired_state&&repaired_state->money==900&&repaired_state->items.front().condition==1000&&
          repaired_state->items.front().rounds==repair_state.items.front().rounds&&repaired_state->items.front().native_weapon==repair_state.items.front().native_weapon);
    auto held_repair_state=repair_state;held_repair_state.hand=1;
    auto held_expected=*repaired_state;held_expected.hand=1;
    CHECK(native_repair::project(held_repair_state,*repair_before.repair_quote)==std::optional<personal::State>{held_expected});
    auto wrong_repair_state=repair_state;wrong_repair_state.money=1199;CHECK(!native_repair::project(wrong_repair_state,*repair_before.repair_quote));
    CHECK(!native_repair::project(*repaired_state,*repair_before.repair_quote));
    // The exact same quote/receipt format may now repair a real wearing
    // guest. No active slot, ammunition or belt may change as a side effect.
    {
        auto wearing=repair_before;auto repaired=repair_after;
        for(auto* o:{&wearing,&repaired.value}){
            o->jacket_known=o->jacket_carried=o->jacket_active=true;o->jacket_activation_available=false;
            o->jacket_pickup_available=o->jacket_drop_available=o->echo_activation_available=o->echo_pickup_available=o->echo_drop_available=o->medusa_pickup_available=false;
            o->echo_active=false;o->box_mask=0;o->extended_mask=0;o->capabilities=na::refresh_weapon_cap;
            o->medusa_known=o->medusa_carried=o->medusa_belt_active=true;
            o->weapon_mode_available=o->weapon_cycle_available=false;
        }
        CHECK(na::valid(wearing)&&na::valid(repaired));
        const auto bytes=na::wire::encode(repaired);CHECK(!bytes.empty());
        const auto read=na::wire::receipt(bytes.data(),bytes.size());
        CHECK(read&&remote_native_inventory::follows(repair_request,*read,wearing));
        auto changed=repaired;changed.value.medusa_belt_active=false;
        CHECK(!remote_native_inventory::follows(repair_request,changed,wearing));
        changed=repaired;changed.value.weapon.rounds--;
        CHECK(!remote_native_inventory::follows(repair_request,changed,wearing));
        changed=repaired;changed.value.native_jacket_deactivate=true;
        CHECK(!na::valid(changed));
    }
    {
        using Shop=native_repair::Provider;
        const auto half=*personal::condition_word(.5f);
        CHECK(native_repair::price(1000,half,0.,Shop::yar)==std::optional<std::uint32_t>{0});
        CHECK(!native_repair::price(1000,half,0.,Shop::cardan));
        CHECK(!native_repair::price(1000,half,.65,Shop::signaller));
        CHECK(!native_repair::price(1000,*personal::condition_word(1.f),0.,Shop::yar));
        CHECK(native_repair::price(1000,*personal::condition_word(.99f),1.,Shop::signaller).has_value());
        CHECK(native_repair::story_discount(Shop::signaller,true,1.)==std::optional<double>{0.});
        CHECK(!native_repair::story_discount(Shop::yar,false,0.)&&!native_repair::story_discount(Shop::cardan,true,1.));
        for(const auto shop:{Shop::yar,Shop::signaller}){
            const auto free=native_repair::Quote{1,half,0,0,shop,true};
            auto zero=repair_state;zero.money=0;
            auto sparse=zero;sparse.items={zero.items.front()};sparse.items.front().id=900;
            auto sparse_quote=free;sparse_quote.logical=900;
            CHECK(native_repair::project(sparse,sparse_quote).has_value());
            CHECK(!native_repair::project(sparse,free));
            const auto projected=native_repair::project(zero,free);
            CHECK(projected&&projected->money==0&&projected->items.front().condition==1000);
            CHECK(projected&&!native_repair::project(*projected,free)); // cannot claim a second improvement
            auto before=repair_before;before.repair_quote=free;
            const auto offer=na::wire::encode(remote_native_inventory::receipt(ack,0,before));
            CHECK(!offer.empty()&&offer[3]==29&&offer[offer.size()-2]==(0x80u|std::uint8_t(shop)));
            const auto read=na::wire::receipt(offer.data(),offer.size());
            CHECK(read&&read->value.repair_quote&&*read->value.repair_quote==free);
            auto result=repair_after;result.value.native_repair_paid=free;result.value.repair_money_after=0;
            const auto bytes=na::wire::encode(result);
            const auto received=na::wire::receipt(bytes.data(),bytes.size());
            CHECK(received&&remote_native_inventory::follows(repair_request,*received,before));
            auto wrong=result;wrong.value.native_repair_paid->provider=shop==Shop::yar?Shop::signaller:Shop::yar;
            CHECK(!remote_native_inventory::follows(repair_request,wrong,before));
            auto bad=bytes;bad.back()=std::uint8_t(shop);CHECK(!na::wire::receipt(bad.data(),bad.size())); // zero without earned waiver
            bad=bytes;bad.back()=0x81;CHECK(!na::wire::receipt(bad.data(),bad.size())); // Cardan has no waiver
            bad=bytes;bad[bad.size()-2]=0x82;CHECK(!na::wire::receipt(bad.data(),bad.size())); // absent offer tag
            bad=bytes;bad.resize(bad.size()-2);bad[3]=28;CHECK(!na::wire::receipt(bad.data(),bad.size()));
            bad=bytes;bad.back()=0x84;CHECK(!na::wire::receipt(bad.data(),bad.size())); // unknown shop
            auto paid=free;paid.story_free=false;paid.price=300;paid.money=1200;
            const auto regular=native_repair::project(repair_state,paid);CHECK(regular&&regular->money==900);
        }
    }
    // Signed exact actor0 stock quest pickup is intentionally not an
    // independent private bag grant. Wrong ordinal/cross-verb receipts,
    // fabricated success or a second benefit cannot satisfy it.
    auto quest_before=mode_before;quest_before.shared_quest_pickup_available=true;
    const na::Request quest_request{ack,na::Verb::pickup_shared_quest,121};
    CHECK(remote_native_inventory::available(quest_request.verb,quest_before));
    const auto quest_ready=remote_native_inventory::receipt(ack,0,quest_before);
    const auto quest_ready_bytes=na::wire::encode(quest_ready);
    const auto quest_ready_read=na::wire::receipt(quest_ready_bytes.data(),quest_ready_bytes.size());
    CHECK(quest_ready_read&&quest_ready_read->value.shared_quest_pickup_available);
    auto quest_after=remote_native_inventory::receipt(ack,121,quest_before);
    quest_after.value.status=na::Status::applied;quest_after.value.native_shared_quest_pickup=true;quest_after.value.shared_quest_pickup_available=false;
    const auto quest_bytes=na::wire::encode(quest_after);
    const auto quest_read=na::wire::receipt(quest_bytes.data(),quest_bytes.size());
    CHECK(quest_read&&remote_native_inventory::follows(quest_request,*quest_read,quest_before));
    CHECK(!na::matches_verb(na::Verb::pickup_medkit,quest_after.value));
    auto forged_quest=quest_after;forged_quest.value.native_shared_quest_pickup=false;
    CHECK(!remote_native_inventory::follows(quest_request,forged_quest,quest_before));
    forged_quest=quest_after;forged_quest.value.medkits++;
    CHECK(!remote_native_inventory::follows(quest_request,forged_quest,quest_before));
    forged_quest=quest_after;forged_quest.value.native_weapon_mode=true;
    CHECK(na::wire::encode(forged_quest).empty());
    panel.clear();panel.focus(true);panel.update(quest_before,true);panel.shared_pickup_key(true);
    CHECK(panel.take()==na::Verb::pickup_shared_quest);
    panel.update(quest_after.value,true);panel.shared_pickup_key(true);CHECK(!panel.take());
    auto one_mode=mode_before;one_mode.weapon.section=nw::Section::fort;one_mode.weapon.capacity=12;one_mode.weapon.rounds=4;one_mode.weapon.fire_mode=0;one_mode.weapon.reserve=one_mode.weapon.reserves[0];
    CHECK(!na::valid(one_mode)); // cannot grant mode control to a single-mode row
    panel.clear();panel.focus(true);panel.update(mode_before,true);panel.weapon_mode_key(true);CHECK(panel.take()==na::Verb::cycle_weapon_mode);
    panel.sent(na::Verb::cycle_weapon_mode);panel.update(mode_applied.value,true);panel.weapon_mode_key(true);CHECK(!panel.take());
    panel.weapon_mode_key(false);panel.weapon_mode_key(true);CHECK(panel.take()==na::Verb::cycle_weapon_mode);

    auto original_ak=ammo_before;original_ak.weapon.section=nw::Section::ak74u;original_ak.weapon.capacity=30;original_ak.weapon.rounds=12;
    original_ak.weapon.fire_mode=1;original_ak.weapon.reserves[3]=18;original_ak.weapon.reserve=18;original_ak.capabilities|=na::reload_pm_cap;
    CHECK(na::weapon_available(na::Verb::reload_pm,original_ak));
    auto ak_loaded=original_ak;ak_loaded.status=na::Status::applied;ak_loaded.weapon.rounds=30;ak_loaded.weapon.reserve=0;ak_loaded.weapon.reserves[3]=0;
    CHECK(na::weapon_follows(na::Verb::reload_pm,original_ak,ak_loaded));auto altered_ak=ak_loaded;altered_ak.weapon.fire_mode=0;
    CHECK(!na::weapon_follows(na::Verb::reload_pm,original_ak,altered_ak));
    auto actual_fullsize=original_ak;actual_fullsize.weapon.section=nw::Section::ak74;
    auto actual_fullsize_loaded=ak_loaded;actual_fullsize_loaded.weapon.section=nw::Section::ak74;
    CHECK(na::weapon_available(na::Verb::reload_pm,actual_fullsize)&&na::weapon_follows(na::Verb::reload_pm,actual_fullsize,actual_fullsize_loaded));
    CHECK(!na::weapon_follows(na::Verb::reload_pm,actual_fullsize,ak_loaded));
    auto fifth_reply=remote_native_inventory::receipt(ack,113,ammo_before);fifth_reply.value.status=na::Status::applied;
    fifth_reply.value.weapon.reserves[4]=18;fifth_reply.value.native_ammo_pickup=nw::Ammo::ss190_556;fifth_reply.value.native_ammo_count=18;
    const auto ov24=na::wire::encode(fifth_reply);CHECK(!ov24.empty()&&ov24[3]==24&&ov24.size()==ov22.size()+3);
    const auto ov24_read=na::wire::receipt(ov24.data(),ov24.size());
    CHECK(ov24_read&&ov24_read->value.weapon.reserves[4]==18&&remote_native_inventory::follows({ack,na::Verb::pickup_ammo,113},*ov24_read,ammo_before));
    auto noncanonical24=ov24;noncanonical24[noncanonical24.size()-2]=noncanonical24.back()=0;CHECK(!na::wire::receipt(noncanonical24.data(),noncanonical24.size()));
    auto invalid_belt24=ov24;invalid_belt24[invalid_belt24.size()-3]=16;CHECK(!na::wire::receipt(invalid_belt24.data(),invalid_belt24.size()));
    CHECK(!na::wire::receipt(ov24.data(),ov24.size()-1)&&na::wire::encode(ammo_reply)==ov21&&na::wire::encode(fourth_reply)==ov22);
    for(auto stock_section:{nw::Section::lr300,nw::Section::sig550}){
        auto stock_primary=ammo_before;stock_primary.weapon.section=stock_section;stock_primary.weapon.capacity=30;stock_primary.weapon.rounds=12;
        stock_primary.weapon.reserves[4]=18;stock_primary.weapon.reserve=18;stock_primary.capabilities|=na::reload_pm_cap;
        CHECK(na::weapon_available(na::Verb::reload_pm,stock_primary));
        auto stock_loaded=stock_primary;stock_loaded.status=na::Status::applied;stock_loaded.weapon.rounds=30;stock_loaded.weapon.reserve=0;stock_loaded.weapon.reserves[4]=0;
        CHECK(na::weapon_follows(na::Verb::reload_pm,stock_primary,stock_loaded));
        stock_loaded.weapon.reserves[0]--;CHECK(!na::weapon_follows(na::Verb::reload_pm,stock_primary,stock_loaded));
    }
    auto legacy_plus_fifth=held_generic;legacy_plus_fifth.items.front().native_weapon=nw::Record{nw::Section::lr300,nw::Family::ak74,nw::Slot::primary,nw::Ammo::ss190_556,30,0,0,false};
    legacy_plus_fifth.items.push_back({2,personal::Kind::ammo9x18,8,1000,0});
    const auto observed_empty_fifth=na::weapon_state(legacy_plus_fifth);
    CHECK(observed_empty_fifth&&observed_empty_fifth->reserves_known&&observed_empty_fifth->reserve==0&&observed_empty_fifth->reserves[0]==8);
    auto sixth_reply=remote_native_inventory::receipt(ack,114,ammo_before);sixth_reply.value.status=na::Status::applied;
    sixth_reply.value.weapon.reserves[5]=6;sixth_reply.value.native_ammo_pickup=nw::Ammo::h1_762;sixth_reply.value.native_ammo_count=6;
    const auto ov26=na::wire::encode(sixth_reply);CHECK(!ov26.empty()&&ov26[3]==26&&ov26.size()==ov25.size()+2);
    const auto ov26_read=na::wire::receipt(ov26.data(),ov26.size());
    CHECK(ov26_read&&ov26_read->value.weapon.reserves[5]==6&&remote_native_inventory::follows({ack,na::Verb::pickup_ammo,114},*ov26_read,ammo_before));
    auto noncanonical26=ov26;noncanonical26[noncanonical26.size()-2]=noncanonical26.back()=0;CHECK(!na::wire::receipt(noncanonical26.data(),noncanonical26.size()));
    // OV26 inherits the OV25 mode/quest flags. Bit 2 is now a valid
    // independent shared quest pickup readiness, not a reserved bit.
    auto ready_quest26=ov26;ready_quest26[ready_quest26.size()-3]=4;
    const auto ready_quest26_read=na::wire::receipt(ready_quest26.data(),ready_quest26.size());
    CHECK(ready_quest26_read&&ready_quest26_read->value.shared_quest_pickup_available&&
        !ready_quest26_read->value.native_shared_quest_pickup&&ready_quest26_read->value.weapon.reserves[5]==6&&
        na::wire::encode(*ready_quest26_read)==ready_quest26&&na::matches_verb(na::Verb::pickup_ammo,ready_quest26_read->value)&&
        !na::matches_verb(na::Verb::pickup_shared_quest,ready_quest26_read->value));
    // Bit 3 is a real settlement, forbidden alongside an ammo settlement;
    // bits 4 through 7 remain reserved regardless of the sixth reserve.
    for(auto invalid:{8u,16u,32u,64u,128u}){
        auto invalid_mode26=ov26;invalid_mode26[invalid_mode26.size()-3]=std::uint8_t(invalid);
        CHECK(!na::wire::receipt(invalid_mode26.data(),invalid_mode26.size()));
    }
    CHECK(!na::wire::receipt(ov26.data(),ov26.size()-1)&&na::wire::encode(mode_applied)==ov25);
    for(auto section:{nw::Section::svd,nw::Section::svu}){
        auto primary=ammo_before;primary.weapon.section=section;primary.weapon.capacity=10;primary.weapon.rounds=4;
        primary.weapon.reserves[5]=6;primary.weapon.reserve=6;primary.capabilities|=na::reload_pm_cap;
        CHECK(na::weapon_available(na::Verb::reload_pm,primary));
        auto loaded=primary;loaded.status=na::Status::applied;loaded.weapon.rounds=10;loaded.weapon.reserve=0;loaded.weapon.reserves[5]=0;
        CHECK(na::weapon_follows(na::Verb::reload_pm,primary,loaded));
        loaded.weapon.reserves[0]--;CHECK(!na::weapon_follows(na::Verb::reload_pm,primary,loaded));
    }
    auto different=ammo_before;different.weapon.section=nw::Section::hpsa;different.weapon.capacity=13;different.weapon.rounds=0;
    different.ammo_pickup_available=false;different.weapon.reserves={8,15,6};different.weapon.reserve=15;different.capabilities|=na::reload_pm_cap;CHECK(na::weapon_available(na::Verb::reload_pm,different));
    auto matching=different;matching.status=na::Status::applied;matching.weapon.rounds=13;matching.weapon.reserves[1]=2;matching.weapon.reserve=2;
    CHECK(na::weapon_follows(na::Verb::reload_pm,different,matching));matching.weapon.reserves[0]--;CHECK(!na::weapon_follows(na::Verb::reload_pm,different,matching));

    // The remote wire accepts only the closed typed signed lane; the tag is
    // a synthetic nonzero parser fixture, not an authenticated grant.
    namespace ri=remote_native_inventory;
    const bootstrap::Token checkpoint_token{45,72,3,8};
    ri::Frame remote_intent{ri::Op::intent,checkpoint_token,token,9,10,3};
    remote_intent.intent=armor17_jacket_on;remote_intent.tag.fill(1);
    const auto remote_bytes=ri::wire::encode(remote_intent);
    CHECK(!remote_bytes.empty()&&ri::wire::decode(remote_bytes.data(),remote_bytes.size())->intent->verb==na::Verb::activate_jacket);
    auto remote_bad=remote_intent;remote_bad.intent->verb=na::Verb::fire_pm;CHECK(ri::wire::encode(remote_bad).empty());
    remote_bad=remote_intent;remote_bad.basis=0;CHECK(!ri::valid(remote_bad));
    remote_bad=remote_intent;remote_bad.checkpoint=token;CHECK(!ri::valid(remote_bad));
    auto remote_before=ri::project(armor17_jacket_before),remote_after=ri::project(armor17_worn);
    CHECK(remote_before&&remote_after);
    ri::Frame remote_result{ri::Op::receipt,checkpoint_token,token,9,4,remote_intent.serial};
    remote_result.result=ri::receipt(ack,armor17_jacket_on.ordinal,*remote_after);remote_result.tag.fill(2);
    const auto remote_receipt=ri::wire::encode(remote_result);CHECK(!remote_receipt.empty());
    const auto remote_decoded=ri::wire::decode(remote_receipt.data(),remote_receipt.size());
    CHECK(remote_decoded&&ri::follows(armor17_jacket_on,*remote_decoded->result,*remote_before));
    remote_bad=remote_result;++remote_bad.result->value.medkits;CHECK(!ri::follows(armor17_jacket_on,*remote_bad.result,*remote_before));
    remote_bad=remote_result;++remote_bad.result->ack.scope.identity.birth;CHECK(!ri::follows(armor17_jacket_on,*remote_bad.result,*remote_before));
    // Closed ordinary ground supply receipts: exact one-unit debit/credit,
    // no other carried unit or stale source count may silently change.
    auto ground_before=*remote_before;ground_before.status=na::Status::idle;
    ground_before.capabilities=na::drop_medkit_cap|na::pickup_medkit_cap|na::drop_bandage_cap|na::pickup_bandage_cap|na::drop_extended_cap|na::pickup_extended_cap;
    ground_before.medkits=2;ground_before.bandages_known=true;ground_before.bandages=2;
    ground_before.extended={true,{1,2,1,1}};ground_before.extended_mask=15;
    CHECK(ri::restricted(ground_before));
    CHECK(ri::deferred(na::Verb::drop_medkit)&&ri::deferred(na::Verb::drop_bandage)&&ri::deferred(na::Verb::drop_bread)&&ri::deferred(na::Verb::pickup_bread));
    CHECK(ri::supported(na::Verb::drop_jacket)&&ri::supported(na::Verb::drop_echo));
    CHECK(ri::deferred(na::Verb::drop_jacket)&&ri::deferred(na::Verb::drop_echo));
    CHECK(ri::available(na::Verb::drop_jacket,drop_ready_new)&&ri::available(na::Verb::drop_echo,echo_drop_ready));
    CHECK(ri::follows(jacket_drop_intent,ri::receipt(ack,99,drop_applied_new),drop_ready_new));
    CHECK(ri::follows(echo_drop_intent,ri::receipt(ack,101,echo_dropped),echo_drop_ready));
    auto wrong_gear_drop=drop_applied_new;++wrong_gear_drop.medkits;
    CHECK(!ri::follows(jacket_drop_intent,ri::receipt(ack,99,wrong_gear_drop),drop_ready_new));
    wrong_gear_drop=echo_dropped;wrong_gear_drop.native_echo_drop=false;
    CHECK(!ri::follows(echo_drop_intent,ri::receipt(ack,101,wrong_gear_drop),echo_drop_ready));
    auto ground_after=ground_before;ground_after.status=na::Status::applied;--ground_after.medkits;
    CHECK(ri::follows({ack,na::Verb::drop_medkit,201},ri::receipt(ack,201,ground_after),ground_before));
    --ground_after.bandages;CHECK(!ri::follows({ack,na::Verb::drop_medkit,201},ri::receipt(ack,201,ground_after),ground_before));
    ground_after=ground_before;ground_after.status=na::Status::applied;--ground_after.extended.counts[1];
    ground_after.native_extended_code=na::extended_code(na::Verb::drop_bread);ground_after.native_extended_before=2;
    CHECK(ri::follows({ack,na::Verb::drop_bread,202},ri::receipt(ack,202,ground_after),ground_before));
    ground_after.native_extended_before=3;CHECK(!ri::follows({ack,na::Verb::drop_bread,202},ri::receipt(ack,202,ground_after),ground_before));
    ground_after=ground_before;ground_after.status=na::Status::applied;++ground_after.extended.counts[1];
    ground_after.native_extended_code=na::extended_code(na::Verb::pickup_bread);ground_after.native_extended_before=2;
    CHECK(ri::follows({ack,na::Verb::pickup_bread,203},ri::receipt(ack,203,ground_after),ground_before));
    // Signed authenticated stock PM source lane. One real native shot
    // serial and exactly one magazine decrement; no invented ammo or hit.
    auto remote_pm_before=ri::project(flight_before),remote_pm_after=ri::project(actual_flight);
    CHECK(remote_pm_before&&remote_pm_after&&ri::available(na::Verb::fire_pm_flight,*remote_pm_before));
    auto worn_medicine_before=worn_pm_ready;worn_medicine_before.capabilities=na::use_medkit_cap|na::use_bandage_cap;
    worn_medicine_before.medkits=2;worn_medicine_before.bandages_known=true;worn_medicine_before.bandages=2;
    CHECK(ri::available(na::Verb::use_medkit,worn_medicine_before)&&ri::available(na::Verb::use_bandage,worn_medicine_before));
    const na::Request worn_medkit_request{ack,na::Verb::use_medkit,114},worn_bandage_request{ack,na::Verb::use_bandage,115};
    auto worn_medkit_after=worn_medicine_before;worn_medkit_after.status=na::Status::applied;--worn_medkit_after.medkits;
    auto worn_medkit_receipt=ri::receipt(ack,114,worn_medkit_after);
    CHECK(ri::follows(worn_medkit_request,worn_medkit_receipt,worn_medicine_before));
    worn_medkit_receipt.value.jacket_active=false;CHECK(!ri::follows(worn_medkit_request,worn_medkit_receipt,worn_medicine_before));
    auto worn_bandage_after=worn_medicine_before;worn_bandage_after.status=na::Status::applied;
    worn_bandage_after.native_bandage_before=worn_medicine_before.bandages;--worn_bandage_after.bandages;
    auto worn_bandage_receipt=ri::receipt(ack,115,worn_bandage_after);
    CHECK(ri::follows(worn_bandage_request,worn_bandage_receipt,worn_medicine_before));
    worn_bandage_receipt.value.native_bandage_before=0;CHECK(!ri::follows(worn_bandage_request,worn_bandage_receipt,worn_medicine_before));
    auto belted_medicine=worn_medicine_before;belted_medicine.medusa_known=true;belted_medicine.medusa_carried=true;belted_medicine.medusa_belt_active=true;
    CHECK(!ri::available(na::Verb::use_medkit,belted_medicine)&&!ri::available(na::Verb::use_bandage,belted_medicine));
    const auto remote_pm_result=ri::receipt(ack,flight_req.ordinal,*remote_pm_after);
    CHECK(ri::follows(flight_req,remote_pm_result,*remote_pm_before));
    auto no_source=remote_pm_result;no_source.value.native_discharge=0;no_source.value.native_discharge_flight=false;
    CHECK(!ri::follows(flight_req,no_source,*remote_pm_before));
    auto extra_pop=remote_pm_result;--extra_pop.value.weapon.rounds;CHECK(!ri::follows(flight_req,extra_pop,*remote_pm_before));
    auto extra_supply=remote_pm_result;++extra_supply.value.medkits;CHECK(!ri::follows(flight_req,extra_supply,*remote_pm_before));
    auto wrong_verb=flight_req;wrong_verb.verb=na::Verb::fire_pm;CHECK(!ri::follows(wrong_verb,remote_pm_result,*remote_pm_before));
    // Remote ordinary Echo and Jellyfish pickups use explicit native
    // credits. A prior active Echo remains exactly active during the
    // Jellyfish credit; no arbitrary extra gear or money/medicine change.
    auto signed_echo_before=ri::project(echo_ready),signed_echo_after=ri::project(echo_applied);
    CHECK(signed_echo_before&&signed_echo_after&&ri::available(na::Verb::pickup_echo,*signed_echo_before));
    const auto signed_echo=ri::receipt(ack,echo_intent.ordinal,*signed_echo_after);
    CHECK(ri::follows(echo_intent,signed_echo,*signed_echo_before));
    auto forged_echo=signed_echo;forged_echo.value.native_echo_pickup=false;
    CHECK(!ri::follows(echo_intent,forged_echo,*signed_echo_before));
    // Distinct actual OI corpse source and readiness; never reuse an old
    // successful loose Echo credit or the ordinary boxed supply ordinal.
    auto corpse_echo_before=*signed_echo_before;corpse_echo_before.echo_pickup_available=false;corpse_echo_before.box_mask=na::corpse_echo_bit;
    CHECK(ri::available(na::Verb::take_corpse_echo,corpse_echo_before)&&!ri::available(na::Verb::pickup_echo,corpse_echo_before));
    const na::Request corpse_echo_request{ack,na::Verb::take_corpse_echo,111};
    auto corpse_echo_receipt=ri::receipt(ack,111,*signed_echo_after);corpse_echo_receipt.value.native_box_code=na::corpse_echo_code;
    const auto corpse_echo_bytes=na::wire::encode(corpse_echo_receipt);
    const auto corpse_echo_read=na::wire::receipt(corpse_echo_bytes.data(),corpse_echo_bytes.size());
    CHECK(corpse_echo_read&&ri::follows(corpse_echo_request,*corpse_echo_read,corpse_echo_before));
    auto wrong_corpse_echo=corpse_echo_receipt;wrong_corpse_echo.value.native_box_code=0;
    CHECK(!ri::follows(corpse_echo_request,wrong_corpse_echo,corpse_echo_before));
    auto wrong_echo_request=corpse_echo_request;wrong_echo_request.verb=na::Verb::pickup_echo;
    CHECK(!ri::follows(wrong_echo_request,corpse_echo_receipt,*signed_echo_before));
    auto wrong_echo_before=corpse_echo_before;wrong_echo_before.box_mask=0;
    CHECK(!ri::follows(corpse_echo_request,corpse_echo_receipt,wrong_echo_before));
    wrong_corpse_echo=corpse_echo_receipt;++wrong_corpse_echo.value.medkits;
    CHECK(!ri::follows(corpse_echo_request,wrong_corpse_echo,corpse_echo_before));
    auto corpse_sunrise_before=*ri::project(jacket_ready);corpse_sunrise_before.jacket_pickup_available=false;corpse_sunrise_before.box_mask=na::corpse_sunrise_bit;
    CHECK(ri::available(na::Verb::take_corpse_sunrise,corpse_sunrise_before)&&!ri::available(na::Verb::pickup_jacket,corpse_sunrise_before));
    const na::Request corpse_sunrise_request{ack,na::Verb::take_corpse_sunrise,112};
    auto corpse_sunrise_receipt=ri::receipt(ack,112,*ri::project(jacket_applied));corpse_sunrise_receipt.value.native_box_code=na::corpse_sunrise_code;
    const auto corpse_sunrise_bytes=na::wire::encode(corpse_sunrise_receipt);
    const auto corpse_sunrise_read=na::wire::receipt(corpse_sunrise_bytes.data(),corpse_sunrise_bytes.size());
    CHECK(corpse_sunrise_read&&ri::follows(corpse_sunrise_request,*corpse_sunrise_read,corpse_sunrise_before));
    auto wrong_corpse_sunrise=corpse_sunrise_receipt;wrong_corpse_sunrise.value.native_box_code=0;
    CHECK(!ri::follows(corpse_sunrise_request,wrong_corpse_sunrise,corpse_sunrise_before));
    auto wrong_sunrise_request=corpse_sunrise_request;wrong_sunrise_request.verb=na::Verb::pickup_jacket;
    CHECK(!ri::follows(wrong_sunrise_request,corpse_sunrise_receipt,*ri::project(jacket_ready)));
    wrong_corpse_sunrise=corpse_sunrise_receipt;++wrong_corpse_sunrise.value.medkits;
    CHECK(!ri::follows(corpse_sunrise_request,wrong_corpse_sunrise,corpse_sunrise_before));
    auto signed_medusa_source=medusa_ready;signed_medusa_source.echo_active=true;
    signed_medusa_source.echo_drop_available=false;signed_medusa_source.weapon.hand=false;
    auto signed_medusa_target=signed_medusa_source;signed_medusa_target.status=na::Status::applied;
    signed_medusa_target.medusa_carried=true;signed_medusa_target.medusa_pickup_available=false;
    signed_medusa_target.native_medusa_pickup=true;
    const auto signed_medusa_before=ri::project(signed_medusa_source),signed_medusa_after=ri::project(signed_medusa_target);
    CHECK(signed_medusa_before&&signed_medusa_after&&ri::available(na::Verb::pickup_medusa,*signed_medusa_before));
    const auto signed_medusa=ri::receipt(ack,medusa_request.ordinal,*signed_medusa_after);
    CHECK(ri::follows(medusa_request,signed_medusa,*signed_medusa_before));
    auto forged_medusa=signed_medusa;forged_medusa.value.echo_active=false;
    CHECK(!ri::follows(medusa_request,forged_medusa,*signed_medusa_before));
    forged_medusa=signed_medusa;++forged_medusa.value.medkits;
    CHECK(!ri::follows(medusa_request,forged_medusa,*signed_medusa_before));
    auto belt_ready=armor17_worn;belt_ready.status=na::Status::idle;belt_ready.native_jacket_activate=false;
    belt_ready.medusa_known=belt_ready.medusa_carried=belt_ready.medusa_belt_available=true;
    belt_ready.weapon.reserves_known=true;belt_ready.weapon.reserves=na::reserve_counts(belt_ready.weapon);
    belt_ready.weapon.reserves[3]=11;belt_ready.weapon.reserve=belt_ready.weapon.reserves[na::reserve_channel(belt_ready.weapon)];
    CHECK(ri::available(na::Verb::belt_medusa,belt_ready)&&!ri::available(na::Verb::unbelt_medusa,belt_ready));
    const na::Request belt_request{ack,na::Verb::belt_medusa,199};
    auto belt_receipt=ri::receipt(ack,199,belt_ready);belt_receipt.value.status=na::Status::applied;
    belt_receipt.value.jacket_activation_available=false;
    belt_receipt.value.medusa_belt_active=belt_receipt.value.native_medusa_belt=true;
    const auto ov23=na::wire::encode(belt_receipt);CHECK(!ov23.empty()&&ov23[3]==23);
    const auto decoded_ov23=na::wire::receipt(ov23.data(),ov23.size());
    CHECK(decoded_ov23&&decoded_ov23->value.weapon.reserves[3]==11&&ri::follows(belt_request,*decoded_ov23,belt_ready));
    auto belt_with_fifth=belt_receipt;belt_with_fifth.value.weapon.reserves[4]=13;
    const auto belt24=na::wire::encode(belt_with_fifth);CHECK(!belt24.empty()&&belt24[3]==24&&belt24.size()==ov23.size()+2);
    const auto belt24_read=na::wire::receipt(belt24.data(),belt24.size());
    CHECK(belt24_read&&belt24_read->value.medusa_belt_active&&belt24_read->value.weapon.reserves[3]==11&&belt24_read->value.weapon.reserves[4]==13);
    CHECK(na::wire::encode(belt_receipt)==ov23);
    auto dishonest_belt=belt_receipt;dishonest_belt.value.native_medusa_belt=false;CHECK(!ri::follows(belt_request,dishonest_belt,belt_ready));
    dishonest_belt=belt_receipt;++dishonest_belt.value.medkits;CHECK(!ri::follows(belt_request,dishonest_belt,belt_ready));
    CHECK(!ri::available(na::Verb::deactivate_jacket,belt_receipt.value));
    auto after_belt=belt_receipt.value;after_belt.status=na::Status::idle;after_belt.native_medusa_belt=false;
    panel.clear();panel.focus(true);panel.update(belt_ready,true);panel.medusa_belt_key(true);CHECK(panel.take()==na::Verb::belt_medusa);
    panel.sent(na::Verb::belt_medusa);panel.update(after_belt,true);panel.medusa_belt_key(true);CHECK(!panel.take());
    panel.medusa_belt_key(false);panel.medusa_belt_key(true);CHECK(panel.take()==na::Verb::unbelt_medusa);
    const na::Request unbelt_request{ack,na::Verb::unbelt_medusa,200};
    auto unbelt_receipt=ri::receipt(ack,200,after_belt);unbelt_receipt.value.status=na::Status::applied;
    unbelt_receipt.value.medusa_belt_active=false;unbelt_receipt.value.native_medusa_unbelt=true;
    CHECK(ri::follows(unbelt_request,unbelt_receipt,after_belt));
    auto corpse_medusa_before=*signed_medusa_before;corpse_medusa_before.echo_active=false;
    corpse_medusa_before.medusa_pickup_available=false;corpse_medusa_before.box_mask=na::corpse_medusa_bit;
    CHECK(ri::available(na::Verb::take_corpse_medusa,corpse_medusa_before)&&!ri::available(na::Verb::pickup_medusa,corpse_medusa_before));
    const na::Request corpse_medusa_request{ack,na::Verb::take_corpse_medusa,113};
    auto corpse_medusa_receipt=ri::receipt(ack,113,*signed_medusa_after);corpse_medusa_receipt.value.echo_active=false;
    corpse_medusa_receipt.value.native_box_code=na::corpse_medusa_code;
    const auto corpse_medusa_bytes=na::wire::encode(corpse_medusa_receipt);
    const auto corpse_medusa_read=na::wire::receipt(corpse_medusa_bytes.data(),corpse_medusa_bytes.size());
    CHECK(corpse_medusa_read&&ri::follows(corpse_medusa_request,*corpse_medusa_read,corpse_medusa_before));
    auto wrong_corpse_medusa=corpse_medusa_receipt;wrong_corpse_medusa.value.native_box_code=0;
    CHECK(!ri::follows(corpse_medusa_request,wrong_corpse_medusa,corpse_medusa_before));
    auto wrong_medusa_request=corpse_medusa_request;wrong_medusa_request.verb=na::Verb::pickup_medusa;
    CHECK(!ri::follows(wrong_medusa_request,corpse_medusa_receipt,*signed_medusa_before));
    wrong_corpse_medusa=corpse_medusa_receipt;++wrong_corpse_medusa.value.medkits;
    CHECK(!ri::follows(corpse_medusa_request,wrong_corpse_medusa,corpse_medusa_before));
    // Existing original metabolism receipt is also reachable through the
    // signed current remote owner lane, with one exact consumed item.
    const auto remote_food_before=ri::project(consume_before),remote_food_after=ri::project(consumed);
    CHECK(remote_food_before&&remote_food_after&&ri::available(consume_request.verb,*remote_food_before));
    const auto remote_food_receipt=ri::receipt(ack,consume_request.ordinal,*remote_food_after);
    const auto remote_food_bytes=na::wire::encode(remote_food_receipt);
    const auto remote_food_read=na::wire::receipt(remote_food_bytes.data(),remote_food_bytes.size());
    CHECK(remote_food_read&&ri::follows(consume_request,*remote_food_read,*remote_food_before));
    auto forged_food=remote_food_receipt;forged_food.value.native_consumed_before=1;
    CHECK(!ri::follows(consume_request,forged_food,*remote_food_before));
    forged_food=remote_food_receipt;++forged_food.value.medkits;
    CHECK(!ri::follows(consume_request,forged_food,*remote_food_before));
    forged_food=remote_food_receipt;forged_food.value.native_consumed_code=0;forged_food.value.native_consumed_before=0;
    CHECK(!ri::follows(consume_request,forged_food,*remote_food_before));
    auto unavailable_food=*remote_food_before;unavailable_food.consume_mask=0;
    CHECK(!ri::follows(consume_request,remote_food_receipt,unavailable_food));
    // A worn treatment fixture starts with no independent pickup readiness.
    // The mask and its direction capabilities must agree.
    auto worn_food_before=*remote_food_before;worn_food_before.jacket_known=worn_food_before.jacket_carried=worn_food_before.jacket_active=true;
    worn_food_before.jacket_pickup_available=worn_food_before.echo_active=worn_food_before.echo_activation_available=worn_food_before.echo_pickup_available=false;
    worn_food_before.medusa_pickup_available=false;worn_food_before.box_mask=0;worn_food_before.capabilities=0;
    worn_food_before.extended_mask=0;
    auto worn_food_after=*remote_food_after;worn_food_after.jacket_known=worn_food_after.jacket_carried=worn_food_after.jacket_active=true;
    worn_food_after.jacket_pickup_available=worn_food_after.echo_active=worn_food_after.echo_activation_available=worn_food_after.echo_pickup_available=false;
    worn_food_after.medusa_pickup_available=false;worn_food_after.box_mask=0;worn_food_after.capabilities=0;
    worn_food_after.extended_mask=0;
    // The host's current remote inventory snapshot carries the full reserve
    // table and known equipment ownership even for the old legacy PM.
    for(auto* value:{&worn_food_before,&worn_food_after}){
        value->echo_known=value->medusa_known=true;
        value->weapon.reserves=na::reserve_counts(value->weapon);value->weapon.reserves_known=true;
    }
    worn_food_after.consume_mask=0; // provider refresh, not an invented second action
    CHECK(na::valid(worn_food_before)&&na::valid(worn_food_after));
    CHECK(ri::available(consume_request.verb,worn_food_before)&&ri::follows(consume_request,ri::receipt(ack,consume_request.ordinal,worn_food_after),worn_food_before));
    const auto worn_food_receipt=ri::receipt(ack,consume_request.ordinal,worn_food_after);
    const auto worn_food_wire=na::wire::encode(worn_food_receipt);
    const auto worn_food_read=na::wire::receipt(worn_food_wire.data(),worn_food_wire.size());
    CHECK(worn_food_read&&ri::follows(consume_request,*worn_food_read,worn_food_before));
    // Exact worn ordinary pickup is independent of a native treatment;
    // authorization covers only this signed count increment, not a
    // second item or a relaxed equipment condition.
    {
        auto ready=worn_food_before;ready.consume_mask=0;ready.capabilities=na::pickup_medkit_cap|na::take_box_medkit_cap|na::pickup_extended_cap;ready.extended_mask=1;
        CHECK(na::valid(ready)&&ri::available(na::Verb::pickup_medkit,ready));
        auto paid=ready;paid.status=na::Status::applied;++paid.medkits;
        const na::Request take{ack,na::Verb::pickup_medkit,421};
        auto one=ri::receipt(ack,take.ordinal,paid);
        CHECK(ri::follows(take,one,ready));
        auto bad=one;++bad.value.medkits;CHECK(!ri::follows(take,bad,ready));
        bad=one;bad.value.jacket_active=false;CHECK(!ri::follows(take,bad,ready));
        auto denied=ready;denied.capabilities|=na::flight_pm_cap;CHECK(!na::valid(denied));
    }
    auto forged_worn_food=worn_food_before;forged_worn_food.extended_mask=15;
    CHECK(!na::valid(forged_worn_food)&&!ri::available(consume_request.verb,forged_worn_food));
    auto invalid_worn_receipt=worn_food_receipt;invalid_worn_receipt.value.extended_mask=15;
    CHECK(!na::valid(invalid_worn_receipt)&&!ri::follows(consume_request,invalid_worn_receipt,worn_food_before));
    invalid_worn_receipt=worn_food_receipt;invalid_worn_receipt.value.jacket_active=false;
    CHECK(na::valid(invalid_worn_receipt)&&!ri::follows(consume_request,invalid_worn_receipt,worn_food_before));

    // The distinct native belt-consumption provider was subsequently
    // implemented. Only its advertised consume bit and exact retained
    // physical ownership permit the receipt; a belt alone is no grant.
    auto belt_food_before=worn_food_before,belt_food_after=worn_food_after;
    belt_food_before.medusa_carried=belt_food_before.medusa_belt_active=true;
    belt_food_after.medusa_carried=belt_food_after.medusa_belt_active=true;
    auto belt_food_receipt=ri::receipt(ack,consume_request.ordinal,belt_food_after);
    CHECK(na::valid(belt_food_before)&&ri::available(consume_request.verb,belt_food_before)&&ri::follows(consume_request,belt_food_receipt,belt_food_before));
    const auto belt_food_wire=na::wire::encode(belt_food_receipt);
    CHECK(!belt_food_wire.empty()&&belt_food_wire[3]==23);
    const auto belt_food_read=na::wire::receipt(belt_food_wire.data(),belt_food_wire.size());
    CHECK(belt_food_read&&belt_food_read->value.medusa_belt_active&&ri::follows(consume_request,*belt_food_read,belt_food_before));
    auto unsafe_belt_food=belt_food_before;unsafe_belt_food.consume_mask=0;
    CHECK(na::valid(unsafe_belt_food)&&!ri::available(consume_request.verb,unsafe_belt_food)&&!ri::follows(consume_request,belt_food_receipt,unsafe_belt_food));
    unsafe_belt_food=belt_food_before;unsafe_belt_food.medusa_carried=false;
    CHECK(!na::valid(unsafe_belt_food)&&!ri::available(consume_request.verb,unsafe_belt_food));
    auto forged_belt_food=belt_food_receipt;forged_belt_food.value.medusa_belt_active=false;
    CHECK(na::valid(forged_belt_food)&&!ri::follows(consume_request,forged_belt_food,belt_food_before));
    forged_belt_food.value.medusa_carried=false;
    CHECK(na::valid(forged_belt_food)&&!ri::follows(consume_request,forged_belt_food,belt_food_before));
    // Native public stock drop receipts preserve exact worn gear/active
    // artifact and all other item counts. A successful code cannot be
    // replayed as a consume, an arbitrary gear drop or another item.
    for(bool belt:{false,true}){
        auto dressed=belt?belt_food_before:worn_food_before;
        dressed.consume_mask=0;dressed.capabilities=na::drop_medkit_cap|na::drop_bandage_cap|na::drop_extended_cap;
        dressed.medkits=2;dressed.bandages=2;dressed.extended={true,{1,2,1,1}};dressed.extended_mask=15;
        CHECK(na::valid(dressed));
        for(const auto verb:{na::Verb::drop_medkit,na::Verb::drop_bandage,na::Verb::drop_antirad,na::Verb::drop_bread,na::Verb::drop_sausage,na::Verb::drop_tin}){
            CHECK(ri::available(verb,dressed));auto paid=dressed;paid.status=na::Status::applied;
            if(verb==na::Verb::drop_medkit)--paid.medkits;
            else if(verb==na::Verb::drop_bandage)--paid.bandages;
            else{const auto n=na::extended_index(verb);paid.native_extended_code=na::extended_code(verb);paid.native_extended_before=paid.extended.counts[n]--;}
            const na::Request drop{ack,verb,423};const auto result=ri::receipt(ack,drop.ordinal,paid);
            const auto wire=na::wire::encode(result);CHECK(!wire.empty());
            const auto received=na::wire::receipt(wire.data(),wire.size());CHECK(received&&ri::follows(drop,*received,dressed));
            auto forged=result;forged.value.jacket_active=false;CHECK(!ri::follows(drop,forged,dressed));
            if(belt){forged=result;forged.value.medusa_belt_active=false;CHECK(!ri::follows(drop,forged,dressed));}
            forged=result;++forged.value.medkits;CHECK(!ri::follows(drop,forged,dressed));
            auto unauthorized=dressed;unauthorized.capabilities=0;unauthorized.extended_mask=0;
            CHECK(!ri::follows(drop,result,unauthorized));
        }
    }
    auto remote_trailing=remote_receipt;remote_trailing.push_back(0);CHECK(!ri::wire::decode(remote_trailing.data(),remote_trailing.size()));
    std::cout<<"NATIVE_GUEST_ACTION_CODEC_PANEL_OK closed OV11 and exact key edge/no replay\n";
}

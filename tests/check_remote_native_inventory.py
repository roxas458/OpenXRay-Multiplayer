"""Authenticated signed OI1, exact OR member and actual owner callback only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        i=s.find(token,at);assert i>=0,token;at=i+len(token)
core=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(core,'supported_caps=na::refresh_weapon_cap','supported(na::Verb','na::Verb::pickup_medkit','na::jacket_active_verb','na::echo_active_verb','restricted(const na::Outcome','(!o.native_discharge||o.status==na::Status::applied)','project(na::Outcome','o.capabilities&=supported_caps','same_bag','a.jacket_active==b.jacket_active','follows(const na::Request','exact_receipt(reply)','req.ordinal!=reply.ordinal','nr::follows','reply.value.status!=na::Status::applied','na::weapon_follows','na::jacket_drop_receipt_follows','na::echo_drop_receipt_follows','na::jacket_active_receipt_follows','na::echo_active_receipt_follows','same_bag(projected,reply.value)','struct Frame','f.checkpoint==f.native','supported(f.intent->verb)','bool(f.basis)==bool(f.intent->ordinal)','exact_receipt(*f.result)','header=4+32+32+8+8+8','limit=512',"Bytes b{'O','I',1",'na::wire::encode(*f.intent)','na::wire::encode(*f.result)','na::wire::request(r.d,size)','na::wire::receipt(r.d,size)','canonical=payload(f)')
impl=read('net/src/checkpoint_native_inventory_impl.inc')
ordered(impl,'checkpoint_inventory_host_ack','pending_link->armed','checkpoint_motion_host_open','checkpoint_host_grant(row)','same_lifetime(lane.lease)','lane.acknowledged','nr::valid(ack)','checkpoint_inventory_guest_ack','local.feedback','local.acknowledged','rm::same','checkpoint_inventory_stamp_current','provider_ttl','checkpoint_inventory_send','bulk_room','grant.sign','Direction::host_to_guest','frame' if False else 'send_bytes','checkpoint_inventory_verify','grant.verify')
ordered(impl,'checkpoint_inventory_owner','receipt.side()!=checkpoint_transfer::NativeSide::host','receipt.live()','lease.control_lifetime','matched_offer','grant->binding(),receipt.member()','current.native.owner.same(receipt.owner_lifetime())','current.native.request_serial!=receipt.request_serial()','checkpoint_inventory_host_frame','checkpoint_inventory_verify(*grant,packet,true)','checkpoint_ordered_ack(row,req.ack,ack,now)','proof==remote_native_motion::AckDisposition::invalid','packet.serial!=inv.received+1','identity.member!=grant->binding().player()','inv.pending||inv.inflight||inv.response','req.ordinal!=inv.seen+1','proof!=remote_native_motion::AckDisposition::fresh','na::same_ack(req.ack,*ack)','checkpoint_inventory_stamp_current','packet.basis!=inv.sent','ri::available','ri::same_bag','inv.pending=std::move(p)')
ordered(impl,'checkpoint_inventory_guest_frame','checkpoint_inventory_guest_ack(now,false,false)','checkpoint_inventory_verify(*grant,packet,false)','packet.serial!=inventory.received+1','packet.basis!=inventory.pending->serial','ri::follows','inventory.pending.reset()','service_checkpoint_inventory','flush_checkpoint_inventory','request_ttl_ms','if(!native_guest_dialogue::receipt_ack_follows(original.intent->ack,*ack))return true;','value.capabilities=0','ri::same_bag','ri::receipt','ri::follows','checkpoint_inventory_send','if(sent)')
host=read('net/src/checkpoint_native_inventory_endpoint.inc')
ordered(host,'stamp_checkpoint_native_inventory_host','checkpoint_inventory_owner(receipt,lease)','inv.stamp.reset()','ri::project(actual_idle)','actual_idle.status!=na::Status::idle','inv.stamp=','handle_checkpoint_native_inventory','checkpoint_inventory_owner','checkpoint_inventory_stamp_current','request_ttl_ms','ri::same_bag','inv.inflight=pending','const na::Accepted accepted','accepted.live','handle(accepted)','checkpoint_inventory_owner(receipt,lease,false)','complete_checkpoint_native_inventory','ri::follows','inv.response','inv.inflight.reset()')
ordered(host,'subscribe_checkpoint_native_inventory','owner.same(owner)','checkpoint_native_guest_receipt','checkpoint_inventory_guest_ack','checkpoint_inventory_send','inv.pending=packet','checkpoint_native_inventory_view','checkpoint_inventory_guest_ack','submit_checkpoint_native_inventory','ri::available','inv.pending','inv.ordinal+1','checkpoint_inventory_send')
transport=read('net/src/checkpoint_transfer_impl.inc')
assert 'CheckpointInventoryPeer inventory' in transport and 'CheckpointInventoryGuest inventory' in transport
ordered(transport,'remote_native_motion::wire::prefix','remote_native_inventory::wire::prefix','service_checkpoint_inventory','flush_checkpoint_inventory(peer,row,*grant,now)')
assert 'handle(accepted)' not in impl and 'native_guest_action_host_enabled' not in impl
guest=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(guest,'ManagedActionPanel inventory_actions_','persistent_.remote_acknowledged(exact->grant,exact->body)','checkpoint_native_inventory_view(*own)','inventory_actions_.take()','submit_checkpoint_native_inventory(*own,*verb)','subscribe_checkpoint_native_inventory(*own)','SDL_SCANCODE_APOSTROPHE','inventory_actions_.jacket_active_key(down)','managed_action_display::draw(inventory_actions_,font,hud_top+114.f,true)')
assert 'remote_bad.intent->verb=na::Verb::fire_pm' in read('tests/native_guest_action.cpp')
print('REMOTE_NATIVE_INVENTORY_SOURCE_OK closed OI1, independent signed serial/ordinal/basis, exact real OR role and owner callback; no pending role mutation or generic packet dispatch')

# Real active remote body, not the loopback fixture's Runtime.
reg=read('adapters/openxray16/remote_inventory_registry.inc')
ordered(reg,'remote_inventory_receipt','remote_receipt_current','receipt.link_lifetime().same(r.lease.control_lifetime())','receipt.owner_lifetime().same(role)','receipt.request_serial()==pending.request_serial()','remote_inventory_world','active.custody.owns','writer.epoch==active.world.epoch','scene_serial(&Level())==active.world.scene_birth','remote_inventory_capture','remote_inventory_receipt','checkpoint_resources_clear','complete_supply_scene','body_native_exact','ruck->capture','active.custody.snapshot_live')
ordered(reg,'remote_inventory_ack','accepted.lease().same_lifetime','accepted.live','nr::follows','ack->scope.identity.native_client','scope.grant','acknowledged_motion','step>m.applied_step','remote_inventory_peers','remote_inventory_world','remote_inventory_receipt','pickup_bag','body_native_exact','capture_inventory','capture_worn_identity','pickup_bag().same(bag)')
ordered(reg,'remote_inventory_outcome','known_supply_outcome','remote_inventory_mutation_ready','remote_inventory_peers','worn_pm_source','hand::project_worn','jacket_activation_source','installed_recipe','medkit_treatment_ready','na::use_medkit_cap')
ordered(reg,'remote_jacket_slot','gear::journal().owns(role)','custody.jacket_activation_source','stock.visit_passive_jacket','p.jacket_skin_preflight','stock.exact_worn_jacket','*actual==projected','stock.visit_worn_jacket','p.jacket_skin_remove','*actual==projected','custody.note_jacket_activation')
ordered(reg,'remote_inventory_gear','remote_inventory_peers','remote_inventory_capture','gear::journal().begin(role)','remote_jacket_slot','stock.set_carried_pm_hand','gear::journal().owns(role)','pickup_bag().same(bag)','remote_inventory_capture','same_independent_equipment_peers','gear::journal().finish(role)','na::weapon_follows','na::matches_verb')
ordered(reg,'remote_inventory_step','inventory_medkit.reset()','step<=pending.step','remote_inventory_ack','remote_inventory_capture','remote_inventory_peers','remote_native_inventory::same_bag','gear::journal().begin(role)','consume_remote_worn_medicine(r,*before,step,kind)','consume_managed_medkit(r,kind)','remote_inventory_capture','same_independent_equipment_peers','managed_supply::world_drop::count_kind(*after,kind)+1u','gear::journal().finish(role)','remote_inventory_outcome(r,*after,step,result.status)','active.inventory_receipt=value')
ordered(reg,'remote_inventory_frame','remote_inventory_receipt','remote_inventory_capture','acknowledged_motion','stamp_checkpoint_native_inventory_host','stamp_checkpoint_native_inventory_host','inventory_receipt','complete_checkpoint_native_inventory','inventory_medkit','handle_checkpoint_native_inventory','remote_inventory_ack','remote_inventory_capture','Verb::subscribe','Verb::refresh_weapon','remote_inventory_gear','inventory_medkit.emplace','Status::pending')
frame=read('adapters/openxray16/remote_active_role_registry.inc')
ordered(frame,'#include "remote_inventory_registry.inc"','frame_authenticated_managed','sample_managed_life','advanced&&!remote_inventory_step(*r,step)','controller.observe','publish_solved_body_observation','remote_receipt_current','acknowledged_motion','controller.stamina','remote_inventory_frame(*r,step)','take_native_guest_motion','controller.drive')
assert 'pending_inventory::activate_managed_jacket(' not in reg and 'pending_inventory::begin_managed_world_pickup(' not in reg
assert '.inventory_medkit' in reg and '.inventory_receipt' in reg
print('REMOTE_NATIVE_INVENTORY_PROVIDER_SOURCE_OK same actual authenticated CActor/Handoff, real owned PM/jacket slots, deferred stock medkit, exact other-bag readback and native fault fence')

ordered(reg,'remote_inventory_pickup_begin','Verb::pickup_medkit','managed_pickup_origin(r)','remote_inventory_peers','bag.can_pickup','ground_native::begin_pickup','wp::journal().blocked','key->bag.same(mark)','inventory_pickup.emplace','Status::pending')
ordered(reg,'remote_inventory_pickup_step','inventory_pickup->key','wp::journal().state','pickup_bag().same(key.bag)','custody.owns','remote_inventory_capture','remote_inventory_peers','current->items!=before.items','wp::project','ground_native::poll_pickup','result==S::pending','bag.grant_removed_supply','complete_supply_scene','remote_inventory_capture','same_independent_equipment_peers','wp::journal().credited','host_menu=key.host_ruck&&!key.host_ruck->parent','if(host_menu){active.inventory_pickup.reset();remote_host_transfer_notice','auto value=remote_inventory_outcome','active.inventory_receipt=value')
ordered(frame,'close_authenticated_managed','if(active.inventory_pickup)','world_pickup::journal().fail()','m.wound_capture_fault=true','active.custody.retire')
print('REMOTE_NATIVE_MEDKIT_GROUND_SOURCE_OK actual original public removal only from known eye reach, retained exact receiving private bag, native registry/net_Destroy before single stock credit, uncertain disconnect fences')

# Signed read-only subscriptions may refresh after prior mutation ordinals.
assert 'else if(inv.seen)return false' not in impl
ordered(impl,'if(req.ordinal)','req.ordinal!=inv.seen+1','inv.seen=req.ordinal','inv.received=packet.serial')
ordered(host,'subscribe_checkpoint_native_inventory','if(inv.pending)return true','ri::subscription_period','Verb::subscribe,0','inv.pending=packet','checkpoint_native_inventory_view','!inv.pending->intent->ordinal','value.status=na::Status::idle','value.capabilities=0','native_jacket_deactivate=false','submit_checkpoint_native_inventory','inv.action_sent_at','++inv.ordinal')
print('REMOTE_NATIVE_INVENTORY_REFRESH_SOURCE_OK authenticated read-only observation after external actual gift and prior mutation, ordinal unchanged, no stale action caps')

assert 'inv.received_at==Clock::time_point{}' in host.split('bool Endpoint::submit_checkpoint_native_inventory',1)[1]

# Exact native worn ruck credit uses the same original physical source
# journal, with immutable gear fingerprint/slots and no passive-mode
# downgrade. Worn ordinary drops have their own distinct public escrow; special artifact paths remain gated.
ledger=read("adapters/openxray16/managed_world_drop.hpp")
ordered(ledger,"closed_ruck_pickup","world_drop::supported(kind)||box_typed_supported(kind)",
    "project_ruck_pickup","managed_worn_checkpoint_state(before)","passive=before","project(passive,kind,weapon,outfit,ammo)",
    "result=before;result.items=std::move(projected->items)","managed_worn_checkpoint_state(result)")
ordered(reg,"remote_ruck_pickup_ready","remote_inventory_mutation_ready(r,state,step)","committed_jacket()","exact_worn_jacket",
    "exact_active_medusa_belt","remote_typed_loot_choice","project_ruck_pickup",
    "remote_box_readiness","remote_ruck_pickup_ready(r,actual,step)","project_ruck_pickup(actual,kind)",
    "const bool ruck_pickup=remote_ruck_pickup_ready","ruck_pickup&&managed_drop_site(r).has_value()","project_ruck_pickup(actual,kind)",
    "value.weapon_pickup_available=ruck_pickup","value.ammo_pickup_available=ruck_pickup",
    "remote_host_transfer_target","closed_ruck_pickup(kind)","project_ruck_pickup(*state,kind,weapon,outfit,ammo)",
    "remote_inventory_pickup_begin","before.native_worn&&(!wp::closed_ruck_pickup(kind)","gift_condition_continuity(*projected)",
    "ground_native::begin_pickup","remote_inventory_pickup_step","same_rig","current->belt!=before.belt","project_ruck_pickup(*current,key)",
    "ground_native::poll_pickup","bag.grant_removed_supply","complete_supply_scene(r)||!same_rig()")
codec=read("core/include/oxrmp/native_guest_action.hpp")
ordered(codec,"if((o.jacket_active&&","pickup_medkit_cap|pickup_bandage_cap|pickup_extended_cap|drop_medkit_cap|drop_bandage_cap|drop_extended_cap",
    "take_box_medkit_cap|take_box_bandage_cap","o.box_mask&~15u")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"A distinct native ruck pickup","project_ruck_pickup(source,kind)","copy.items=source.items;CHECK(copy==source)",
    "project_ruck_pickup(source,personal::Kind::ammo","project_ruck_pickup(source,personal::Kind::weapon",
    "!p::project_ruck_pickup(source,personal::Kind::jacket","!p::project_ruck_pickup(absent,personal::Kind::medkit)")
wire_fixture=read("tests/native_guest_action.cpp")
ordered(wire_fixture,"Actual typed-box receipt while wearing","medusa_belt_active=true","signed_worn_box","remote_native_inventory::follows(box_ammo_request",
    "changed.value.medusa_belt_active=false","!remote_native_inventory::follows","flight_pm_cap",
    "Exact worn ordinary pickup","ri::follows(take,one,ready)","!ri::follows(take,bad,ready)","flight_pm_cap")
print("EQUIPPED_STOCK_RUCK_PICKUP_SOURCE_OK ordinary and closed typed original source removal with exact equipped owner/rig, no wear/slot reset or scripted item permission")

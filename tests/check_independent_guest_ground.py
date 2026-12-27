"""Source-only regression: one exact native shared ordinary supply transfer at a time."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16';n=r/'net/src'
def rd(base,name):return (base/name).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
wire=rd(n,'native_guest_action_impl.inc')
predicate=wire.split('static bool independent_supply_world_verb(',1)[1].split('bool action_private_current',1)[0]
for token in ('Verb::pickup_medkit','Verb::pickup_bandage','Verb::drop_medkit','Verb::drop_bandage','na::extended_verb','na::box_verb','na::expanded_box_verb','Verb::pickup_jacket','Verb::pickup_echo','Verb::pickup_medusa'):
    assert token in predicate,token
for token in ('jacket_verb','echo_verb','medusa_verb','combat_verb','world_verb','Verb::drop_jacket','Verb::drop_echo','Verb::activate_echo'):
    assert token not in predicate,token
ordered(wire,'action_private_current','other==peer','independent_supply_world_verb','action_ground_current','action_private_current','row.first!=peer','action_ground_current(peer,p,now)','action_extended_mask')
ordered(wire,'action_verb_current','independent_supply_world_verb','action_ground_current','action_shared_single_current')
net=rd(n,'native_guest_action_endpoint.inc')
ordered(net,'set_native_guest_action_host','independent_ground','pickup_medkit_cap','pickup_bandage_cap','drop_medkit_cap','drop_bandage_cap','take_box_medkit_cap','take_box_bandage_cap','ScopeStamp','Mode::private_ground','action_private_current')
for name in ('set_native_guest_extended_supply_host','set_native_guest_expanded_boxes_host'):
    assert '!p_->action_ground_current' in net.split(name,1)[1].split('\n}',1)[0],name
reg=rd(a,'managed_medkit_registry.inc')
ordered(reg,'private_ground_operation','Verb::pickup_medkit','Verb::pickup_bandage','Verb::drop_medkit','Verb::drop_bandage','Verb::take_box_medkit','Verb::take_box_bandage','Verb::pickup_jacket','Verb::pickup_echo','Verb::pickup_medusa','extended_verb','expanded_box_verb')
ordered(reg,'stamp_independent_actions','managed_world_ordinary_drop_available','managed_extended_drop_ready','set_native_guest_action_host','set_native_guest_extended_supply_host(lease,ground,extended_drop)','set_native_guest_expanded_boxes_host(lease,boxes)','set_native_guest_jacket_host(lease,jacket)','set_native_guest_echo_host(lease,echo)','set_native_guest_medusa_host(lease,medusa)')
ordered(reg,'managed_independent_ground_poll','managed_action_context','verified_managed_motion_scope','acknowledged_motion','same(retained)','key_matches','poll_managed_ground_drop','poll_managed_ground_pickup','world_drop_outcome','managed_medkit_inventory','count_kind(*state','matches_verb','action_receipt=outcome')
lane=reg.split('void managed_independent_medicine_frame(',1)[1].split('void managed_action_frame(',1)[0]
ordered(lane,'private_medicine_party','private_medicine_ready','private_ground_operation','managed_world_ordinary_drop_available','managed_medicine_custody_current','begin_managed_world_drop','begin_managed_box_pickup','begin_managed_world_pickup','managed_guest_ground_drop_ticket','managed_guest_ground_pickup_ticket','independent_ground.emplace','drop_pending=true')
for token in ('consume_managed_discharge','managed_echo_scan','begin_managed_npc'):
    assert token not in lane,token
pending=rd(a,'pending_inventory_native.inc')
ordered(pending,'ground_pickup_ticket','view_life_.same(owner)','bag_life_.same(bag)','bool(pickup_->box)!=box','pickup_->kind','pickup_->bag.same(bag)','retirement_activity','poll_ground_pickup','wp::same','poll_pickup(exact)')
ordered(pending,'ordinary_drop_available','ordinary_ground_available','NativeSupply::config(kind)','ground_drop_ticket','view_life_.same(owner)','bag_life_.same(bag)','drop_->key.kind!=kind','drop_->key.bag.same(bag)','retirement_activity','owns_awaiting','poll_ground_drop','wd::same','poll_drop(exact)')
state=rd(a,'native_guest_registry.hpp');assert 'std::variant<pending_inventory::PickupKey,pending_inventory::DropKey>' in state
assert 'key.index()!=b.key.index()' in state
print('INDEPENDENT_GUEST_GROUND_SOURCE_OK exact ordinary stock pickup, direct promotion and inert box transfer; serialized retained source keys, one-owner count receipt and closed other world lanes')

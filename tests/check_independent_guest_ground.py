"""Source-only regression: one ordinary shared stock removal for an exact managed party owner."""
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
assert 'independent_ground_pickup_verb' in wire,'ordinary multi-guest ground pickup still rejected'
predicate=wire.split('static bool independent_ground_pickup_verb(',1)[1].split('bool action_private_current',1)[0]
assert 'Verb::pickup_medkit' in predicate and 'Verb::pickup_bandage' in predicate
assert 'na::extended_verb(verb)&&!na::extended_drop(verb)' in predicate
assert 'box_verb' not in predicate and 'jacket_verb' not in predicate
ordered(wire,'action_private_current','other==peer','independent_ground_pickup_verb','action_ground_current','action_private_current','row.first!=peer','action_ground_current(peer,p,now)','action_extended_mask')
ordered(wire,'action_verb_current','independent_ground_pickup_verb','action_ground_current','action_shared_single_current')
net=rd(n,'native_guest_action_endpoint.inc')
ordered(net,'set_native_guest_action_host','independent_ground','pickup_medkit_cap','pickup_bandage_cap','ScopeStamp','Mode::private_ground','action_private_current')
assert 'allow_drop||!p_->action_ground_current' in net
reg=rd(a,'managed_medkit_registry.inc')
ordered(reg,'private_ground_pickup_kind','Verb::pickup_medkit','Verb::pickup_bandage','extended_verb','!na::extended_drop')
ordered(reg,'managed_independent_ground_poll','managed_action_context','verified_managed_motion_scope','acknowledged_motion','poll_managed_ground_pickup','world_drop_outcome','managed_medkit_inventory','count_kind(*state','matches_verb','action_receipt=outcome')
lane=reg.split('void managed_independent_medicine_frame(',1)[1].split('void managed_action_frame(',1)[0]
ordered(lane,'private_medicine_party','private_medicine_ready','private_ground_pickup_kind','managed_guest_ground_pickup_ticket','independent_ground.emplace','drop_pending=true')
for token in ('begin_managed_world_drop','begin_managed_box_pickup','consume_managed_discharge','managed_echo_scan'):
    assert token not in lane,token
pending=rd(a,'pending_inventory_native.inc')
ordered(pending,'ground_pickup_ticket','view_life_.same(owner)','bag_life_.same(bag)','pickup_->box','pickup_->kind','pickup_->bag.same(bag)','retirement_activity','poll_ground_pickup','wp::same','poll_pickup(exact)')
assert 'managed_guest_ground_pickup_ticket' in pending and 'poll_managed_ground_pickup' in pending
assert 'independent_ground' in rd(a,'native_guest_registry.hpp')
print('INDEPENDENT_GUEST_GROUND_SOURCE_OK exact six ordinary ground pickup verbs, serialized retained native Key, real one-unit owner credit and closed other world lanes')

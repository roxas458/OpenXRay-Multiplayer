"""Source oracle for real pinned ENet reliable queue, bounded probe priority."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
# Pinned ENet distinguishes unsent reliable payload from outgoingCommands.
header=r/'net/src/probe_reliable_budget.hpp'
assert header.is_file(), 'missing actual ordered reliable queue budget'
b=header.read_text();p=(r/'net/src/dropin_impl.inc').read_text()
a=(r/'net/src/native_guest_actor_endpoint.inc').read_text();d=(r/'net/src/native_guest_dialogue_impl.inc').read_text();q=(r/'net/src/native_guest_action_impl.inc').read_text()
assert 'outgoingSendReliableCommands' in b and 'sentReliableCommands' in b and 'outgoingCommands' in b and 'reliableDataInTransit' in b
assert 'outgoingReliableSequenceNumber' in b and 'reliableSequenceNumber' in b and 'fragmentLength' in b
assert 'Lane::scene' in b and 'Lane::pose' in b and 'Lane::control' in b
assert 'probe_scene_room(peer)' in p and p.index('flush_native_guest_action(peer,m,now)')<p.index('flush_native_guest_dialogue(peer,m,now)')<p.index('flush_npc(peer,m,now)')
assert 'probe_pose_room' in a and 'probe_control_room' in a and 'managed_action.response' in a and 'dialogue.response' in a
assert 'probe_control_room' in d and 'probe_pose_room' in d and 'probe_control_room' in q
assert '1800' in q and 'native_guest_view_ttl' in q
# A bounded room miss is a defer, not an emitted/consumed row or a disconnect.
for name in ('observer_journal_impl.inc','npc_scene_impl.inc','corpse_scene_impl.inc','native_npc_identity_impl.inc'):
    assert 'probe_scene_room(peer)' in (r/'net/src'/name).read_text(), name
print('PROBE_RELIABLE_PRIORITY_SOURCE_OK actual ENet queues, bounded scene/pose/control, priority receipts')

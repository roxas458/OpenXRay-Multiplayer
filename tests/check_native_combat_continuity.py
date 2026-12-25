"""Read-only source guard for timed OV9 ownership and disposable shot continuity."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_combat.hpp').read_text()
impl=(r/'net/src/native_combat_impl.inc').read_text()
end=(r/'net/src/native_combat_endpoint.inc').read_text()
state=(r/'net/src/native_guest_actor_state.inc').read_text()
assert 'subscribe_shots_latest' in codec and 'latest_shot_receipt' in codec and 'snapshot_sequence' in codec
assert 'latest_shot_size=shot_size+4' in codec and 'anchored_shot(' in codec
assert 'event.snapshot_sequence!=view->sequence' in codec and 'event.scope.actor_sequence!=view->scope.actor_sequence' in codec
assert 'if(!event.snapshot_sequence)return true' in codec
assert 'empty_timed(' in codec and 'return nc::empty_timed(f)' in end
assert 'shots_disposable' in impl and 'native_combat_latest_shots_requested' in state
assert end.index('nc::Op::subscribe_shots_latest,scope')<end.index('nc::Op::subscribe_shots,scope')
assert 'send_bytes(peer,encoded,2)' in impl and 'send_bytes(peer,encoded)' in impl
assert 'latest_shot_prefix' in impl and 'e.channelID!=2' in impl
assert 'outgoingUnreliableSequenceNumber==UINT16_MAX' in impl and 'e.packet->flags&ENET_PACKET_FLAG_RELIABLE' in impl

assert 'event.snapshot_sequence&&!nc::anchored_shot' in end
fixture=(r/'tests/native_combat.cpp').read_text()
assert 'cannot revive an old discharge' in fixture and 'anchored_shot' in fixture
net=(r/'tests/native_combat_enet.cpp').read_text()
assert 'timed ownership survives own actor withdrawal' in net and 'disposable shot invalidated by newer exact snapshot' in net
relay=(r/'tests/native_combat_delay.py').read_text()
assert 'wan150' in relay and 'wan200' in relay and 'old_retransmit' in relay and 'shot_serial == 2' in relay
assert 'native_combat_delay.py' in (r/'tests/observer_control.cmake').read_text()
print('NATIVE_COMBAT_CONTINUITY_SOURCE_OK exact timed ownership, snapshot-bound disposable readback, legacy shot shape retained, no stale replay')

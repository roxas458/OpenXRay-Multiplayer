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
assert end.index('nc::Op::subscribe_shots_latest,nc::Op::subscribe_shots')<end.index('native_combat_retry.due(op,now)')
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

# Source continuity: the live ticket pumps the bounded read-only retry; an
# actual matching accepted snapshot/shot observation ends its own lane, not
# simply a successfully queued send. Duplicate host negotiation has no old
# event replay and cannot reset an established cursor or downgrade.
assert 'class SubscribeRetry final' in codec and 'a.count<4' in codec and 'now-a.at>=700' in codec
assert 'native_combat_retry.sent(op,now)' in end and 'native_combat_retry.observe(f->op)' in impl
assert 'native_combat_retry.observe(latest?nc::Op::latest_shot_receipt:nc::Op::shot_receipt)' in impl
assert 'native_combat_retry={}' in state
assert '!stage.shots_requested' in impl and '!stage.shots_disposable' in impl
assert 'if(!combat_sent_)' not in (r/'adapters/openxray16/static_surface_ticket.hpp').read_text()
assert 'socket_->request_native_combat(offer_,local,grant);' in (r/'adapters/openxray16/static_surface_ticket.hpp').read_text()
assert 'old_peer.due(nc::Op::subscribe_timed,10000)' in fixture and 'retry.observe(nc::Op::snapshot)' in fixture

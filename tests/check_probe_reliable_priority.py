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
assert 'probe_scene_room(peer)' in p
scheduler=r/'net/src/probe_scene_schedule.hpp'
assert scheduler.is_file(), 'missing per-subscriber observation scheduler'
s=scheduler.read_text()
assert 'while(visited<Count&&writable())' in s and 'next_=(next_+1)%Count' in s
assert s.index('if(!visit(next_))return false')<s.index('next_=(next_+1)%Count')
flush=p[p.index('void flush_probes('):]
assert flush.index('flush_native_guest_action(peer,m,now)')<flush.index('flush_native_guest_dialogue(peer,m,now)')<flush.index('m.presentation.run(writable,flush_scene)')
assert flush.index('if(managed&&writable()&&!flush_observer_journal(peer,m,now))')<flush.index('m.presentation.run(writable,flush_scene)')
assert 'x.presentation={};' in p and 'if(m.native_guest_capable)' in flush
assert 'switch(static_cast<probe_scene_schedule::Stream>(slot))' in flush
for lane in ('entity','camera','host_preview','observer_journal','companion','visual','corpse','npc','identity','ground','atmosphere','combat','perception'):
    assert f'case probe_scene_schedule::Stream::{lane}:' in flush, lane
assert 'for(std::size_t slot=0;slot<probe_scene_schedule::count&&writable();++slot)' in flush # legacy order retained
fixture=(r/'tests/probe_reliable_priority.cpp').read_text()
assert 'one remaining bulk slot' in fixture and 'presentation.run(' in fixture and 'observed_lanes' in fixture
assert 'probe_pose_room' in a and 'probe_control_room' in a and 'managed_action.response' in a and 'dialogue.response' in a
assert 'probe_control_room' in d and 'probe_pose_room' in d and 'probe_control_room' in q
action_codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
assert 'request_ttl_ms(a.pending->verb)' in q and 'combat_verb(v)?250u:1800u' in action_codec and 'native_guest_view_ttl' in q
# A bounded room miss is a defer, not an emitted/consumed row or a disconnect.
for name in ('observer_journal_impl.inc','corpse_scene_impl.inc'):
    assert 'probe_scene_room(peer)' in (r/'net/src'/name).read_text(), name
for name in ('npc_scene_impl.inc','native_npc_identity_impl.inc'):
    text=(r/'net/src'/name).read_text()
    budget=text.index('if(!probe_scene_room(peer,bytes.size()))break;')
    assert budget<text.index('if(!send_bytes(peer,bytes))',budget),name
# Dedicated checkpoint-native journal/markers/watch all share channel zero.
# A real failed enqueue must preserve that exact member's next turn.
read=(r/'net/src/checkpoint_read_schedule.hpp').read_text()
transport=(r/'net/src/checkpoint_transfer_impl.inc').read_text()
j=(r/'net/src/checkpoint_native_journal_impl.inc').read_text()
m=(r/'net/src/checkpoint_native_markers_impl.inc').read_text()
w=(r/'net/src/checkpoint_dialogue_watch_impl.inc').read_text()
assert 'checkpoint_read_schedule::Rotation read_schedule;' in transport
assert 'if(result==Step::error)return false;' in read
assert read.index('if(result==Step::blocked)return true;')<read.index('next_=(next_+1)%count;')
f=transport.split('auto& native=row.native;',1)[-1]
for critical in ('flush_checkpoint_pending_link','flush_checkpoint_load_vote','flush_checkpoint_inventory','flush_checkpoint_bag','flush_checkpoint_gift',
                 'flush_checkpoint_dialogue','ct::Op::native_context_reserved','ct::Op::load_granted','ct::Op::native_confirmed'):
    assert f.index(critical)<f.index('row.control.read_schedule.run('),critical
for lane,seq in [('journal','journal_sequence'),('markers','marker_sequence'),('watch','watch.sequence')]:
    piece=f.split('case cr::Stream::'+lane+':',1)[1]
    assert piece.index('before=row.control.'+seq)<piece.index('ok=flush_checkpoint_')<piece.index('after=row.control.'+seq)
assert 'if(after!=before)return cr::Step::queued;' in f and 'return blocked?cr::Step::blocked:cr::Step::idle' in f
assert 'frame.journal->part!=observer_journal::Part::withdraw' in j
assert 'if(!sent){blocked=transport.journal_room_blocked=true;return true;}' in j
assert 'if(now<cursor.next){blocked=transport.journal_room_blocked;return true;}' in j
assert j.index('if(!sent){blocked=transport.journal_room_blocked=true;continue;}')<j.index('transport.journal_sequence+=')
assert 'else blocked=true;' in m and 'if(!sent){blocked=true;return true;}++state.sequence' in w
assert 'source.book==transport.journal_cursor.sent&&!transport.journal_cursor.active' in m
assert 'row.control.read_schedule.run' in transport
assert 'add_executable(oxrmp_probe_reliable_priority tests/probe_reliable_priority.cpp)' in (r/'CMakeLists.txt').read_text()
assert 'add_test(NAME probe_reliable_priority COMMAND oxrmp_probe_reliable_priority)' in (r/'CMakeLists.txt').read_text()
assert 'slow read pacing' in fixture and 'read_round.run' in fixture and 'acknowledgments remain withheld' in fixture
print('PROBE_RELIABLE_PRIORITY_SOURCE_OK actual ENet queues, bounded scene/pose/control, priority receipts, fair per-native-peer scene rotation')

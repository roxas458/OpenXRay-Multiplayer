#!/usr/bin/env python3
"""Check actual title/Probe handoff for a returning managed guest."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(name): return (root/name).read_text(encoding='utf-8-sig')
def ordered(source,*keys):
    at=0
    for key in keys: at=source.index(key,at)+len(key)
base=read('adapters/openxray16/managed_rejoin.hpp')
match=base[base.index('inline bool matches('):base.index('inline bool returning_group(')]
ordered(match,'candidate(', 'token==old.socket','same_baseline(', 'token.session==old.socket.session','token.peer>old.socket.peer',
        'token.serial>old.socket.serial','live.basis==old.basis','live.checksum==old.checksum')
runner=read('adapters/openxray16/static_surface_native.inc')
runner=runner[runner.index('class RejoinRunner final'):]
ordered(runner,'loading||disconnect_requested','flow_.busy()','surface_current()', 'take_surface()', 'authorize_rejoin(', 'queue(', 'retry_.queue_result(queued)', 'if(queued)', 'cancel()', 'else', 'reset_attempt()')
queue=runner[runner.index('bool queue(std::unique_ptr<Ticket>'):runner.index('bool start(CLevel&')]
# In the real stock admission function every false result precedes the
# pending frontend and event. A later exception is NOT a retryable false.
assert queue.rindex('return false;')<queue.index('pending.emplace(')<queue.index('Engine.Event.Defer(')
retry=base[base.index('class Retry final'):]
assert 'bool complete(' not in retry and 'bool queue_pending_' in retry and 'queue_attempt_==total_attempts_' in retry
ordered(retry, 'bool reserve_queue(', 'matches(*source_,candidate,live_offer)', 'last_queue_token_', 'queue_attempt_=total_attempts_', 'queue_pending_=true', 'bool queue_result(', 'queue_pending_=false', 'if(queued)clear()')

ordered(runner,'configured_binding(', 'managed_rejoin::candidate(', 'retry_.nominate(', 'returning_status(', 'retry_.attempt(', 'probe_.require_candidate(', 'flow_.start(')
ticket=read('adapters/openxray16/static_surface_ticket.hpp')
auth=ticket[ticket.index('bool authorize_rejoin('):ticket.index('bool authorize_initial_pairing(')]
ordered(auth,'current()', 'local_binding()', 'candidate(', 'matches(', 'durable_returning(', 'required_rejoin_member_=', 'retry.reserve_queue(')
probe=read('core/include/oxrmp/dropin_bootstrap.hpp')
assert 'void fence(){snapshot_.reset();slots_.clear();}' in probe
ordered(probe,'Offer o{{session_,last_.epoch,peer,++serial_}', 'slots_.emplace(')
net=read('net/src/dropin_impl.inc')
assert 'peer.id=next++' in net and 'travel_frozen||ground_blocked||!sent_ready' in net
custody=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(custody,'std::optional<personal::State> acquire(', 'borrowed_||(base_&&!same(*base_,durable))','captured_?*captured_:durable.member.state','borrowed_=true', 'bool retire(', 'captured_=audited','borrowed_=false')
native=read('adapters/openxray16/pending_inventory_native.inc')
world=native[native.index('std::optional<managed_supply::TransportWorld> live_transport_world()'):native.index('bool pristine_namespace()')]
ordered(world,'scene_serial(&Level())','native_load_serial()', '!birth||!load','host_writer_scope()', 'live.members!=std::vector<std::uint64_t>{1}', 'private_dir(transfer)', 'marker(transfer)',
        'local_lineage_for_write(false)','scene_serial(&Level())','native_load_serial()!=load','host_writer_scope()==live','result.valid()')
acquire=native[native.index('std::optional<personal::State> acquire('):native.index('bool bind_view(')]
ordered(acquire,'current_anchor(&key)', 'live_transport_world()', 'native_load_serial()==stock->stock_load', 'prepare(store', 'live_transport_world()', 'same_stock_world(', 'custody_.acquire(', 'managed_world_.emplace(')
capture=native[native.index('Capture capture(){'):native.index('void finish(bool published)')]
ordered(capture,'world_busy()', 'failed_', 'custody_.engaged()', 'active_anchor()', '!party_rollback::host_local_package()',
        '!custody_.live()', 'live_transport_world()', 'dropin_member::binding(', 'transport_rebind_capture(')
shutdown=native[native.index('void shutdown(){'):native.index('Runtime& runtime()')]
assert 'custody_={};retired_.clear();managed_world_.reset();' in shutdown
fallback=custody[custody.index('inline std::optional<personal_checkpoint_native::Capture> transport_rebind_capture('):]
ordered(fallback,'retired_source()', 'continued_transport_world(', 'resident_inventory::same(', 'load_checkpoint(', 'exact_group(', 'custody.snapshot(')
assert 'old.scene_birth==live.scene_birth' in custody and 'old.stock_load==live.stock_load' in custody and 'live.epoch>old.epoch' in custody
fixture=read('tests/pending_inventory_actions.cpp')
ordered(fixture,'wrong_load.stock_load++','!managed_supply::transport_rebind_capture(custody,old_world,wrong_load', 'exact_jacket_condition(v7.items.back()', 'v7.psy_health_bits=', 'v7_custody.retire(', 'transport_rebind_capture(v7_custody,old_world,new_transport', '!managed_supply::transport_rebind_capture(v7_custody,old_world,wrong_load')
print('MANAGED_TRANSPORT_REBIND_SOURCE_OK audited detached custody only, identical native scene/world/stock-load and later host epoch')
print('MANAGED_RETURNING_SOURCE_OK same-live exact new Probe, durable member and actual retired bag; no Ready')

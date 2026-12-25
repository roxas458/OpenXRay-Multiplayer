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
ordered(runner,'loading||disconnect_requested','flow_.busy()','surface_current()', 'take_surface()', 'authorize_rejoin(', 'queue(')
ordered(runner,'configured_binding(', 'managed_rejoin::candidate(', 'durable_returning(', 'retry_.attempt(', 'probe_.require_candidate(', 'flow_.start(')
ticket=read('adapters/openxray16/static_surface_ticket.hpp')
auth=ticket[ticket.index('bool authorize_rejoin('):ticket.index('bool authorize_initial_pairing(')]
ordered(auth,'current()', 'local_binding()', 'candidate(', 'matches(', 'durable_returning(', 'required_rejoin_member_=', 'retry.complete(')
probe=read('core/include/oxrmp/dropin_bootstrap.hpp')
assert 'void fence(){snapshot_.reset();slots_.clear();}' in probe
ordered(probe,'Offer o{{session_,last_.epoch,peer,++serial_}', 'slots_.emplace(')
net=read('net/src/dropin_impl.inc')
assert 'peer.id=next++' in net and 'travel_frozen||ground_blocked||!sent_ready' in net
custody=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(custody,'std::optional<personal::State> acquire(', 'borrowed_||(base_&&!same(*base_,durable))','captured_?*captured_:durable.member.state','borrowed_=true', 'bool retire(', 'captured_=audited','borrowed_=false')
print('MANAGED_RETURNING_SOURCE_OK same-live exact new Probe, durable member and actual retired bag; no Ready')

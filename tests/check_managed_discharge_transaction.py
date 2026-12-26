#!/usr/bin/env python3
"""Read-only source guard for one genuine current stock receiver transaction."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
def read(p):return p.read_text(encoding='utf-8-sig')
def between(s,x,y):return s[s.index(x):s.index(y,s.index(x))]
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)
p=a/'managed_guest_discharge_native.inc'
assert p.is_file(),'missing actual composite stock receiver transaction'
transaction=read(p)
ordered(transaction,'OXRMP_ManagedDischarge(','impact->transaction_.same(tx)','TargetReceiver::prepare(','TargetReceiver::reserve(','TargetReceiver::apply(','new managed_projectile::GuestDischargeReceipt','settle(std::move(receipt))','TargetReceiver::current(','TargetReceiver::attribution_stamp(','managed_attribution_commit(','DischargeStatus::applied')
execute=transaction[transaction.index('static DischargeOutcome execute('):]
ordered(execute,'if(allow_flight)','probe_guest_target(source,bullet)','source_current()','return flight(','OXRMP_ManagedDischarge(')
# No fallback after the actual stock ObjectHit attempt (its material RNG
# must not run again). The earlier read-only probe selects the new lane.
assert 'return flight(' not in execute[execute.index('OXRMP_ManagedDischarge('):]
assert 'GE_HIT' not in transaction and '.FireTrace(' not in transaction
ledger=read(a/'managed_guest_attribution.hpp');ordered(ledger,'struct Source','transaction','transaction.alive()','transaction.same(x.transaction)')
ordered(ledger,'bool enter_native_mutation(','matches_unlocked','mutating=true','bool cancel(','pending_->mutating','std::optional<Receipt> commit(','!pending_->mutating','snapshot_.entries.push_back','std::optional<Fault> fault_committed(')
rollback=read(a/'party_rollback_runtime.inc');ordered(rollback,'managed_attribution_begin(','managed_discharge_custody_current(source.transaction)','ledger().begin(','managed_attribution_commit(','managed_discharge_custody_current(source.transaction)','ledger().commit(')
assert 'managed_guest_attribution::ledger().cancel(attempt)' in rollback
assert 'managed_guest_attribution::ledger().fault_committed(receipt,source)' in rollback
receiver=read(a/'managed_projectile_native.hpp');ordered(receiver,'static managed_projectile::MutantCommit apply(','enter_native_mutation(','OXRMP_CommitGuestCondition(','entity->set_health(','#include "managed_guest_discharge_native.inc"')
assert 'managed_attribution_ready(' in rollback, 'actual fire must require previously armed exact shared checkpoint'
ready=between(rollback,'bool managed_attribution_ready(', 'std::optional<managed_guest_attribution::Attempt> managed_attribution_begin(')
ordered(ready,'observer_owner()','loaded_lineage.kind','lease.offer()','offer.base==r.package->base','managed_checkpoint_ready(','ledger().ready(')
assert 'managed_attribution_ready(member,lease)' in between(rollback,'managed_attribution_begin(', 'managed_attribution_commit(')
gate=between(read(a/'host_only_rollback.hpp'),'bool managed_checkpoint_ready(', 'std::optional<ConfirmedDeath> take_death(')
ordered(gate,'positive_','owner_->same(owner)','armed_->candidate.managed_supplies','armed_->candidate.package.base==base','matching_binding(armed_->member.key,member)')
assert 'local_checkpoint(' not in gate and 'native_source(' not in gate, 'no save-file rehash each Registry frame'
print('MANAGED_DISCHARGE_TRANSACTION_SOURCE_OK sealed stock impact, exact active magazine journal, stable target damage, full settlement then ledger, no retry')

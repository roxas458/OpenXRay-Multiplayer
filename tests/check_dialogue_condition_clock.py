#!/usr/bin/env python3
"""Keep the live native condition clock separate from immutable dialogue assets."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(name): return (r/name).read_text()
model=read('adapters/openxray16/typed_stock_quest.hpp')
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
asset=model[model.index('inline bool same_visit_assets('):model.index('inline bool same_visit_definition(')]
for exact in ('a.items==b.items','a.money==b.money','a.hand==b.hand','a.outfit==b.outfit','a.detector==b.detector','a.wounds.has_value()==b.wounds.has_value()','a.metabolism.has_value()==b.metabolism.has_value()','a.psy_health_bits.has_value()==b.psy_health_bits.has_value()','pending_inventory::managed_state(a)','pending_inventory::managed_state(b)'):
    assert exact in asset,exact
visit=model[model.index('inline bool same_visit_definition('):model.index('inline bool delivered_bags(')]
for exact in ('same_visit_assets(old.before,fresh.before)','same_visit_assets(old.after,fresh.after)','managed_supply::debit::valid(old)','managed_supply::debit::valid(fresh)','same_definition(rebased,b)','a.host==b.host','a.counterparty==b.counterparty','a.guest.modify_frame==b.guest.modify_frame','a.guest.items==b.guest.items'):
    assert exact in visit,exact
same=graph[graph.index('inline bool same(const Frame&'):graph.index('struct Choice')]
assert 'tq::same_visit_bags(a.bags,b.bags,a.scope)' in same and 'tq::same_visit_definition(d,it->second)' in same
assert 'a.eligible!=b.eligible' in same and 'a.reviewed!=b.reviewed' in same and 'a.info_reads!=b.info_reads' in same
assert 'result.quest=spoken->second' in graph and 'result.quest=response->second' in graph and 'frame_=f;' in graph
handoff=model[model.index('inline bool delivered_bags('):model.index('struct Snapshot')]
assert 'expected->guest.modify_frame=current.guest.modify_frame' in handoff and 'same_visit_bags(*expected,current,s)' in handoff
# Full actual snapshots still required in the immediate owner-frame gates.
snapshot=model[model.index('inline bool same_snapshot('):model.index('using Clock=')]
assert 'same_definition(a.definition,b.definition)' in snapshot and 'a.bags==b.bags' in snapshot
assert 'inflight_->delivered=current' in model and '!(*base==bags)' in model and 'expected&&*expected==bags' in model
native=read('adapters/openxray16/typed_stock_native.inc')
assert 'Snapshot' in native and 'receipt=gate().take(staged->token,terminal.proof,Clock::now())' in native
assert '!(gb==bag(*confirmed_actor,&confirmed->scope))' in native
fixture=read('tests/typed_stock_quest.cpp')
for phrase in ('same_visit_definition(compound.definition,later_visit.definition)','!tq::same_snapshot(compound,later_visit)','!tq::delivered_bags(compound.definition,compound.scope,compound.bags,lost_condition)','!paid_handoff.claim_reward(*combined_receipt,compound.scope,done,later_credit_bag)'):
    assert phrase in fixture,phrase
graph_fixture=read('tests/stock_dialogue_graph.cpp')
assert 'sd::same(conditioned,ticked)' in graph_fixture and 'pay.frame()->bags==ticked.bags' in graph_fixture
assert '!sd::same(conditioned,changed_visit)' in graph_fixture
print('DIALOGUE_CONDITION_CLOCK_SOURCE_OK same original visit+assets, live condition only across frames, fresh full snapshot before actual mutation')

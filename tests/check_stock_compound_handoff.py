#!/usr/bin/env python3
"""One original multi-info completion and exact physically delivered NPC item."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
def ordered(source,*keys):
    p=0
    for k in keys:p=source.index(k,p)+len(k)
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert '(d.item_payment&&d.kind!=Kind::finish)' in model and 'compound&&(story||d.kind==Kind::grant||d.symbolic_effect||' in model
assert '(inflight_->before.definition.item_payment||inflight_->shared_host_item)&&!handoff_ready(r)' in model and '*base==bags&&transition' in model
assert '((b.definition.outcome_source||b.definition.conjunction_source)&&!inflight_->progress_confirmed)' in model
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert '(!n->action.empty()&&(!d.conjunction_source||(!d.reward&&!d.item_payment)))' in graph
native=read('adapters/openxray16/typed_stock_native.inc')
preflight=native[native.index('bool handoff_outputs_preflight('):native.index('bool story_roots_unchanged(')]
assert '(!d.outcome_source&&!d.conjunction_source)' in preflight
assert 'current_story_source(d.give_info)==d.conjunction_source' in preflight and 'current_story_additions(d)' in preflight
assert 'rows->size()+1+d.story_additions.size()+outcome_count(d)' in preflight
inspect=native[native.index('std::optional<GraphInspection> inspect_graph('):native.index('void quarantine(')]
ordered(inspect,'stock_script_shape::review','sequence_credit','sequence_handoff','handoff_supply(*shape)','sequence_action','derive_story_sequence','sequence_action&&(!d->conjunction_source||d->kind!=Kind::finish)','pending_inventory::managed_debit_plan','ground_native::npc_receiver','d->item_payment=ItemPayment','projected_bags')
recheck=native[native.index('bool recheck_handoff_source('):native.index('bool poisoned()')]
ordered(recheck,'metadata::loaded_graph','reads!=p.visit.info_reads','stock_script_shape::review','exact_handoff_action','derive_story_sequence','derive_info','fresh->item_payment=d.item_payment;fresh->reward=d.reward','tq::same_definition(*fresh,d)')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'gate().handoff_ready(receipt)','exact_handoff_action','gate().prepare_progress','EffectWindow effect','story->OnReceiveInfo(flag.c_str())','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','gate().confirm_progress','exact_handoff_action','gate().claim_reward','gate().finish')
assert execute.count('SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')==1
poll=native[native.index('bool waiting_handoff_output_queue('):native.index('bool conversation_update_managed(')]
assert '(!old.definition.outcome_source&&!old.definition.conjunction_source)' in poll
personal=poll[poll.index('const auto checked=handoff()->remote?'):]
assert 'gate().claim_shared_handoff' in poll
ordered(personal,'managed_npc_handoff_poll','WorldStatus::applied','recheck_handoff_source','handoff_outputs_preflight','gate().claim_handoff','execute(&handoff()->terminal','managed_npc_handoff_finish')
fixture=read('tests/typed_stock_quest.cpp')
for phrase in ('group_handoff_paid','group_handoff_frame','group_handoff_receipt','group_handoff_partial','group_handoff_no_credit','group_handoff_progress'):
    assert phrase in fixture,phrase
metadata_fixture=read('tests/native_typed_stock_metadata.cpp')
assert 'compound_handoff_native' in metadata_fixture and 'm::loaded_graph(actual,*loaded_handoff_group)' in metadata_fixture
shape_fixture=read('tests/native_stock_script_shape.cpp')
assert 'stock_fixture.handoff_reward' in shape_fixture and 'stock_fixture.handoff_extra_effect' in shape_fixture
print('STOCK_COMPOUND_HANDOFF_SOURCE_OK exact original group terminal/physical NPC receipt/full flags then optional currency; no action replay')

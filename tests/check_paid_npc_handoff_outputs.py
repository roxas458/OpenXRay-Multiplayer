#!/usr/bin/env python3
"""One actual delivered item then the original stock terminal outputs then currency."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
def ordered(source,*keys):
    p=0
    for k in keys:p=source.index(k,p)+len(k)
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert '(d.item_payment&&d.kind!=Kind::finish)' in model
prepare=model[model.index('bool prepare_progress('):model.index('bool confirm_progress(')]
assert '(inflight_->before.definition.item_payment||inflight_->shared_host_item)&&!handoff_ready(r)' in prepare
confirm=model[model.index('bool confirm_progress('):model.index('void cancel_pending(')]
ordered(confirm,'const auto& b=inflight_->before','const auto* base=&b.bags','b.definition.item_payment','handoff_ready(r)','inflight_->delivered','*base==bags','transition','progress_delta','progress_confirmed=true')
claim=model[model.index('std::optional<MintReward> claim_reward('):model.index('bool prepare_progress(')]
assert '((b.definition.outcome_source||b.definition.conjunction_source)&&!inflight_->progress_confirmed)' in claim
native=read('adapters/openxray16/typed_stock_native.inc')
preflight=native[native.index('bool handoff_outputs_preflight('):native.index('void poll_handoff(')]
for phrase in ('current_outcome_sources(d,story,false)','progress_before(d,*flags)','outcome_count(d)','stock_story_queue_idle(story)','waiting_handoff_output_queue','matches_delivery','native_guest_dialogue_deferred(lease)','nd::same_request'):
    assert phrase in preflight,phrase
begin=native[native.index('static ConversationResult choose_checked('):native.index('ConversationResult conversation_begin(')]
ordered(begin,'if(terminal.proof.definition.item_payment)','handoff_outputs_preflight','handoff().emplace','gate().begin_handoff','managed_npc_handoff_begin')
poll=native[native.index('void poll_handoff('):native.index('bool conversation_update_managed(')]
personal=poll[poll.index('const auto checked=handoff()->remote?'):]
assert 'gate().claim_shared_handoff' in poll
ordered(personal,'managed_npc_handoff_poll','WorldStatus::applied','waiting_handoff_output_queue','recheck_handoff_source','waiting_handoff_output_queue','handoff_outputs_preflight','gate().claim_handoff','execute(&handoff()->terminal','managed_npc_handoff_finish','stock_quest::refresh_canonical_journal','nd::Status::committed')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'gate().handoff_ready(receipt)','outcome_preflight_failure','current_outcome_sources(d,*story,false)','gate().prepare_progress','EffectWindow effect','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','metadata::exact_info_appends','gate().confirm_progress','gate().claim_reward','gate().finish')
assert execute.count('SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')==1
assert 'TransferInfo(signal' not in execute
fixture=read('tests/typed_stock_quest.cpp')
for phrase in ('handoff_outputs_receipt','handoff_outputs_partial','handoff_outputs_paid','handoff_outputs_before','handoff_outputs_final','!handoff_outputs_gate.prepare_progress','!handoff_outputs_gate.claim_reward'):
    assert phrase in fixture,phrase
print('PAID_NPC_HANDOFF_OUTPUTS_SOURCE_OK original actual NPC receipt first, one stock terminal list, complete exact native receipt before one reward')

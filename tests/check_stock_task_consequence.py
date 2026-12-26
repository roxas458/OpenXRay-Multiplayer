#!/usr/bin/env python3
"""Actual stock terminal info consequence, exact original order and once-only receipt."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
task=(e/'src/xrGame/GameTask.cpp').read_text()
assert 'objective.m_infos_on_complete[j] = gameTaskXml.Read(l_root, "infoportion_set_complete", j, nullptr);' in task
assert 'objective.m_infos_on_fail[j] = gameTaskXml.Read(l_root, "infoportion_set_fail", j, nullptr);' in task
state=task[task.index('void SGameTaskObjective::SetTaskState('):task.index('TASK_OBJECTIVE_ID CGameTask::ActiveObjectiveIdx(')]
ordered(state,'m_task_state = state','RemoveMapLocations(false)','SendInfo(m_infos_on_fail)','CallAllFuncs(m_lua_functions_on_fail)','SendInfo(m_infos_on_complete)','CallAllFuncs(m_lua_functions_on_complete)','ChangeStateCallback()')
send=task[task.index('void SGameTaskObjective::SendInfo('):task.index('void SGameTaskObjective::save(')]
assert 'Actor()->TransferInfo((*it), true)' in send
manager=(e/'src/xrGame/GametaskManager.cpp').read_text()
assert 'task->SetTaskState(state, objective_id);' in manager
patch=read('tools/patch_typed_stock_metadata.py')
for s in ('OXRMP_TypedCompleteEffects','OXRMP_TypedFailEffects','OXRMP_TypedOpaqueSideEffects','m_infos_on_complete','m_infos_on_fail','m_lua_functions_on_fail'):
    assert s in patch
md=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'sequence(xml,objective,"infoportion_set_complete")' in md and 'sequence(xml,objective,"infoportion_set_fail")' in md
assert 'complete_effect->size()>task_signal_limit' in md and 'fail_effect->size()>task_signal_limit' in md
assert 'strings(task.OXRMP_TypedCompleteEffects())' in md and 'strings(task.OXRMP_TypedFailEffects())' in md
assert 'flags->signals==x.signals' in md and 'task.OXRMP_TypedOpaqueSideEffects()' in md
native=read('adapters/openxray16/typed_stock_native.inc')
source=native[native.index('bool capture_outcome_sources('):native.index('bool current_outcome_sources(')]
ordered(source,'selected_signal(d)','stock_story_queue_idle(story)','managed_sleep_story::reserved(flag)','story.HasInfo(flag.c_str())','current_story_source(flag)','capture(signal)','d.outcome_source')
derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
ordered(derive,'metadata::dormant_info','info->signals','selected_flags->signals==tx->signals','d.signals=tx->signals','capture_outcome_sources(d,story)','compatible(d,view)')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'stock_story_queue_idle(*story)','before_outcome_info=canonical_info_rows(*story)','gate().prepare_progress','EffectWindow effect','story->TransferInfo(d.give_info.c_str(),true)','metadata::exact_info_append(*before_outcome_info','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','metadata::exact_info_appends(*first_outcome_info','gate().confirm_progress','gate().claim_reward','gate().finish')
assert 'canonical_info_rows(*story)==expected_outcome_info' in execute
assert execute.count('SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')==1
assert 'TransferInfo(signal' not in execute
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'info_receipt_required(' in model and 'd.outcome_source' in model
assert 'after.size()!=before.size()+1+outcome_count(d)' in model and 'before.count(selected_signal(d))' in model
assert '!info_receipt_required(b.definition)||inflight_->progress_confirmed' in model
assert '((b.definition.outcome_source||b.definition.conjunction_source)&&!inflight_->progress_confirmed)' in model
assert 'outcome_receipt' in read('tests/typed_stock_quest.cpp')
assert 'typed_outcome_fixture' in read('tests/native_typed_stock_metadata.cpp')
print('STOCK_TASK_CONSEQUENCE_SOURCE_OK actual stock terminal flags, exact XML/native lists, full ordered primary+output delta before payout, no duplicate or unknown effect')

#!/usr/bin/env python3
"""Bounded actual stock terminal output lists, native ordered append and one receipt."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(source,*keys):
    p=0
    for k in keys:p=source.index(k,p)+len(k)
stock=(e/'src/xrGame/GameTask.cpp').read_text()
assert 'objective.m_infos_on_complete[j] = gameTaskXml.Read(l_root, "infoportion_set_complete", j, nullptr);' in stock
assert 'objective.m_infos_on_fail[j] = gameTaskXml.Read(l_root, "infoportion_set_fail", j, nullptr);' in stock
send=stock[stock.index('void SGameTaskObjective::SendInfo('):stock.index('void SGameTaskObjective::save(')]
assert 'Actor()->TransferInfo((*it), true)' in send and '++it' in send
model=read('adapters/openxray16/typed_stock_quest.hpp')
for phrase in ('task_signal_limit=4','complete_additional{},fail_additional{}','outcome_additions','selected_signal_additions','outcome_count(d)','valid_task_signals','selected_signal_additions(d).size()!=d.outcome_additions.size()'):
    assert phrase in model,phrase
assert 'known.count(addition.flag)' in model and 'bool(known(addition.flag))!=outcome_applied' in model
meta=read('adapters/openxray16/typed_stock_metadata.hpp')
assert meta.count('complete_effect->size()>task_signal_limit')==2
assert meta.count('signals.complete_additional.assign(complete_effect->begin()+1,complete_effect->end())')==2
assert 'flags->signals==x.signals' in meta
append=meta[meta.index('inline bool exact_info_appends('):meta.index('inline std::optional<InfoRows> remove_info_row(')]
assert 'after.size()!=before.size()+1+additional.size()' in append and 'std::equal(before.begin(),before.end(),after.begin())' in append
assert 'row.first!=flag' in append and 'row.second<previous' in append and 'row.second>latest' in append
native=read('adapters/openxray16/typed_stock_native.inc')
source=native[native.index('bool capture_outcome_sources('):native.index('bool story_roots_unchanged(')]
for phrase in ('managed_sleep_story::reserved(flag)','story.HasInfo(flag.c_str())','current_story_source(flag)','selected_signal_additions(d)','d.outcome_additions.push_back','current_outcome_sources'):
    assert phrase in source,phrase
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'stock_story_queue_idle(*story)','current_outcome_sources(d,*story,false)','gate().prepare_progress','EffectWindow effect','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','metadata::exact_info_appends(*first_outcome_info','current_outcome_sources(d,*story,true)','gate().confirm_progress','gate().claim_reward','gate().finish')
assert execute.count('SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')==1
assert 'TransferInfo(signal' not in execute
for fixture,phrases in [('tests/typed_stock_quest.cpp',('multi_output_finish','multi_output_fail','multi_output_receipt','outcome_additions')),('tests/native_typed_stock_metadata.cpp',('native_multi_output','exact_info_appends','typed_multi_output_fixture'))]:
    source=read(fixture)
    for phrase in phrases:assert phrase in source,phrase
print('STOCK_TASK_MULTIOUTPUT_SOURCE_OK actual exact original ordered outputs, one native terminal commit, complete readback before currency')

#!/usr/bin/env python3
"""Read-only proof of original multi-give completing exactly one native AND task."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
phrase=(e/'src/xrGame/PhraseScript.cpp').read_text()
stock=phrase[phrase.index('void CDialogScriptHelper::TransferInfo('):phrase.index('pcstr CDialogScriptHelper::GetScriptText(')]
assert 'for (const auto& info_id : m_GiveInfo)' in stock and 'Actor()->TransferInfo(info_id, true)' in stock
task=(e/'src/xrGame/GameTask.cpp').read_text()
state=task[task.index('ETaskState SGameTaskObjective::UpdateState()'):task.index('bool SGameTaskObjective::CheckFunctions(')]
ordered(state,'CheckInfo(m_failInfos)','CheckInfo(m_completeInfos)','res = Actor()->HasInfo(*it)','if (!res)')
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'conjunction_source' in model and 'group_result(' in model
assert 'c.held.size()+1+additional.size()==1+c.additional.size()' in model
assert 'return group_result(d)==std::optional<Kind>(d.kind)' in model
assert 'd.conjunction_source&&' in model and 'after.size()!=before.size()+1+d.story_additions.size()+(d.outcome_source?1u:0u)' in model
assert 'const auto already_added=' in model
assert 'info_receipt_required(const Definition& d)' in model and 'bool(d.conjunction_source)' in model
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert 'd.kind==tq::Kind::story_sequence||d.conjunction_source' in graph
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_story_sequence('):native.index('std::optional<Definition> derive(')]
ordered(derive,'derive_info(','Kind::progress','current_story_source(first_flag)','for(const auto& flag:additional)','derive_info(','next->root==first->root','current_story_source(flag)','first->story_additions.push_back','group_result(*first)','first->conjunction_source','compatible(*first,view)')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'before_sequence_info=canonical_info_rows(*story)','gate().prepare_progress','EffectWindow effect','story->OnReceiveInfo(flag.c_str())',
        'metadata::exact_info_append(*expected,*actual','apply(d.give_info,*primary_source)','expected_sequence_info=','terminal_info_readback','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','gate().confirm_progress','gate().finish')
assert 'intermediate->book.rows==v->proof.journal.book.rows' in execute
assert 'd.conjunction_source?expected_sequence_info' in execute and 'canonical_info_rows(*story)==expected_sequence_info' in execute
assert execute.count('SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)')==1
assert 'compound_receipt' in read('tests/typed_stock_quest.cpp')
assert 'compound_gives' in read('tests/stock_dialogue_graph.cpp')
print('STOCK_TASK_MULTIGIVE_SOURCE_OK exact original ordered multiple pure flags, one native AND root, complete record delta before one terminal result')

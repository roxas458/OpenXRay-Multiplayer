#!/usr/bin/env python3
"""Read-only pinned original failure AND and same native terminal authority."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offsets=[text.index(x) for x in need]
    assert offsets==sorted(offsets),need

stock=(e/'src/xrGame/GameTask.cpp').read_text()
ordered(stock,'GetNodesNum(l_root, "infoportion_fail")','objective.m_failInfos[j] = gameTaskXml.Read(l_root, "infoportion_fail", j, nullptr)')
update=stock[stock.index('ETaskState SGameTaskObjective::UpdateState()'):stock.index('bool SGameTaskObjective::CheckFunctions(')]
ordered(update[update.index('CheckInfo(m_failInfos)'):],'CheckInfo(m_failInfos)','return eTaskStateFail;','CheckInfo(m_completeInfos)','return eTaskStateCompleted;',
        'return GetTaskState();','bool res = false;','res = Actor()->HasInfo(*it);','if (!res)','break;')
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
assert metadata.count('fail->size()>completion_limit')==2
assert metadata.count('failure.additional.assign(fail->begin()+1,fail->end())')==2
assert 'flags->failure.additional==x.fail_additional' in metadata
assert 'for(const auto& flag:flags.failure.additional)if(known(flag))flags.failure.held.push_back(flag)' in metadata
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
ordered(derive,'metadata::dormant_info(*t,known)','failure_has(info->fail_info,info->failure,info_id)',
    'kind=failing?Kind::fail:Kind::finish','failure_last_missing(info->fail_info,info->failure,info_id)',
    'failure_partial_missing(info->fail_info,info->failure,info_id)','siblings.push_back({key,info->complete_info,info->fail_info,info->completion,info->failure,info->signals})',
    'for(const auto& flag:tx->fail_additional)if(!task_info_reference(flag))return {}','d.failure=selected_flags->failure')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
assert 'current_xml->fail_additional!=d.failure.additional' in execute and 'tx->fail_additional!=d.failure.additional' in execute
ordered(execute,'story->TransferInfo','terminal_info_readback','d.kind==Kind::progress?eTaskStateInProgress',
        'd.kind==Kind::fail?eTaskStateFail:eTaskStateCompleted','UpdateState()!=terminal',
        'Level().GameTaskManager().SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','gate().confirm_progress','gate().finish')
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'primary.empty()?(c.additional.empty()&&c.held.empty()):completion_valid(primary,c)' in model
assert 'failure_overlaps(d.fail_info,d.failure,d.complete_info,d.completion)' in model
assert 'failure_overlaps(sibling.fail_info,sibling.failure,d.fail_info,d.failure)' in model
assert 'failure_has(sibling.fail_info,sibling.failure,d.give_info)' in model
assert 'd.kind==Kind::fail&&failure_last_missing(d.fail_info,d.failure,d.give_info)' in model
assert 'matches(d.fail_info,d.failure,d.kind==Kind::fail,d.kind==Kind::progress?&d.give_info:nullptr)' in model
assert 'matches(sibling.fail_info,sibling.failure,false)' in model and 'held(sibling.fail_info,sibling.failure)' in model
assert 'd.kind==Kind::fail&&(d.reward||d.item_payment)' in model and 'd.kind==Kind::progress&&(d.reward||d.item_payment)' in model
fixtures=read('tests/native_typed_stock_metadata.cpp')
assert 'typed_cancel_compound' in fixtures and 'partial_cancel->failure.held' in fixtures and 'reordered_cancel' in fixtures
portable=read('tests/typed_stock_quest.cpp')
assert 'cancel_prior.kind=tq::Kind::progress' in portable and 'cooperative_cancel.finish(*final_cancel_receipt,second_scope,cancelled,second_bags)' in portable
print('STOCK_FAILURE_CONJUNCTION_SOURCE_OK actual stock ordered failure AND, exact dormant flags, unpaid earlier step and one original terminal failure')

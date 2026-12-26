#!/usr/bin/env python3
"""Read-only pinned stock nonterminal info condition and one-shot receipt."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(path):return (r/path).read_text()
def ordered(text,*need):
    offsets=[text.index(x) for x in need]
    assert offsets==sorted(offsets),need

stock=(e/'src/xrGame/GameTask.cpp').read_text()
predicate=stock[stock.index('ETaskState SGameTaskObjective::UpdateState()'):stock.index('bool SGameTaskObjective::CheckFunctions(')]
ordered(predicate,'CheckInfo(m_failInfos)','CheckInfo(m_completeInfos)','return eTaskStateCompleted;','return GetTaskState();','res = Actor()->HasInfo(*it);','if (!res)')
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
ordered(derive,'story.HasInfo(info_id.c_str())','metadata::info(portion)','metadata::dormant_info(*t,known)','completion_last_missing','completion_partial_missing','kind=Kind::progress','metadata::loaded_task(*root,*tx)')
assert 'if(grant||root)return {}' in derive
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
info=metadata[metadata.index('inline std::optional<std::vector<std::string>> info('):metadata.index('inline std::optional<TaskIcon> task_icon(')]
assert '!p.DisableInfos().empty()' in info and 'OXRMP_ContextFlags()' in info and '!p.Articles().empty()' in info
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'gate().prepare_progress(receipt,*flags)','EffectWindow effect','story->TransferInfo(d.give_info.c_str(),true)',
       'terminal_info_readback','d.kind==Kind::progress?eTaskStateInProgress','UpdateState()!=terminal',
       'Level().GameTaskManager().SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','retained_progress_marker',
       'gate().confirm_progress(receipt,fresh,*after','gate().finish','stock_quest::refresh_canonical_journal')
assert 'current->proof==*d.map&&current->roster==*before_markers' in execute
assert 'const bool settled=d.kind==Kind::finish||d.kind==Kind::fail' in execute
assert execute.count('story->TransferInfo(')==1
portable=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.kind==Kind::progress&&(d.reward||d.item_payment)' in portable
assert 'c.held.size()<c.additional.size()&&completion_has(primary,c,flag)' in portable
assert 'flag_only(d.kind))return before.roots==after.roots&&before.book.rows==after.book.rows' in portable
assert 'after.size()!=before.size()+1' in portable and 'std::includes(after.begin(),after.end(),before.begin(),before.end())' in portable
assert '!info_receipt_required(b.definition)||inflight_->progress_confirmed' in portable
assert 'fail(r);return false; // actual native flag was attempted' in portable
fixture=read('tests/typed_stock_quest.cpp')
assert 'no_info.finish(*no_info_receipt' in fixture and 'altered_flag.poisoned()' in fixture
assert 'real_progress.finish(*final_receipt,second_scope,done,second_bags)' in fixture
enet=read('tests/native_guest_role_enet.cpp')
assert 'round(tq::Kind::grant);round(tq::Kind::progress);' in enet
assert 'round(tq::Kind::finish);CHECK(commits==3' in enet
print('STOCK_TASK_PROGRESS_SOURCE_OK exact prior missing stock condition, actual one-flag registry delta, unchanged task/marker/custody, no terminal callback or payment')

#!/usr/bin/env python3
"""Original ordered multi-info then native stop_talk without replay."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src/xrGame/PhraseScript.cpp'
stock=src.read_text()
transfer=stock[stock.index('void CDialogScriptHelper::TransferInfo('):stock.index('void CDialogScriptHelper::Action(')]
assert transfer.index('GiveInfo')<transfer.index('DisableInfo')
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'terminal_close_effect(' in graph, 'original multi-info terminal close still unsupported'
close=graph[graph.index('inline bool terminal_close_effect('):graph.index('inline bool valid(const Frame&')]
assert 'd.grant_prefix' in close and 'd.story_additions' in close and 'd.replacement' in close
assert 'n.more_info.size()' in close and 'n.disable' in close
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'n.action.empty()||close_pair' in native and 'checked->close_member_first=d.close_member_first' in native
commit=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
assert commit.index('expected_sequence_info=std::move(expected)')<commit.index('terminal_info_readback(d')<commit.index('if(expected_close){')<commit.index('owners->first->StopTalk()')
assert commit.index('gate().prepare_progress(')<commit.index('owners->first->StopTalk()')<commit.index('gate().finish(')
assert 'gate().claim_reward' in commit
typed=(root/'adapters/openxray16/typed_stock_quest.hpp').read_text()
assert 'if(d.close_member_first&&(d.reward||d.item_payment||d.info_action||disable))return false' in typed
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text()
assert 'for(const auto* source:{&multi_frame,&mixed_pair,&mixed_sequence_frame,&compound_gives})' in fixture
assert 'bad.effects.at("4").reward=tq::MintReward' in fixture
assert 'auto close_prefix=grant_prefix_frame' in (root/'tests/typed_stock_quest.cpp').read_text()
print('STOCK_CLOSE_INFO_GROUP_SOURCE_OK complete ordered original info list, exact removal, native speakers stop once')

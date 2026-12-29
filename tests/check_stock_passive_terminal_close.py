#!/usr/bin/env python3
"""Check source-only pure original terminal close, actual owners and no task writes."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src/xrGame'
stock=(src/'InventoryOwner.cpp').read_text().split('void CInventoryOwner::StopTalk()')[1].split('bool CInventoryOwner::IsTalking()')[0]
assert 'm_pTalkPartner = NULL' in stock and 'm_bTalking = false' in stock
metadata=(root/'adapters/openxray16/typed_stock_metadata.hpp').read_text()
assert 'terminal_close=!actions->empty()&&actions->front()=="dialogs.break_dialog"&&edges->empty()' in metadata
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'n.action!="dialogs.break_dialog"||!n.next.empty()' in graph
assert 'std::map<std::string,bool> passive_closes' in graph and 'a.passive_closes!=b.passive_closes' in graph
assert 'f.effects.count(id)||member_first!=parity->at(id)' in graph
assert 'result.passive_close=closing->second' in graph and '(selected!=terminal&&(info_effect(*selected)||!selected->action.empty()))' in graph
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'frame.passive_closes.emplace(n.id,roles->at(n.id))' in native
assert 'frame.passive_closes.empty()' in native
close=native[native.index('Status execute_passive_close('):native.index('Status execute(Inspection*')]
for proof in ['stock_close_pair(', 'same_scope(exact,original.scope)', 'canonical_info_rows(*story)==info',
              'fresh->roots!=original.journal.roots', 'gb==original.bags.guest','story_markers()==markers',
              'const auto live=contact(*member,original.scope.context,confirmed->scope,registered)', 'stock_close_idle(*member,*live)']:
    assert proof in close
assert close.index('const auto owners=resolve()')<close.index('owners->first->StopTalk()')<close.index('const auto after_first=resolve()')<close.index('after_first->second->StopTalk()')<close.index('if(resolve()!=owners)')
for forbidden in ['gate().publish(', 'TransferInfo(', 'SetTaskState(', 'managed_mint_reward(', 'g_actor->StopTalk()']:
    assert forbidden not in close
choose=native[native.index('static ConversationResult choose_checked('):native.index('ConversationResult conversation_begin(')]
assert choose.index('visit.choose(')<choose.index('if(step->passive_close)')<choose.index('execute_passive_close(')<choose.index('gate().publish(')
assert 'if(step->quest||step->next||!managed_visit||!original_request)' in choose
assert 'passive_terminal' in (root/'tests/stock_dialogue_graph.cpp').read_text()
assert 'close_mixed_npc' in (root/'tests/native_typed_stock_metadata.cpp').read_text()
print('STOCK_PASSIVE_TERMINAL_CLOSE_SOURCE_OK actual exact native close, no quest flags/payout, complete owner readback')

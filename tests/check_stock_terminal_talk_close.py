#!/usr/bin/env python3
"""Verify two-speaker phrase ordering, exact managed actors and native talk outcome."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
src = Path(sys.argv[1]) / 'src/xrGame'
stock = (src / 'PhraseScript.cpp').read_text()
two = stock[stock.index('void CDialogScriptHelper::Action(\n'): ]
assert two.index('TransferInfo(') < two.index('for (const auto& action : Actions())') < two.index('lua_function(pSpeakerGO1->lua_game_object(), pSpeakerGO2->lua_game_object()')
owner = (src / 'InventoryOwner.cpp').read_text().split('void CInventoryOwner::StopTalk()')[1].split('bool CInventoryOwner::IsTalking()')[0]
assert 'm_pTalkPartner = NULL' in owner and 'm_bTalking = false' in owner and 'TalkMenu->IsShown()' in owner
assert '.def("stop_talk", &CScriptGameObject::StopTalk)' in (src / 'script_game_object_script3.cpp').read_text()
binding = (src / 'script_game_object_inventory_owner.cpp').read_text().split('void CScriptGameObject::StopTalk()')[1].split('void CScriptGameObject::EnableTalk()')[0]
assert 'pInventoryOwner->StopTalk()' in binding
model = (root / 'adapters/openxray16/stock_script_shape_lua.hpp').read_text()
shape = model[model.index('inline bool stock_close_pair('):model.index('inline std::optional<Plan> review(')]
assert 'callback!="dialogs.break_dialog"' in shape and 'actual->params!=3' in shape and 'detail::matches(' in shape
native = (root / 'adapters/openxray16/typed_stock_native.inc').read_text()
idle = native.split('bool stock_close_idle(')[1].split('std::optional<GraphInspection> inspect_graph')[0]
for witness in ['g_actor!=&actor','c.object!=g_actor','!ui->TalkMenu->IsShown()','!actor.GetTalkPartner()','!c.owner->GetTalkPartner()']:
    assert witness in idle
tx = native[native.index('Status execute('):native.index('bool journal_unchanged(')]
assert tx.index('if(d.close_member_first&&!expected_close)') < tx.index('EffectWindow effect;') < tx.index('else story->TransferInfo(d.give_info.c_str(),true)') < tx.index('if(expected_close){') < tx.index('owners->first->StopTalk()') < tx.index('const auto after_first=close_owners();') < tx.index('after_first->second->StopTalk()') < tx.index('if(close_owners()!=expected_close') < tx.index('v->root->Objective(ROOT_TASK_OBJECTIVE).UpdateState()')
assert 'a.close_member_first==b.close_member_first' in (root / 'adapters/openxray16/typed_stock_quest.hpp').read_text()
assert 'same_scope(exact,v->proof.scope)' in tx and 'g_actor->StopTalk()' not in tx
print('STOCK_TERMINAL_TALK_CLOSE_SOURCE_OK: ordered canonical info, real idle guest/NPC closing order; never host talk')

#!/usr/bin/env python3
"""Read-only proof of an original ordered multi-give then one native credit."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
phrase=(e/'src/xrGame/PhraseScript.cpp').read_text()
two=phrase[phrase.index('void CDialogScriptHelper::Action(\n    const CGameObject* pSpeakerGO1'):]
ordered(two,'TransferInfo(smart_cast<const CInventoryOwner*>(pSpeakerGO1))','for (const auto& action : Actions())','lua_function(pSpeakerGO1->lua_game_object(), pSpeakerGO2->lua_game_object()')
bindings=(e/'src/xrGame/script_game_object_script3.cpp').read_text()
assert '.def("transfer_money", &CScriptGameObject::TransferMoney)' in bindings and '.def("give_money", &CScriptGameObject::GiveMoney)' in bindings
money=(e/'src/xrGame/script_game_object_inventory_owner.cpp').read_text()
transfer=money[money.index('void CScriptGameObject::TransferMoney('):money.index('void CScriptGameObject::GiveMoney(')]
ordered(transfer,'if (pOurOwner->get_money() < money)','pOurOwner->set_money(pOurOwner->get_money() - money, true)','pOtherOwner->set_money(pOtherOwner->get_money() + money, true)')
mint=money[money.index('void CScriptGameObject::GiveMoney('):money.index('int CScriptGameObject::GetGoodwill(')]
assert 'pOurOwner->set_money(pOurOwner->get_money() + money, true)' in mint
shape=read('adapters/openxray16/stock_script_shape_lua.hpp')
assert 'inline bool pure_terminal_credit(const Plan& p)' in shape
assert 'p.money<=20000u&&!p.to_contact' in shape and '!p.debit&&!p.credit' in shape and '!p.info_give' in shape
assert 'detail::matches(scratch.vm,*actual,"b:transfer_money("+v+",a)")' in shape
assert 'detail::matches(scratch.vm,*actual,"a:give_money("+v+")")' in shape
owner=read('adapters/openxray16/typed_stock_native.inc')
inspect=owner[owner.index('std::optional<GraphInspection> inspect_graph('):owner.index('void quarantine(')]
ordered(inspect,'stock_script_shape::review','Role::root_action','const bool sequence_credit','stock_script_shape::pure_terminal_credit(*shape)','derive_story_sequence','sequence_action&&(!d->conjunction_source||d->kind!=Kind::finish)','managed_transfer_available','d->reward=MintReward','projected_bags')
execute=owner[owner.index('Status execute('):owner.index('bool journal_unchanged(')]
ordered(execute,'managed_transfer_available','gate().prepare_progress','EffectWindow effect','story->OnReceiveInfo(flag.c_str())','UpdateState()!=terminal','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','gate().confirm_progress','gate().claim_reward','managed_transfer_reward','gate().finish')
assert 'd.outcome_source||(d.conjunction_source&&!flag_only(d.kind))' in execute
assert execute.count('stock_script_shape::pure_terminal_credit(*checked)')==2
ordered(execute,'stock_script_shape::pure_terminal_credit(*checked)','gate().prepare_progress','gate().confirm_progress','stock_script_shape::pure_terminal_credit(*checked)','gate().claim_reward')

model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.reward&&(d.kind!=Kind::finish||d.reward->to_contact)' in model
assert '((b.definition.outcome_source||b.definition.conjunction_source)&&!inflight_->progress_confirmed)' in model
assert '(!info_receipt_required(b.definition)||inflight_->progress_confirmed)' in model
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert '(!guest&&!n.more_info.empty()&&!n.action.empty()&&((n.action!="dialogs.break_dialog"&&!stock_dialogue_money::find(n.action))||!n.next.empty()))' in graph
assert '(!n->action.empty()&&(!d.conjunction_source||(!d.reward&&!d.item_payment)))' in graph
assert 'n->action!=action||(!n->next.empty()&&!helper_closing&&!(!parity->at(id)&&money_close_effect(f.graph,*n,d)))' in graph and 'else if(!parity->at(id))return false' in graph
# The separate exact single story flag / NPC credit / terminal member close
# cannot carry a compound give, a task reward or arbitrary continuation.
assert 'n.info.empty()||!n.more_info.empty()' in graph and 'money_staged_npc_close(g,n)&&d.kind==tq::Kind::story&&tq::story_money_helper(d)' in graph
assert 'tq::original_money_helper(*d.reward)||*d.reward->stock_member_first!=parity->at(id)' in graph
fixture=read('tests/typed_stock_quest.cpp')
assert 'group_credit_receipt' in fixture and 'group_transfer_receipt' in fixture
assert 'credit_group_frame' in read('tests/stock_dialogue_graph.cpp')
assert 'action_give' in read('tests/native_typed_stock_metadata.cpp')
print('STOCK_COMPOUND_REWARD_SOURCE_OK exact original two-speaker flag-before-credit callback, complete native AND receipt before one real wallet credit')

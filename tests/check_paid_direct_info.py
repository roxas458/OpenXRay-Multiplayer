#!/usr/bin/env python3
"""Exact local action-only stock completion followed by one personal credit."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    p=[source.index(key) for key in keys];assert p==sorted(p),keys

recipe=text('adapters/openxray16/stock_script_shape_lua.hpp')
assert 'info_then_reward' in recipe, 'script-only stock completion and credit has no exact reviewed shape'
assert 'gc>3||num' in recipe and 'bounded_info_id(value)' in recipe
assert 'role!=Role::direct_info_action' in recipe
assert 'detail::matches(scratch.vm,*actual,info_then_reward+"b:transfer_money("+v+",a)")' in recipe
assert 'detail::matches(scratch.vm,*actual,info_then_reward+"a:give_money("+v+")")' in recipe
assert 'info.info_give=InfoGive{id,false}' in recipe
assert 'if(role==Role::direct_info_action||actual->params<2)return {};' in recipe

model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.info_action->returned||(!d.reward->to_contact&&d.kind!=Kind::finish)||d.reward->action!=d.info_action->action' in model
assert 'd.info_action->info!=d.give_info' in model
assert 'd.info_action&&(d.item_payment' in model
assert 'projected_reward(*d.reward,s,*after)' in model
assert 'bool(b.definition.reward)==inflight_->reward_claimed' in model

graph=text('adapters/openxray16/stock_dialogue_graph.hpp')
assert 'info_effect(*n)||n->action!=d.info_action->action||!parity->at(id)||!pure_closing_replies' in graph
assert 'if(d.reward&&!n->next.empty())return false;' in graph

native=text('adapters/openxray16/typed_stock_native.inc')
inspect=native[native.index('std::optional<GraphInspection> inspect_graph('):native.index('void quarantine(')]
ordered(inspect,'metadata::loaded_graph','stock_script_shape::review','const bool direct_info=','shape->info_give->id:(disable&&!pair?n.disable:n.info)','derive_info(','d->info_action=InfoAction','(!direct_info||shape->money)','if(shape->money)','d->reward=MintReward','projected_bags')
assert '(shape->info_give&&!direct_info)' in inspect and '(!shape->to_contact||shape->money_transfer)' in inspect
assert '(!shape->money||(!shape->info_give->returned&&n.next.empty()))' in inspect
assert 'n.info=' not in inspect
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'managed_transfer_available','story->TransferInfo','terminal_info_readback','Level().GameTaskManager().SetTaskState','gate().claim_reward','managed_transfer_reward','gate().finish','stock_quest::refresh_canonical_journal')
assert native.count('story->TransferInfo')==1
assert 'lua_function(' not in execute
print('PAID_DIRECT_INFO_SOURCE_OK exact script-only flag and same-action credit; canonical task first, real personal wallet once')

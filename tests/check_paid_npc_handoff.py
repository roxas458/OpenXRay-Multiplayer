#!/usr/bin/env python3
"""Local-only original item receipt, stock completion and finite reward composition."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    p=[source.index(key) for key in keys];assert p==sorted(p),keys

recipe=text('adapters/openxray16/stock_script_shape_lua.hpp')
assert 'item_then_reward' in recipe, 'original combined handoff and money action has no reviewed exact shape'
assert 'detail::transfer(k,"a","b")+"; "' in recipe
assert 'detail::matches(scratch.vm,*actual,item_then_reward+"b:transfer_money("+v+",a)")' in recipe
assert 'detail::matches(scratch.vm,*actual,item_then_reward+"a:give_money("+v+")")' in recipe
assert 'for(const auto k:supplies){\n            if(!mentions(section(k)))continue;' in recipe
model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.reward&&(d.kind!=Kind::finish||d.reward->to_contact||d.reward->action!=p.action)' in model
assert 'before.counterparty->entity!=p.npc_entity' in model
assert 'projected_item_delivery(d,s,before)' in model and 'projected_reward(*d.reward,s,*after)' in model
handoff=model[model.index('inline bool delivered_bags('):model.index('struct Snapshot')]
assert 'projected_item_delivery(d,s,before)' in handoff and 'projected_bags(' not in handoff
claim=model[model.index('std::optional<MintReward> claim_reward('):model.index('    void cancel_pending()')]
ordered(claim,'if(b.definition.item_payment||inflight_->shared_host_item)','!handoff_ready(r)','inflight_->delivered','*base==bags','projected_reward','transition','reward_claimed=true')
finish=model[model.index('    bool finish(const Receipt&'):]
assert 'projected_reward(*b.definition.reward,scope,*inflight_->delivered)' in finish
assert 'bool(b.definition.reward)==inflight_->reward_claimed' in finish
native=text('adapters/openxray16/typed_stock_native.inc')
assert 'gate().handoff_snapshot(receipt)' in native
assert 'reward_preflight_failure' in native and 'if(d.item_payment){quarantine(receipt)' in native
assert 'if(shape->money)' in native and 'd->item_payment=ItemPayment' in native
assert 'fresh->item_payment=d.item_payment;fresh->reward=d.reward' in native
assert 'p.money==d.reward->amount' in native and 'p.money_transfer==d.reward->from_contact' in native and 'exact_handoff_action(d,node->action,*shape)' in native
assert 'managed_npc_handoff_finish(s,*npc,delivered,true,rewarded_wallet)' in native
poll=native[native.index('void poll_handoff('):native.index('bool conversation_update_managed(')]
personal=poll[poll.index('const auto checked=handoff()->remote?'):]
assert 'if(handoff()->shared)' in poll and 'gate().claim_shared_handoff' in poll
ordered(personal,'projected_bags(old.definition,old.scope,old.bags)','gate().claim_handoff','execute(&handoff()->terminal','managed_npc_handoff_finish','stock_quest::refresh_canonical_journal','nd::Status::committed')
provider=text('adapters/openxray16/pending_inventory_native.inc')
assert 'rewarded_wallet&&' in provider and 'rewarded_wallet<=*after.money' in provider
assert 'current->money!=expected_money' in provider
assert 'poll_npc(exact,npc,rewarded_wallet)' in provider
assert 'lane->poll_npc(exact,npc)' in provider  # prior poll never permits wallet change
assert 'nh::journal().committed' in provider
currency=text('adapters/openxray16/personal_currency_native.inc')
assert 'npc_object,static_cast<const CSE_Abstract*>(stalker),npc->m_money' in currency
assert 'typed_stock_quest::native::transaction_active()' in text('adapters/openxray16/party_rollback_runtime.inc')
print('PAID_NPC_HANDOFF_SOURCE_OK exact original order, delivered-only gate, once actual canonical completion, finite money, final NPC and wallet readback')

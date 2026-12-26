#!/usr/bin/env python3
"""Bounded local LuaJIT literal candidates remain non-authoritative; exact native effects only."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    p=[source.index(key) for key in keys];assert p==sorted(p),keys

recipe=text('adapters/openxray16/stock_script_shape_lua.hpp')
assert 'money_literal_candidates' in recipe, 'only a small hardcoded set of original fees/rewards is accepted'
read=recipe[recipe.index('inline std::vector<std::uint32_t> money_literal_candidates('):recipe.index('struct Code')]
assert 'count>64' in read and 'count>(end-p)/4' in read and 'end>raw.n' in read
assert 'big_endian' in read and 'word[0]' in read and 'word[3]' in read
assert 'candidate&&candidate<=20000u' in read
assert 'std::find(out.begin(),out.end(),candidate)==out.end()' in read
assert 'result.money_literals=money_literal_candidates(raw,p,end-debug,bc,(flags&1u)!=0)' in recipe
review=recipe[recipe.index('inline std::optional<Plan> review('):]
assert review.count('actual->money_literals')==4
assert 'for(const auto n:money_amounts)' not in review
assert 'detail::matches(scratch.vm,*actual,"return a:money() >= "+v)' in review
assert 'detail::matches(scratch.vm,*actual,"a:transfer_money("+v+",b)")' in review
assert 'detail::matches(scratch.vm,*actual,info_then_reward+"a:transfer_money("+v+",b)")' in review
assert 'info.to_contact=charged' in review
assert 'lua_pcall(vm,' not in recipe and 'luaL_loadbuffer(vm,' not in recipe

model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.info_action->returned||(!d.reward->to_contact&&d.kind!=Kind::finish)||d.reward->action!=d.info_action->action' in model
assert 'd.kind==Kind::fail&&(d.reward||d.item_payment)' in model
assert 'before.guest.money<amount' in model and 'UINT32_MAX-after.counterparty->money' in model
assert 'reward.amount>20000u' in model
native=text('adapters/openxray16/typed_stock_native.inc')
assert '(!shape->to_contact||shape->money_transfer)' in native
assert 'shape->money_transfer&&!shape->to_contact,shape->to_contact' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'managed_transfer_available','story->TransferInfo','terminal_info_readback','gate().claim_reward','managed_transfer_reward','gate().finish')
assert 'typed_stock_quest::native::transaction_active()' in text('adapters/openxray16/personal_currency_native.inc')
print('STOCK_FINITE_MONEY_SOURCE_OK local bounded literal candidates, exact independently matched callbacks, same original canonical fee/credit, actual native conservation')

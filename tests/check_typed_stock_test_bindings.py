"""Regression for duplicate top-level names reported by the Windows test compiler."""
from pathlib import Path
import re
source=(Path(__file__).resolve().parents[1]/'tests/typed_stock_quest.cpp').read_text()
assert len(re.findall(r'\bauto\s+changed\s*=',source))==1
assert len(re.findall(r'\b(?:auto|tq::Gate)\s+payment\b(?=[;=])',source))==1
assert 'auto changed_bags=bags;++changed_bags.guest.money;' in source
assert '!gate.finish(*receipt,scope,done,changed_bags)&&gate.poisoned()&&!gate.publish(turn,now)' in source
assert 'auto wallet_cost=mint_only;wallet_cost.to_contact=true;wallet_cost.amount=100;' in source
assert 'wallet_payment=tq::projected_reward(wallet_cost,compound.scope,wallet_only)' in source
assert 'wallet_cost.amount=201;CHECK(!tq::projected_reward(wallet_cost,compound.scope,wallet_only))' in source
assert 'wallet_payment->guest.money==100&&wallet_payment->counterparty->money==700' in source
print('TYPED_STOCK_TEST_BINDINGS_SOURCE_OK independent definitions, bags and wallet fixtures')

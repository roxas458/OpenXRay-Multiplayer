#!/usr/bin/env python3
"""All six closed supply recipes have exact native NPC custody, not consumption."""
from pathlib import Path
import argparse
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
a=p.parse_args()
ad=root/'adapters'/'openxray16'
def source(name): return (ad/name).read_text()
def ordered(s,*tokens):
    offset=0
    for t in tokens: offset=s.index(t,offset)+len(t)

model=source('typed_stock_quest.hpp')
ledger=source('managed_world_drop.hpp')
classifier=source('stock_script_shape_lua.hpp')
native=source('typed_stock_native.inc')
ground=source('ground_loot_native.inc')
recipe=source('resident_medkit.hpp')
for name,section in (('medkit','medkit'),('bandage','bandage'),('antirad','antirad'),('bread','bread'),('sausage','kolbasa'),('tin','conserva')):
    assert f'Supply::{name}:return HandoffSupply{{personal::Kind::{name},"{section}"}}' in native
    assert f'personal::Kind::{name},"{section}",CLSID_IITEM_' in recipe
assert 'return managed_supply::world_drop::reviewed_handoff(kind);' in model
assert 'bool reviewed_handoff(personal::Kind kind)noexcept{return kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind);}' in ledger
assert 'for(const auto k:supplies){\n            if(!mentions(section(k)))continue;' in classifier
assert 'item_then_reward+"b:transfer_money("+v+",a)"' in classifier
assert 'item_then_reward+"a:give_money("+v+")"' in classifier
assert 'exact_handoff_supply(CGameObject&' in ground
guard=ground[ground.index('bool exact_handoff_supply('):ground.index('struct HandoffEventRows')]
ordered(guard,'reviewed_handoff(recipe.kind)','NativeSupply::config(recipe.kind)','ordinary_metadata','GetRemainingUses()!=1','exact_antirad','exact_food')
events=ground[ground.index('struct HandoffEventRows'):ground.index('void retire_pending_promotion(')]
assert 'exact_handoff_supply(*obj,*item,*e,*recipe)' in events
assert events.count('exact_handoff_supply(*obj,*item,*e,*recipe)')==3
ordered(events,'actual_handoff_event(','exact_handoff_supply','npc_handoff_client_take(','CanTakeItem','journal.client_take(*ticket,item,true,safe')
ordered(events[events.index('Status poll_npc_handoff('):],'confirm_promoted','exact_handoff_supply','inv.CanTakeItem(item)','journal.taking','target->generate_take_event(obj)','journal.exact_object','exact_handoff_supply','std::count(inv.m_ruck','journal.delivered')
assert 'if(state.hand||!handoff_supply(kind))return false;' in model
assert '!unique_handoff_supply(p.plan.before,p.plan.kind)' in model
assert 'if(count!=1)return {};' in source('managed_ruck_registry.inc')
assert 'key.kind!=plan.kind||key.entity!=unit.entity||key.id!=unit.native' in source('managed_ruck_registry.inc')
assert '!wd::reviewed_handoff(plan.kind)' in source('pending_inventory_native.inc')
assert 'e->ID_Parent!=receiver->id' in events
assert 'owners==1&&complete_supply_scene' in source('managed_ruck_registry.inc')
assert 'managed_npc_handoff_finish(s,*npc,delivered,true,rewarded_wallet)' in native
stock=a.engine/'src'/'xrGame'
factory=(a.engine/'src'/'xrServerEntities'/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
for cls,id in (('CMedkit','MEDKIT'),('CMedkit','BANDAGE'),('CAntirad','ANTIRAD'),('CFoodItem','FOOD')):
    assert f'ADD({cls}, CSE_ALifeItem, CLSID_IITEM_{id},' in factory
transfer=(stock/'script_game_object_inventory_owner.cpp').read_text(encoding='utf-8-sig')
ordered(transfer[transfer.index('void CScriptGameObject::TransferItem('):],'smart_cast<CInventoryItem*>','GE_TRADE_SELL','GE_TRADE_BUY')
take=(stock/'ai'/'stalker'/'ai_stalker_events.cpp').read_text(encoding='utf-8-sig')
ordered(take,'case GE_TRADE_BUY:','case GE_OWNERSHIP_TAKE:','CanTakeItem','H_SetParent(this)','inventory().Take(_O, true, false)','on_after_take(_O)')
after=(stock/'ai_stalker_alife.cpp').read_text(encoding='utf-8-sig')
ordered(after[after.index('void CAI_Stalker::on_after_take('):],'smart_cast<const CWeapon*>(object)','if (!new_weapon)','return;')
print('STOCK_NPC_SUPPLY_HANDOFF_SOURCE_OK six closed recipes, stock parent/ruck proof before task/reward')

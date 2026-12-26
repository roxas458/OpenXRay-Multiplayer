"""Read-only pinned ordinary native CFoodItem custody and exact count receipts."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
a=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def source(n):return (a/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
stock=args.engine/'src'
assert 'ADD(CFoodItem, CSE_ALifeItem, CLSID_IITEM_FOOD' in (stock/'xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'class CFoodItem : public CEatableItemObject' in (stock/'xrGame/FoodItem.h').read_text(encoding='utf-8-sig')
for kind,section in [('bread','bread'),('sausage','kolbasa'),('tin','conserva')]:
    assert f'{{personal::Kind::{kind},"{section}",CLSID_IITEM_FOOD}}' in source('resident_medkit.hpp')
    assert f'std::strcmp(section,"{section}")==0?personal::Kind::{kind}' in source('managed_world_drop_registry.inc')
assert 'case personal::Kind::bread:case personal::Kind::sausage:case personal::Kind::tin:return std::make_unique<Local<CFoodItem>>(r);' in source('managed_stock_ruck.hpp')
journal=source('managed_world_drop.hpp')
ordered(journal,'bread=count_kind(s,personal::Kind::bread)','sausage=count_kind(s,personal::Kind::sausage)','tin=count_kind(s,personal::Kind::tin)','bread+sausage+tin+jacket+echo+medusa>personal::capacity','static_cast<std::uint8_t>(bread),static_cast<std::uint8_t>(sausage),static_cast<std::uint8_t>(tin)','bool food(personal::Kind kind)','kind==personal::Kind::bread||kind==personal::Kind::sausage||kind==personal::Kind::tin','supported(personal::Kind kind)','||food(kind)','begin_box(Key k','!world_drop::box_supported(k.kind)','!world_drop::reviewed_handoff(t.kind)')
ground=source('ground_loot_native.inc')
ordered(ground,'bool exact_food','world_drop::food(recipe.kind)','recipe.cls!=CLSID_IITEM_FOOD','typeid(obj)!=typeid(CFoodItem)','typeid(entity)!=typeid(CSE_ALifeItem)','std::strcmp(entity.s_name.c_str(),recipe.section)','std::strcmp(obj.cNameSect().c_str(),recipe.section)','supply.GetCondition()!=1.f','entity.m_fCondition!=1.f','supply.Weight()!=entity.m_fMass','eat->GetMaxUses()==1','eat->GetRemainingUses()==1','NativeSupply::config(recipe.kind)','confirm_promoted(','world_drop::food(kind)','!exact_food(*obj,*native,*entity,*recipe)','stock_admit(id)','begin_pickup(CActor&','world_drop::food(kind)&&!exact_food(*obj,*kit,*e,*recipe)','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','begin_box_pickup(CActor&','world_drop::box_supported(kind)')
runtime=source('pending_inventory_native.inc')
ordered(runtime,'food_available(','wd::food(kind)&&ordinary_ground_available(exact,kind)','begin_pickup(','wd::food(kind)&&!food_available(exact,kind)','begin_npc(','!wd::reviewed_handoff(plan.kind)','begin_drop(','wd::food(kind)&&!food_available(exact,kind)','managed_world_food_available(')
handler=source('managed_medkit_registry.inc')
ordered(handler,'managed_extended_supply_mask(', 'managed_world_food_available','set_native_guest_extended_supply_host','extended=na::extended_verb(verb)','managed_extended_supply_mask(*admitted)&na::extended_bit(verb)','na::extended_kinds[na::extended_index(verb)]','extended&&!na::extended_drop(verb)','extended&&na::extended_drop(verb)')
print('MANAGED_FOOD_CUSTODY_SOURCE_OK actual stock food class and distinct section, pristine one use, exact removal/promotion and custody receipt; no unnegotiated box input or NPC expansion')

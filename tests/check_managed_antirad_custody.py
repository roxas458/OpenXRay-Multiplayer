"""Read-only pinned ordinary antirad custody, no negotiated action yet."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
a=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def source(name): return (a/name).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
stock=args.engine/'src'
assert 'ADD(CAntirad, CSE_ALifeItem, CLSID_IITEM_ANTIRAD' in (stock/'xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'class CAntirad : public CEatableItemObject' in (stock/'xrGame/antirad.h').read_text(encoding='utf-8-sig')
assert '{personal::Kind::antirad,"antirad",CLSID_IITEM_ANTIRAD}' in source('resident_medkit.hpp')
ruck=source('managed_stock_ruck.hpp')
assert 'case personal::Kind::antirad:return std::make_unique<Local<CAntirad>>(r);' in ruck
journal=source('managed_world_drop.hpp')
ordered(journal,'antirads=count_kind(s,personal::Kind::antirad)','static_cast<std::uint8_t>(antirads),true','supported(personal::Kind kind)','kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind)','reviewed_handoff(personal::Kind kind)','kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind)','begin_box(Key k','!world_drop::box_supported(k.kind)','!world_drop::reviewed_handoff(t.kind)')
drop=source('managed_world_drop_registry.inc')
ordered(drop,'std::strcmp(section,"antirad")==0?personal::Kind::antirad','resident_inventory::recipe(kind)','!wd::promotion_supported(kind)','!owned_supply(r,e,ticket,birth)','typeid(e)!=typeid(CSE_ALifeItem)','const wd::Key key','sim.register_object(&e,true)','registry.object(id,true)!=&e','gate_->untrack_child','journal().adopted')
ground=source('ground_loot_native.inc')
ordered(ground,'bool exact_antirad','typeid(obj)!=typeid(CAntirad)','typeid(entity)!=typeid(CSE_ALifeItem)','CLSID_IITEM_ANTIRAD','supply.GetCondition()!=1.f','entity.m_fCondition!=1.f','supply.Weight()!=entity.m_fMass','eat->GetMaxUses()==1','eat->GetRemainingUses()==1','NativeSupply::config(personal::Kind::antirad)','confirm_promoted(','kind==personal::Kind::antirad','!exact_antirad(*obj,*native,*entity)','stock_admit(id)','begin_pickup(CActor&','kind==personal::Kind::antirad&&!exact_antirad(*obj,*kit,*e)','geom::visible','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','begin_box_pickup(CActor&','world_drop::box_supported(kind)')
runtime=source('pending_inventory_native.inc')
ordered(runtime,'ordinary_ground_available(','NativeSupply::private_recipe(recipe->kind)','FS.exist','antirad_available(','begin_pickup(','!wd::box_supported(kind)','kind==personal::Kind::antirad&&!antirad_available(exact)','begin_npc(','!wd::reviewed_handoff(plan.kind)','begin_drop(','kind==personal::Kind::antirad&&!antirad_available(exact)','managed_world_antirad_available(')
handler=source('managed_medkit_registry.inc')
ordered(handler,'managed_extended_supply_mask(', 'managed_world_antirad_available','set_native_guest_extended_supply_host','extended=na::extended_verb(verb)','managed_extended_supply_mask(*admitted)&na::extended_bit(verb)','na::extended_kinds[na::extended_index(verb)]','extended&&!na::extended_drop(verb)','extended&&na::extended_drop(verb)')
print('MANAGED_ANTIRAD_CUSTODY_SOURCE_OK actual stock class, same CSE promotion and public removal/private credit; exact count, separate negotiated wire only, no NPC or unnegotiated box input expansion')

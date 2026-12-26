"""Read-only actual passive stock novice outfit, custody/restore and no equip."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args();r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
stock=a.engine/'src/xrGame';entities=a.engine/'src/xrServerEntities'
assert 'ADD(CStalkerOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_STALKER' in (entities/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
base=(stock/'CustomOutfit.cpp').read_text(encoding='utf-8-sig')
ordered(base,'void CCustomOutfit::Load(LPCSTR section)','inherited::Load(section)','burn_protection','hit_fraction_actor','actor_visual','ef_equipment_type','additional_inventory_weight','health_restore_speed','full_icon_name','bones_koeff_protection','void CCustomOutfit::ReloadBonesProtection','Level().CurrentViewEntity()','void CCustomOutfit::OnMoveToSlot','ApplySkinModel(pActor, true, false)','pActor->ChangeVisual(NewVisual)')
assert 'm_ef_equipment_type = pSettings->r_u32(caSection, "ef_equipment_type")' in (entities/'xrServer_Objects_ALife_Items.cpp').read_text(encoding='utf-8-sig')
recipe=read('adapters/openxray16/managed_jacket_recipe.hpp');assert 'novice_outfit' in recipe and 'row.kind==personal::Kind::jacket&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits' in recipe
h=read('adapters/openxray16/managed_stock_jacket.hpp')
ordered(h,'Config','protected_section','CLSID_EQUIPMENT_STALKER','"visual"','"actor_visual"','"immunities_sect"','OUTFIT_SLOT-1','"additional_inventory_weight"','"health_restore_speed"','burn_protection','burn_immunity','"hit_fraction_actor"','"bones_koeff_protection"','native_entity','CSE_ALifeItemCustomOutfit','e->m_fCondition==1.f','e->m_ef_equipment_type==c.equipment','e->get_visual()','mesh_exists','model_intact','class LocalJacket final:public CStalkerOutfit,public LocalUnit','resources_exact','CurrSlot()!=NO_ACTIVE_SLOT','m_boneProtection.m_bones_koeff.empty()','GetDefHitTypeProtection','GetHitImmunity','CInventoryItemObject::_construct','CHitImmunity::LoadImmunities','OXRMP_LoadOutfitParameters','renderer->model_Create','renderable.visual=model_','renderable.invisible=true','~LocalJacket','model_Delete','exact(const CSE_ALifeItem& e','CurrPlace()!=eItemPlaceRuck','personal::Kind::jacket,1,1000,0','create_jacket_entity','xr_new<CSE_ALifeItemCustomOutfit>','e->init()','jacket_exact')
assert not any(x in h for x in ('ApplySkinModel(', 'ReloadBonesProtection(', 'OnMoveToSlot(', 'net_Spawn(', 'ChangeVisual('))
patch=read('tools/patch_host_resources.py');assert 'LocalJacket' in patch and 'OXRMP_LoadOutfitParameters' in patch and 'CustomOutfit.cpp' in patch
policy=read('adapters/openxray16/pending_inventory_activation.hpp');ordered(policy,'state.outfit||(state.detector&&state.hand)','passive_jacket=0','personal::Kind::jacket','++passive_jacket>1','jacket_recipe::item(item)','legacy_state','row.kind==personal::Kind::jacket')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp');ordered(ruck,'jacket=u.kind==personal::Kind::jacket','(pm||ammo)&&in_escrow','else if(jacket)','jacket_exact(*u.local','jacket=row.kind==personal::Kind::jacket','create_jacket_local(row)','create_jacket_entity(row)','jacket_exact(*next.back().local','u.kind==personal::Kind::jacket','jacket_exact(*u.local')
assert 'old_jacket!=prior.items.end()&&(jacket==audited.items.end()||!(*old_jacket==*jacket))' in read('adapters/openxray16/managed_supply_checkpoint.hpp')
profile=read('core/include/oxrmp/personal_profile.hpp');starter=profile[profile.index('inline State managed_starter()'):profile.index('struct Record')];assert 'Kind::jacket' not in starter
pickup=read('adapters/openxray16/managed_world_drop.hpp')
assert '!promotion_supported(kind)' in pickup
ordered(pickup,'jacket_known{},jacket_carried{}','count_kind(s,personal::Kind::jacket)','jacket>1','jacket!=0','namespace oxrmp::managed_supply::world_pickup','world_drop::supported(kind)||kind==personal::Kind::jacket','project(const personal::State& before','!supported(kind)','if(kind==personal::Kind::jacket||kind==personal::Kind::echo)return {}','!supported(k.kind)','begin_box')
ordered(ruck,'bool can_pickup','world_pickup::supported(kind)','world_pickup::project(expected,kind)','create_jacket_local(*row)','create_jacket_entity(*row)','jacket_exact(*local,*e,row->id)','GetMaxWeight','grant_removed_supply','can_pickup(expected,exact,key.kind)','journal().claim','create_jacket_local(*row)','create_jacket_entity(*row)','jacket_exact(*local,*e,logical)','assign(*u.entity','u.entity->ID==key.id','se_.children.insert','capture(exact)')
ground=read('adapters/openxray16/ground_loot_native.inc')
ordered(ground,'ordinary_jacket_source','typeid(obj)!=typeid(CStalkerOutfit)','obj.H_Parent()','supply.m_pInventory','handoff::generated_name','GetScriptBinderObject','supply.GetCondition()!=1.f','jacket_native::config','jacket_native::mesh_exists','GetDefHitTypeProtection','GetHitImmunity','public_server(obj)','jacket_native::native_entity','m_tSpawnID!=ALife::_SPAWN_ID(-1)','graph().level().object','ground_position','begin_pickup(CActor&','pickup::supported(kind)','ordinary_jacket_source(*obj,*kit,at)','geom::visible','if(selected)return {};','ordinary_jacket_source(*selected,*item,checked)!=entity','private_placement.emplace()','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','Status poll_pickup','complete_removal(k,true')
pending=read('adapters/openxray16/pending_inventory_native.inc');ordered(pending,'jacket_available','pickup_available(exact)','jacket_native::config()','jacket_native::mesh_exists','begin_pickup','!wp::supported(kind)','kind==personal::Kind::jacket&&(box||!jacket_available(exact))','poll_pickup','movement_receipt','journal().credited')
assert '!managed_supply::world_pickup::supported(kind)||(box&&(kind==personal::Kind::jacket||kind==personal::Kind::echo))' in read('adapters/openxray16/managed_ruck_registry.inc')
assert 'novice_outfit' not in read('core/include/oxrmp/ground_loot.hpp') # old wire palette remains unchanged
print('MANAGED_STOCK_JACKET_SOURCE_OK exact passive pristine native CStalkerOutfit/CSE and original resource loader, protected child custody, real source removal then private credit; no automatic grant/slot/armor effect')

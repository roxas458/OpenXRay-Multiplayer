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
policy=read('adapters/openxray16/pending_inventory_activation.hpp');ordered(policy,'state.outfit||state.detector','passive_jacket=0','personal::Kind::jacket','++passive_jacket>1','jacket_recipe::item(item)','legacy_state','row.kind==personal::Kind::jacket')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp');ordered(ruck,'jacket=u.kind==personal::Kind::jacket','(pm||ammo||jacket)&&in_escrow','else if(jacket)','jacket_exact(*u.local','jacket=row.kind==personal::Kind::jacket','create_jacket_local(row)','create_jacket_entity(row)','jacket_exact(*next.back().local','u.kind==personal::Kind::jacket','jacket_exact(*u.local')
assert 'old_jacket!=prior.items.end()&&(jacket==audited.items.end()||!(*old_jacket==*jacket))' in read('adapters/openxray16/managed_supply_checkpoint.hpp')
profile=read('core/include/oxrmp/personal_profile.hpp');starter=profile[profile.index('inline State managed_starter()'):profile.index('struct Record')];assert 'Kind::jacket' not in starter
print('MANAGED_STOCK_JACKET_SOURCE_OK exact passive pristine native CStalkerOutfit/CSE and original resource loader, protected child custody, no automatic grant/slot/armor effect')

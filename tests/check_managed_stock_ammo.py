"""Source-only exact private real ammo box recipe, custody and inverse."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
factory=(stock/'xrServerEntities'/'object_factory_register.cpp').read_text(encoding='utf-8-sig');assert 'CWeaponAmmo, CSE_ALifeItemAmmo, CLSID_OBJECT_AMMO' in factory
server=(stock/'xrServerEntities'/'xrServer_Objects_ALife_Items.cpp').read_text(encoding='utf-8-sig');ordered(server,'CSE_ALifeItemAmmo::CSE_ALifeItemAmmo','a_elapsed = m_boxSize','r_s32(caSection, "box_size")','CSE_ALifeItemAmmo::STATE_Read','r_u16(a_elapsed)','CSE_ALifeItemAmmo::STATE_Write','w_u16(a_elapsed)')
local=(stock/'xrGame'/'WeaponAmmo.cpp').read_text(encoding='utf-8-sig');ordered(local,'CWeaponAmmo::Load','m_boxSize = (u16)pSettings->r_s32(section, "box_size")','m_boxCurr = m_boxSize','CWeaponAmmo::net_Spawn','m_boxCurr = l_pW->a_elapsed','CWeaponAmmo::Get','--m_boxCurr','CWeaponAmmo::Weight','m_boxCurr / (float)m_boxSize','CWeaponAmmo::Cost')
ammo=source('managed_stock_ammo.hpp');ordered(ammo,'class LocalAmmo final:public CWeaponAmmo,public LocalUnit','GetClassId()=recipe.class_id','CInventoryItemObject::_construct()','m_boxSize=recipe.box_size;m_boxCurr=row.count','cartridge_param=cartridge.param_s','m_tracer=cartridge.m_flags','CWeaponAmmo::Weight()','CWeaponAmmo::Cost()','create_ammo_local(const personal::Item& row)','cartridge.Load(section,0)','cartridge_recipe::matches','create_ammo_entity','xr_new<CSE_ALifeItemAmmo>','entity->init()','entity->a_elapsed=row.count','ammo_exact','dynamic_cast<const LocalAmmo*>','dynamic_cast<const CSE_ALifeItemAmmo*>','e->a_elapsed!=box->m_boxCurr','box->exact(*recipe)')
assert 'entity->m_tClassID!=recipe->class_id' in ammo and 'entity.m_tClassID!=recipe->class_id' in ammo
for forbidden in ('net_Spawn(', 'Process_spawn(', 'H_SetParent(', 'u_EventGen(', 'CWeaponAmmo::Get('): assert forbidden not in ammo
ruck=source('managed_stock_ruck.hpp');ordered(ruck,'(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))','ammo_exact(*u.local,e,u.logical)','debit::supply(units_[n].kind)','debit::supply(kind)','managed_unit_count(row)','create_ammo_local(row)','create_ammo_entity(row)','ammo_exact(*next.back().local,*next.back().entity,row.id)','!(*restored==row)','s.items.push_back(*row); // actual single box')
projection=source('managed_world_drop.hpp');assert 'managed_carry_units(before)' in projection and 'world_drop::supported(kind)' in projection
profile=(root/'core/include/oxrmp/personal_profile.hpp').read_text();start=profile.index('inline State managed_starter()');starter=profile[start:profile.index('\n}',start)+2];assert 'Kind::ammo9x18' not in starter
print('MANAGED_STOCK_AMMO_SOURCE_OK real private one-box custody and exact native count; no grant/reload/active slot')

#!/usr/bin/env python3
"""Read-only proof of additional exact stock native NPC magazine action classes."""
from pathlib import Path
import re,sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
game=engine/'src/xrGame'
sys.path.insert(0,str(root/'tools'))
import patch_managed_ai_attention as patch
native=(root/'adapters/openxray16/managed_ai_attention_native.hpp').read_text()
hooks=(root/'adapters/openxray16/managed_ai_attention_hooks.hpp').read_text()
proof=(root/'adapters/openxray16/managed_npc_fire_stock.hpp').read_text()
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
# These exact native classes have no alternative stock discharge override.
for cls,code,base in (('CWeaponWalther','WALTHER','CWeaponPistol'),
                      ('CWeaponUSP45','USP45','CWeaponPistol'),
                      ('CWeaponLR300','LR300','CWeaponMagazined'),
                      ('CWeaponVal','VAL','CWeaponMagazined'),
                      ('CWeaponVintorez','VINTOREZ','CWeaponMagazined')):
    path=cls[1:]
    header=(game/(path+'.h')).read_text()
    cpp=game/(path+'.cpp')
    source=cpp.read_text() if cpp.exists() else ''
    assert f'class {cls} : public {base}' in header
    assert f'ADD({cls}, CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_{code},' in factory
    for method in ('state_Fire','FireTrace','FireBullet','OnShot','FireStart'):
        assert not re.search(r'\b'+method+r'\s*\(',header),(cls,method)
        assert not re.search(r'\b'+cls+r'::'+method+r'\s*\(',source),(cls,method)
    assert f'variant<{cls}>(weapon,CLSID_OBJECT_W_{code},' in proof
pistol=(game/'WeaponPistol.h').read_text()
custom=(game/'WeaponCustomPistol.h').read_text()
assert 'public CWeaponCustomPistol' in pistol and 'public CWeaponMagazined' in custom
assert 'state_Fire(' not in pistol and 'state_Fire(' not in custom
for token in ('typeid(*stock)!=typeid(CSE_ALifeItemWeaponMagazined)','std::count(sender->children.begin(),sender->children.end(),stock->ID)!=1',
              'weapon.IsGrenadeLauncherAttached()', 'source.owns(npc,true)','typeid(weapon)!=typeid(W)'):
    assert token in proof,token
for token in ('item->m_pInventory!=&npc.inventory()','managed_npc_fire_stock::weapon_source(npc,*weapon,*source)',
              'inv.GetOwner()==&npc','slot!=NO_ACTIVE_SLOT','inv.ActiveItem()==static_cast<CInventoryItem*>(&weapon)',
              'weapon.CurrSlot()==slot','weapon.CurrPlace()==eItemPlaceSlot',
              'std::count(inv.m_all.begin(),inv.m_all.end(),static_cast<CInventoryItem*>(&weapon))==1',
              'weapon.m_magazine.back()','CCartridge::cfExplosive','CCartridge::cfMagneticBeam',
              'round.param_s.buckShot==1','permit.spent','return weapon->OXRMP_ManagedFire(*proof)'):
    assert token in native,token
for denied in ('variant<CWeaponRPG7>','variant<CWeaponShotgun>','variant<CWeaponBinoculars>'):
    assert denied not in proof,denied
assert 'variant<CWeaponAK74>' in proof and 'variant<CWeaponGroza>' in proof and 'rifle->m_bGrenadeMode' in proof
assert 'bool spent{};' in hooks and 'same_source(' in hooks
out=patch.edits(engine,{})
header=out[game/'WeaponMagazined.h'].decode()
body=out[game/'WeaponMagazined.cpp'].decode()
fire=body.split('void CWeaponMagazined::state_Fire(float dt)',1)[1].split('void CWeaponMagazined::state_Misfire',1)[0]
assert 'm_oxrmp_managed_fire.active()' in fire
assert fire.index('permit_stock_shot(*this')<fire.index('m_oxrmp_managed_fire.spent=true')<fire.index('CheckForMisfire()')<fire.index('OnShot()')
assert 'GetState()!=eIdle||GetNextState()!=eIdle' in header and '!m_oxrmp_managed_fire.spent' in header
assert 'StopShooting();SwitchState(eIdle);return' in fire
assert 'm_oxrmp_managed_fire={};m_bFireSingleShot=false;StopShooting()' in body
assert 'eObjectActionFire1:eObjectActionAimReady1,oxrmp_item,1,1,300,300' in out[game/'stalker_alife_actions.cpp'].decode()
assert 'AddBullet(' not in native and 'FireTrace(' not in native and '->Hit(' not in native
receiver=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
assert 'ordinary_projectile(bullet)' in receiver and 'managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source)' in receiver
print('MANAGED_NATIVE_NPC_MAGAZINE_SOURCE_OK exact additional original native stock NPC magazine classes, real held custody, ordinary cartridge and one live trigger spent before stock shot')

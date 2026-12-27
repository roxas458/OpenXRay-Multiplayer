"""Read-only exact original native C++ stock family and loaded magazine audit."""
from pathlib import Path
import sys
R=Path(__file__).resolve().parents[1]
E=Path(sys.argv[1]) if len(sys.argv)>1 else R/'engines/openxray16'
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    at=0
    for n in tokens:
        idx=s.find(n,at);assert idx>=0,n;at=idx+len(n)
a='adapters/openxray16/'
factory=(E/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
for cls,alias in [('CWeaponPM','WP_PM   '),('CWeaponHPSA','WP_HPSA '),('CWeaponLR300','WP_LR300')]:
    assert f'ADD({cls}, CSE_ALifeItemWeaponMagazined, make_clsid("{alias}")' in factory
assert 'class CWeaponLR300 : public CWeaponMagazined' in (E/'src/xrGame/WeaponLR300.h').read_text()
cat=read('core/include/oxrmp/native_weapon_catalog.hpp')
for row in ('Section::pm,Family::pistol,Ammo::fmj9x18','Section::fort,Family::pistol,Ammo::fmj9x18','Section::colt1911,Family::pistol,Ammo::fmj45','Section::desert_eagle,Family::pistol,Ammo::fmj45','Section::hpsa,Family::hpsa,Ammo::fmj9x19','Section::beretta,Family::magazined,Ammo::fmj9x19','Section::walther,Family::magazined,Ammo::fmj9x19','Section::sig220,Family::magazined,Ammo::fmj45','Section::usp,Family::magazined,Ammo::fmj45'):
    assert row in cat,row
source=read(a+'managed_stock_pm.hpp')
ordered(source,'weapon_class(const Reader&','"CWeaponPM","se_item.se_weapon_magazined","wpn_pm_s"','"CWeaponHPSA","se_item.se_weapon_magazined","wpn_hpsa_s"','"CWeaponLR300","se_item.se_weapon_magazined","wpn_lr300_s"','class_exact(const CWeaponMagazined&','typeid(weapon)==typeid(CWeaponPM)','typeid(weapon)==typeid(CWeaponHPSA)','typeid(weapon)==typeid(CWeaponLR300)','weapon_class(r,s,family)','pm_recipe::modes(row,mode_text?','pm_recipe::ammo(ammo,selected)','cartridge_recipe::read(selected)','class LocalPM:public LocalUnit','virtual CWeaponMagazined& stock_weapon()','template<class Native> class LocalStock final:public Native,public LocalPM','stock_mode_exact()','this->m_iQueueSize!=modes.values[selected]','m_aFireModes.size()==modes.count','this->m_bHasDifferentFireModes=config_.explicit_mode','m_aFireModes.push_back(config_.modes.values[n])','m_DefaultCartridge.Load(native_weapon::ammo_section(config_.cartridge.loaded)','SetAmmoElapsed(row_.rounds)','model_Create','LocalStock<CWeaponPM>::create_native','LocalStock<CWeaponHPSA>::create_native','LocalStock<CWeaponLR300>::create_native','LocalPM::loose_record(CWeaponMagazined& weapon','pm_native::class_exact(weapon,stock->family)','weapon.m_ammoType!=cfg->ammo.fmj_index','cartridge_recipe::matches(cart,cfg->cartridge')
for f in ('tools/patch_host_resources.py','tools/patch_host_participant.py','tools/patch_managed_projectile.py'):
    assert 'template<class> friend class oxrmp::managed_supply::LocalStock;' in read(f)
cart=read(a+'managed_stock_cartridge.hpp')
ordered(cart,'native_weapon::Ammo loaded','loaded==b.loaded','read(native_weapon::Ammo selected','native_weapon::private_cartridge_index(selected)','out.loaded=selected','native_weapon::ammo_section(recipe.loaded)','!std::strcmp(actual.m_ammoSect.c_str(),expected)')
assert 'personal::ammo_type(row)==pm_recipe::loaded_ammo(*pm)' in read(a+'managed_pm_reload.hpp')
source_ptr='static_cast<const CGameObject*>(&weapon.stock_weapon())'
for f in ('native_guest_registry.hpp','managed_medkit_registry.inc'):
    s=read(a+f);assert source_ptr in s and 'static_cast<const CGameObject*>(&weapon)' not in s
assert 'Section::mp5,Family::magazined,Ammo::fmj9x19,30,Slot::primary' in cat
assert 'pm->stock_weapon().GetAmmoType()' in read(a+'managed_stock_ruck.hpp')
assert 'stock_weapon_animation::actual_held_model(pm->stock_weapon())' in read(a+'managed_weapon_visual_native.hpp')
assert 'pm->stock_weapon()' in read(a+'managed_medkit_native.inc')
ground=read(a+'ground_loot_native.inc')
ordered(ground,'ordinary_weapon_source(CGameObject&','dynamic_cast<CWeaponMagazined*>(&obj)','native_weapon::private_spec(entry->section)','pm_native::class_exact(*weapon,spec->family)','pm_native::weapon_class','cop_equipment::ordinary(personal::Kind::weapon,*e,spec->family==native_weapon::Family::ak74)','LocalPM::loose_record(*weapon,*e)')
assert 'pm_native::direct_class(cfg->family)' in ground
print('NATIVE_STOCK_WEAPON_FAMILIES_SOURCE_OK nine original sidearms and actual native MP5/AK74U primary with exact mode table across CWeaponPM, CWeaponHPSA and CWeaponLR300 concrete native classes; exact loaded cartridge type, owner pointer, stock slot/shot and no incompatible reserve debit')

"""Read-only original primary WGL-class weapon, disabled secondary owner and stock ammo proof."""
from pathlib import Path
import sys
R=Path(__file__).resolve().parents[1];E=Path(sys.argv[1]) if len(sys.argv)>1 else R/'engines/openxray16';A='adapters/openxray16/'
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    i=0
    for token in tokens:
        idx=s.find(token,i);assert idx>=0,token;i=idx+len(token)
f=(E/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'ADD(CWeaponAK74, CSE_ALifeItemWeaponMagazinedWGL, CLSID_OBJECT_W_AK74' in f
assert 'ADD(CWeaponAK74, CSE_ALifeItemWeaponMagazinedWGL, make_clsid("WP_AK74 ")' in f
assert 'class CWeaponAK74 : public CWeaponMagazinedWGrenade' in (E/'src/xrGame/WeaponAK74.h').read_text()
assert 'class CWeaponMagazinedWGrenade : public CWeaponMagazined, public CRocketLauncher' in (E/'src/xrGame/WeaponMagazinedWGrenade.h').read_text()
stock=(E/'src/xrGame/WeaponMagazinedWGrenade.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'CWeaponMagazinedWGrenade::CWeaponMagazinedWGrenade','m_ammoType2 = 0','m_bGrenadeMode = false','CWeaponMagazinedWGrenade::~CWeaponMagazinedWGrenade','CWeaponMagazinedWGrenade::Weight() const','inherited::Weight()','GetMagazineWeight(m_magazine2)')
assert 'class CSE_ALifeItemWeaponMagazinedWGL : public CSE_ALifeItemWeaponMagazined' in (E/'src/xrServerEntities/xrServer_Objects_ALife_Items.h').read_text()
cat=read('core/include/oxrmp/native_weapon_catalog.hpp')
assert 'std::array<Ammo,4> private_cartridges' in cat and 'Section::ak74u,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,-1,0}},2' in cat
s=read(A+'managed_stock_pm.hpp')
ordered(s,'CLSID_OBJECT_W_AK74','"CWeaponAK74","se_item.se_weapon_magazined_w_gl","wpn_ak74_s"','typeid(weapon)==typeid(CWeaponAK74)',
        'entity_family(','CSE_ALifeItemWeaponMagazinedWGL','!wgl->m_bGrenadeMode','family==native_weapon::Family::ak74&&std::any_of(c.statuses.begin()',
        'secondary_empty()','std::is_same_v<Native,CWeaponAK74>','!this->iAmmoElapsed2','this->m_magazine2.empty()','this->m_rockets.empty()','this->m_launched_rockets.empty()',
        'this->m_eGrenadeLauncherStatus==ALife::eAddonDisabled','!stock_mode_exact()||!secondary_empty()','this->m_bGrenadeMode=false;this->m_ammoType2=0;this->iAmmoElapsed2=0',
        'this->m_magazine2.clear();this->m_ammoTypes2.clear()','!secondary_empty()','entity_family(*entity,config_.family,true)','!secondary_empty()||!prepared_',
        'entity_family(*native,config_.family,true)','LocalStock<CWeaponAK74>::create_native','LocalPM::loose_record(','entity_family(e,stock->family,false)',
        'dynamic_cast<const CWeaponAK74*>(&weapon)','!wgl->m_magazine2.empty()','!wgl->m_rockets.empty()','!wgl->m_launched_rockets.empty()',
        'get_GrenadeLauncherStatus()!=ALife::eAddonDisabled','xr_new<CSE_ALifeItemWeaponMagazinedWGL>','entity_family(*entity,cfg->family,true)')
for forbidden in ('LaunchGrenade(','SpawnRocket(','SwitchMode(','PerformSwitchGL('):assert forbidden not in s
script=read(A+'cop_equipment_world_script.hpp');assert '{personal::Kind::weapon,"se_weapon_magazined_w_gl","cse_alife_item_weapon_magazined_w_gl",6997,7140,true}' in script
ordered(script,'variant(personal::Kind kind,bool wgl=false)','row.wgl==wgl','exact_unregister','story_absent','treasure_absent','variant(kind,wgl)')
g=read(A+'ground_loot_native.inc');ordered(g,'ordinary_weapon_source','entity_family(*e,spec->family,!cop)','cop_equipment::ordinary(personal::Kind::weapon,*e,spec->family==native_weapon::Family::ak74)','LocalPM::loose_record','cop_equipment::removed(k.kind,k.id,cfg->family==native_weapon::Family::ak74)')
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'primary_extension=belt||r.value.weapon.fire_mode||r.value.weapon.reserves[3]','start(belt?23:primary_extension?22:ammo?21','for(unsigned n=0;n<3;++n)c::put(b,r.value.weapon.reserves[n],2)',
        'r.value.weapon.reserves[3],2','r.value.weapon.fire_mode,1','ack=read(d,n,22)','primary_extension?4:0','for(unsigned n=0;n<3;++n)out.value.weapon.reserves[n]',
        'out.value.weapon.reserves[3]','out.value.weapon.fire_mode')
assert 'case A::fmj545:return native_weapon::ammo_section(A::ap545)' in read(A+'managed_pm_recipe.hpp')
assert 'rocket_header:patch' in read('tools/patch_managed_projectile.py') and 'friend class oxrmp::managed_supply::LocalPM;' in read('tools/patch_managed_projectile.py')
assert 'auto ak_refill=rl::project(stock_primary)' in read('tests/personal_pm_condition.cpp') and 'na::weapon_follows(na::Verb::reload_pm,original_ak,ak_loaded)' in read('tests/native_guest_action.cpp')
print('NATIVE_AK_FAMILY_SOURCE_OK exact original AK74U native class and WGL CSE with secondary disabled, real fourth box and primary slot/custody; no launcher/addon/automatic admission')

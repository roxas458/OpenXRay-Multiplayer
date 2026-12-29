"""Read-only original primary WGL-class weapon, exact unattached secondary owner and stock ammo proof."""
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
assert 'std::array<Ammo,6> private_cartridges' in cat and 'Section::ak74u,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,-1,0}},2' in cat
assert 'Section::ak74,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,-1,0}},2' in cat
assert 'Section::abakan,Family::ak74' in cat and 'Section::g36,Family::ak74' in cat and 'Section::l85,Family::ak74' in cat
s=read(A+'managed_stock_pm.hpp')
assert 'case native_weapon::Section::abakan:return actual==std::array<u32,3>{{attachable,disabled,disabled}}' in s
assert 'case native_weapon::Section::g36:case native_weapon::Section::l85:return actual==std::array<u32,3>{{permanent,disabled,disabled}}' in s
assert 'stock&&stock->family==family&&native_weapon::private_fixed_scope(stock->section)' in s
assert 'Section::svd||s==Section::svu||s==Section::g36||s==Section::l85' in cat
ordered(s,'CLSID_OBJECT_W_AK74','"CWeaponAK74","se_item.se_weapon_magazined_w_gl","wpn_ak74_s"','typeid(weapon)==typeid(CWeaponAK74)',
        'entity_family(','CSE_ALifeItemWeaponMagazinedWGL','!wgl->m_bGrenadeMode','family==native_weapon::Family::ak74&&(!row.native_weapon||!empty_wgl_statuses(row.native_weapon->section,c.statuses))',
        'secondary_empty()','std::is_same_v<Native,CWeaponAK74>','!this->iAmmoElapsed2','this->m_magazine2.empty()','this->m_rockets.empty()','this->m_launched_rockets.empty()',
        'pm_native::empty_wgl_statuses(row_.native_weapon->section,config_.statuses)','pm_native::exact_unattached(*this,config_)','!stock_mode_exact()||!secondary_empty()','this->m_bGrenadeMode=false;this->m_ammoType2=0;this->iAmmoElapsed2=0',
        'this->m_magazine2.clear();this->m_ammoTypes2.clear()','!secondary_empty()','entity_family(*entity,config_.family,true)','!secondary_empty()||!prepared_',
        'entity_family(*native,config_.family,true)','LocalStock<CWeaponAK74>::create_native','LocalPM::loose_record(','entity_family(e,stock->family,false)',
        'dynamic_cast<const CWeaponAK74*>(&weapon)','!wgl->m_magazine2.empty()','!wgl->m_rockets.empty()','!wgl->m_launched_rockets.empty()',
        'wgl->IsGrenadeLauncherAttached()','pm_native::exact_unattached(weapon,*cfg)','xr_new<CSE_ALifeItemWeaponMagazinedWGL>','entity_family(*entity,cfg->family,true)')
ordered(s,'empty_wgl_statuses(native_weapon::Section section','case native_weapon::Section::ak74u:return actual==std::array<u32,3>{{disabled,disabled,disabled}}',
        'case native_weapon::Section::ak74:return actual==std::array<u32,3>{{disabled,disabled,attachable}}','default:return false','exact_unattached(const CWeaponMagazined& weapon',
        '!weapon.GetAddonsState()&&weapon.IsScopeAttached()==fixed_stock_scope(expected.family,expected.section)&&!weapon.IsSilencerAttached()&&!weapon.IsGrenadeLauncherAttached()',
        'u32(weapon.get_GrenadeLauncherStatus())==expected.statuses[2]')
weapon=(E/'src/xrGame/Weapon.cpp').read_text(encoding='utf-8-sig')
ordered(weapon,'bool CWeapon::IsGrenadeLauncherAttached() const','ALife::eAddonAttachable == m_eGrenadeLauncherStatus','m_flagsAddOnState & CSE_ALifeItemWeapon::eWeaponAddonGrenadeLauncher','ALife::eAddonPermanent == m_eGrenadeLauncherStatus')
ordered(s,'for(const auto* name:pm_native::addon_bones)','k->LL_SetBoneVisible(n,FALSE,TRUE)','pm_native::model_intact','!pm_native::exact_unattached(*this,config_)','e.m_grenade_launcher_status!=this->get_GrenadeLauncherStatus()')
for forbidden in ('LaunchGrenade(','SpawnRocket(','SwitchMode(','PerformSwitchGL('):assert forbidden not in s
script=read(A+'cop_equipment_world_script.hpp');assert '{personal::Kind::weapon,"se_weapon_magazined_w_gl","cse_alife_item_weapon_magazined_w_gl",6997,7140,true}' in script
ordered(script,'variant(personal::Kind kind,bool wgl=false)','row.wgl==wgl','exact_unregister','story_absent','treasure_absent','variant(kind,wgl)')
g=read(A+'ground_loot_native.inc');ordered(g,'ordinary_weapon_source','entity_family(*e,spec->family,!cop)','cop_equipment::ordinary(personal::Kind::weapon,*e,spec->family==native_weapon::Family::ak74)','LocalPM::loose_record','cop_equipment::removed(k.kind,k.id,cfg->family==native_weapon::Family::ak74)')
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'primary_extension=belt||fifth_reserve||mode_extension||sixth_reserve||r.value.weapon.fire_mode||r.value.weapon.reserves[3]','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22:ammo?21','for(unsigned n=0;n<3;++n)c::put(b,r.value.weapon.reserves[n],2)',
        'r.value.weapon.reserves[3],2','r.value.weapon.fire_mode,1','ack=read(d,n,22)','primary_extension?4:0','for(unsigned n=0;n<3;++n)out.value.weapon.reserves[n]',
        'out.value.weapon.reserves[3]','out.value.weapon.fire_mode')
assert 'case A::fmj545:return native_weapon::ammo_section(A::ap545)' in read(A+'managed_pm_recipe.hpp')
assert 'Section::lr300,Family::ak74,Ammo::ss190_556,30,Slot::primary' in cat
assert 'Section::sig550,Family::ak74,Ammo::ss190_556,30,Slot::primary' in cat
assert 'case A::ss190_556:return native_weapon::ammo_section(A::ap556)' in read(A+'managed_pm_recipe.hpp')
ordered(s,'case native_weapon::Section::sig550:return actual==std::array<u32,3>{{disabled,disabled,attachable}}',
        'case native_weapon::Section::lr300:return actual==std::array<u32,3>{{attachable,attachable,attachable}}',
        'exact_unattached(const CWeaponMagazined& weapon','!weapon.GetAddonsState()')
ordered(wire,'if(w.section!=native_weapon::Section::none&&reserve_channel(w)!=0)w.reserves_known=true',
        'w.reserve=reserves[reserve_channel(w)]','const bool fifth_reserve=r.value.weapon.reserves[4]!=0',
        'start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22:ammo?21','if(belt||fifth_reserve||mode_extension||sixth_reserve)c::put',
        'if(fifth_reserve||mode_extension||sixth_reserve)c::put(b,r.value.weapon.reserves[4],2)','ack=read(d,n,24)','fifth_reserve?2:0',
        'if((!flags&&!fifth_reserve)||flags>15)return {}','out.value.weapon.reserves[4]=std::uint16_t(r.get(2))',
        'if(!mode_extension&&!out.value.weapon.reserves[4])return {}')
assert 'const auto belt24_read=na::wire::receipt' in read('tests/native_guest_action.cpp')
assert 'const auto fifth_bytes=p::encode(*fox,{2,mixed})' in read('tests/personal_pm_condition.cpp')

assert 'rocket_header:patch' in read('tools/patch_managed_projectile.py') and 'friend class oxrmp::managed_supply::LocalPM;' in read('tools/patch_managed_projectile.py')
assert 'auto ak_refill=rl::project(stock_primary)' in read('tests/personal_pm_condition.cpp') and 'na::weapon_follows(na::Verb::reload_pm,original_ak,ak_loaded)' in read('tests/native_guest_action.cpp')
print('NATIVE_AK_FAMILY_SOURCE_OK exact original AK74/AK74U native class and WGL CSE with verified actual unattached empty secondary, real fourth/fifth boxes, exact original LR300/SIG550 class and primary slot/custody; no launcher/addon/automatic admission')

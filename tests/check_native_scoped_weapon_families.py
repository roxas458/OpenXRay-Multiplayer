"""Read-only original scoped stock game class/identity and actual custody proof."""
from pathlib import Path
import sys
R=Path(__file__).resolve().parents[1];E=Path(sys.argv[1]) if len(sys.argv)>1 else R/'engines/openxray16';A='adapters/openxray16/'
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    i=0
    for token in tokens:
        idx=s.find(token,i);assert idx>=0,token;i=idx+len(token)
f=(E/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
for cl,alias in [('CWeaponSVD','WP_SVD  '),('CWeaponSVU','WP_SVU  ')]:
    assert f'ADD({cl}, CSE_ALifeItemWeaponMagazined, make_clsid("{alias}")' in f
    assert f'class {cl} : public CWeaponCustomPistol' in (E/'src/xrGame'/(cl[1:]+'.h')).read_text()
assert 'int GetCurrentFireMode() override { return 1; }' in (E/'src/xrGame/WeaponCustomPistol.h').read_text()
stock=(E/'src/xrGame/Weapon.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'if (m_eScopeStatus == ALife::eAddonAttachable)','m_scopes.push_back','else if (m_eScopeStatus == ALife::eAddonPermanent)','m_zoom_params.m_fScopeZoomFactor','m_UIScope = xr_new<CUIWindow>')
ordered(stock,'bool CWeapon::IsScopeAttached() const','ALife::eAddonPermanent == m_eScopeStatus','void CWeapon::UpdateAddonsVisibility()','case ALife::eAddonAttachable:','case ALife::eAddonDisabled:','checkBone(wpn_scope','float CWeapon::Weight() const','IsScopeAttached() && m_scopes.size()')
cat=read('core/include/oxrmp/native_weapon_catalog.hpp')
assert 'std::array<Ammo,6> private_cartridges' in cat and 'Ammo::h1_762}}' in cat
assert 'Section::svd,Family::svd,Ammo::h1_762,10,Slot::primary' in cat and 'Section::svu,Family::svu,Ammo::h1_762,10,Slot::primary' in cat
s=read(A+'managed_stock_pm.hpp')
ordered(s,'"CWeaponSVD","se_item.se_weapon_magazined","wpn_svd_s"','"CWeaponSVU","se_item.se_weapon_magazined","wpn_svu_s"','typeid(weapon)==typeid(CWeaponSVD)','typeid(weapon)==typeid(CWeaponSVU)',
        'fixed_stock_scope(native_weapon::Family family,std::string_view section)','stock&&stock->family==family&&native_weapon::private_fixed_scope(stock->section)','!weapon.GetAddonsState()&&weapon.IsScopeAttached()==fixed_stock_scope(expected.family,expected.section)',
        'fixed_stock_scope(family,c.section)&&c.statuses!=std::array<u32,3>{{ALife::eAddonPermanent,ALife::eAddonDisabled,ALife::eAddonDisabled}}',
        'model_intact(IKinematics& k,IKinematicsAnimated* anim,const Config& cfg,const std::optional<bool>& scope_authored)',
        'fixed_stock_scope(cfg.family,cfg.section)&&!std::strcmp(bone,"wpn_scope")','bool(k.LL_GetBoneVisible(i))!=*scope_authored',
        'this->m_zoom_params.m_bZoomEnabled=false','scope_authored_=bool(k->LL_GetBoneVisible(n));continue','pm_native::model_intact(*k,anim,config_,scope_authored_)',
        '!pm_native::exact_unattached(*this,config_)','entity_family(*native,config_.family,true)','LocalStock<CWeaponSVD>::create_native','LocalStock<CWeaponSVU>::create_native')
recipe=read(A+'managed_pm_recipe.hpp');ordered(recipe,'const auto* primary=native_weapon::ammo_section(selected);const auto* other_ammo=alternate_for(selected)','!primary||!native_weapon::private_cartridge_index(selected)','else if(other_ammo&&name==other_ammo)','return found?')
assert 'if(!native_weapon::private_cartridge_index(selected)||!s)return {}' in read(A+'managed_stock_cartridge.hpp')
assert 'weapon.IsScopeAttached()?1u:0u' in read(A+'managed_weapon_visual_native.hpp') and 'if(cfg==1)continue;' in read(A+'loadout_projection.hpp')
wire=read('core/include/oxrmp/native_guest_action.hpp');ordered(wire,'const bool sixth_reserve=r.value.weapon.reserves[5]!=0','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25','if(mode_extension||sixth_reserve)c::put',
        'if(sixth_reserve)c::put(b,r.value.weapon.reserves[5],2)','ack=read(d,n,26)','sixth_reserve?2:0','if((!flags&&!sixth_reserve)||flags>15)','out.value.weapon.reserves[5]=std::uint16_t(r.get(2))','if(!out.value.weapon.reserves[5]&&!typed_box)return {}')
assert 'const auto sixth_bytes=p::encode(*fox,{2,mixed})' in read('tests/personal_pm_condition.cpp') and 'const auto ov26_read=na::wire::receipt' in read('tests/native_guest_action.cpp')
print('NATIVE_SCOPED_WEAPON_SOURCE_OK exact original SVD/SVU native classes, fixed authored game scope, sixth original single-section owned stock box and OV26; existing single-edge stock path, no new zoom/addon/automatic admission')

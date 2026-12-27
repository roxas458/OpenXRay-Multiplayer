"""Read-only actual private PM stock fire-resource and native muzzle audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame'
shoot=(stock/'ShootingObject.cpp').read_text(encoding='utf-8-sig')
assert 'void CShootingObject::LoadFireParams(' in shoot and 'string32 buffer;' in shoot
assert 'fvHitPower[egdMaster]' in shoot and 'fireDispersionBase = deg2rad(' in shoot
native=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
assert 'struct FireConfig' in native and 'read_fire_config(' in native, 'private PM has no actual stock firing parameter preload'
assert 'CShootingObject::LoadFireParams(config_.section.c_str())' in native
for token in ('item.size()>=32','r_string_wb','m_air_resistance_factor','fOneShotTime','m_pdm.m_fPDM_disp_base','GetConditionMisfireProbability()', 'vLoadedFirePoint','prepare_fire_resources()', 'fire_resources_intact()'):
    assert token in native, token
muzzle=native[native.index('std::optional<Muzzle> fire_muzzle('):native.index('// StockRuck must prove')]
for token in ('actor.g_WeaponBones(', 'rig->LL_GetTransform(', 'm_Offset', 'actor.XFORM()', 'transform_tiny(', 'transform_dir(', 'fire_resources_intact()', 'exact(base,row_.id)'):
    assert token in muzzle, token
prepare=native[native.index('bool prepare(){'):native.index('// Actual CInventory membership')]
assert 'prepare_fire_resources()' in prepare
visual=(root/'adapters/openxray16/managed_weapon_visual_native.hpp').read_text()
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
assert 'pm->native_muzzle_ready(actor,*held)' in visual
assert 'managed_weapon_visual::sample(a,identity_,true)' in body and 'exact_muzzle=verified->private_pm&&verified->muzzle_ready' in body and 'no trigger/hit authority' in body
patch=(root/'tools/patch_host_resources.py').read_text()
assert "path=game/'ShootingObject.h'" in patch and 'friend class oxrmp::managed_supply::LocalPM;' in patch
for forbidden in ('->FireStart(', 'FireBullet(', '->FireTrace(', '->AddBullet(', '->SwitchState(', 'CShootingObject::Load(', 'CWeapon::Load('):
    assert forbidden not in '\n'.join(line.split('//',1)[0] for line in native.splitlines()), forbidden
print('actual verified private stock PM fire parameters and native held muzzle resources only; no bullet or firing authority')

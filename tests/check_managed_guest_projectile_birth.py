"""Read-only actual private PM stock projectile origin and generic damage isolation audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as patch
import patch_managed_ai_attention as attention
src=engine/'src/xrGame/Level_Bullet_Manager.cpp'
edits=patch.edits(engine,attention.edits(engine,{}))
patched=edits[src].decode()
add=patched.split('void CBulletManager::AddBullet(',1)[1].split('void CBulletManager::UpdateWorkload()',1)[0]
assert 'block_private_discharge(sender_id, sendersweapon_id)' in add, 'private stock AddBullet source isolation is missing'
assert add.index('block_private_discharge')<add.index('m_Bullets.emplace_back')
fire=edits[engine/'src/xrGame/WeaponFire.cpp'].decode().split('void CWeapon::FireTrace(',1)[1]
assert fire.index('block_private_discharge')<fire.index('OXRMP_StockTracePrepare(l_cartridge)')<fire.index('FireBullet(')<fire.index('OXRMP_StockTracePop()')
assert 'ChangeCondition(-GetWeaponDeterioration() * l_cartridge.param_s.impair)' in fire and 'm_magazine.pop_back()' in fire
mag=edits[engine/'src/xrGame/WeaponMagazined.cpp'].decode()
start=mag.split('void CWeaponMagazined::FireStart()',1)[1]
assert start.index('block_private_discharge')<start.index('inherited::FireStart()')
state=mag.split('void CWeaponMagazined::state_Fire(',1)[1]
assert state.index('block_private_discharge')<state.index('permit_stock_shot(')<state.index('OnShot()')
compose=(root/'tools/patch_openxray.py').read_text()
assert 'merged_weapon.count(b"permit_stock_shot(")!=1' in compose and 'merged_weapon.count(b"block_private_discharge(")!=2' in compose
shoot=edits[engine/'src/xrGame/ShootingObject.cpp'].decode().split('void CShootingObject::FireBullet(',1)[1]
assert shoot.index('block_private_discharge')<shoot.index('random_dir(')
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
gate=native[native.index('bool block_private_discharge('):native.index('void born(')]
assert 'OXRMP_IsHostParticipantID' in gate and 'engine_exclude_connect' in gate and 'ID_to_entity' in gate
stamp=(root/'adapters/openxray16/managed_projectile_stamp.hpp').read_text()
assert 'struct GuestBirth' in stamp and 'role.alive()' in stamp and 'child.alive()' in stamp and 'role.same' in stamp and 'child.same' in stamp
pm=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
assert 'inspect_stock_projectile(' in pm
probe=pm[pm.index('inspect_stock_projectile(const CActor& owner'):pm.index('// Called exactly once from a live source transaction')]
for token in ('source.valid()', 'fire_muzzle(', 'm_magazine.back()', 'GetWeaponAccuracy()', 'GetFireDispersion(', 'SBullet bullet(', 'source.actor_id,source.weapon_id', 'bullet.flags.allow_sendhit', 'source.child.alive()'):
    assert token in probe, token
for forbidden in ('FireStart(', 'FireBullet(', 'AddBullet(', 'SetAmmoElapsed(', 'ChangeCondition(', 'pop_back('):
    assert forbidden not in probe, forbidden
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
probe=registry[registry.index('bool probe_managed_stock_projectile('):registry.index('bool managed_projectile_ready(')]
for token in ('visit_managed_attention', 'complete_supply_scene', 'private_weapon_accuracy(solved.step)', 'owned_supply', 'visit_held_pm', 'inspect_stock_projectile', 'source.valid()'):
    assert token in probe, token
assert 'probe_managed_stock_projectile(' in native and 'no projectile world admission' in native
print('actual native private PM stock SBullet construction and exact role/child source proof; ordinary stock events remain isolated')

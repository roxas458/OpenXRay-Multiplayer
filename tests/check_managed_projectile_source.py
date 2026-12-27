#!/usr/bin/env python3
"""Read-only pin audit; this does not build or prove retail gameplay."""
import pathlib, sys
root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'tools'))
import patch_managed_projectile as patch
pin = pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
result = patch.edits(pin, {})
body = result[pin/'src/xrGame/Level_Bullet_Manager.cpp'].decode()
header = result[pin/'src/xrGame/Level_Bullet_Manager.h'].decode()
form = result[pin/'src/xrEngine/xr_collide_form.h'].decode()
native = (root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
impl = (root/'adapters/openxray16/runtime_impl.hpp').read_text()
assert 'if (g_mt_config.test(mtBullets) && !oxrmp::managed_projectile_native::synchronous_owner_frame())' in body
assert body.index('oxrmp::managed_projectile_native::born(bullet)') > body.index('SBullet& bullet = m_Bullets.emplace_back')
assert body.index('oxrmp::managed_projectile_native::probe(bullet, RD') < body.index('if (!oxrmp_hit)')
trial=body.split('SBullet oxrmp_trial = bullet;',1)[1].split('if (!oxrmp_hit)',1)[0]
assert 'test_callback(RD, hit.O' in trial and 'ObjectHit(&stock_hit, &oxrmp_trial' in trial
assert 'RegisterEvent(' not in trial and 'm_Events' not in trial and 'GE_HIT' not in trial
assert 'bullet = std::move(oxrmp_trial)' in trial and 'oxrmp_contact_used = true' in trial
assert 'void OXRMP_RefreshManagedProjectile(u64 birth,u64 step,u32 frame)' in form and 'BuildTopLevel(); BuildState();' in form
assert 'oxrmp::managed_projectile::Birth oxrmp_birth{}' in header and 'm_dwID{}' in header
assert 'std::uintptr_t' in (root/'adapters/openxray16/managed_projectile_stamp.hpp').read_text()
assert 'visit_managed_sensory_party' in native and 'managed_projectile_ready' in native and 'record_managed_projectile' in native
assert 'form->_RayQuery' in native and 'RayQuery(blockers' in native and 'nullptr,nullptr,nullptr,ignore' in native
assert 'Level().Objects.net_Find(bullet.parent_id)' in native and 'managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source)' in native
assert 'oxrmp_contact_used' in native and 'ccf->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame)' in native
assert 'managed_projectile_native::stock_destroyed()' in impl
assert impl.index('native_guest_host_runtime::update();') < impl.index('managed_projectile_native::refresh_owner_frame();')
# The patched owner frame refresh must precede the real stock bullet work
# dispatch; otherwise the same-frame hint would always decline every hit.
level=(pin/'src/xrGame/Level.cpp').read_text(encoding='utf-8-sig')
frame=level.split('void CLevel::OnFrame()',1)[1].split('int psLUA_GCSTEP',1)[0]
assert frame.index('inherited::OnFrame();') < frame.index('BulletManager().CommitRenderSet();')
composer=(root/'tools/patch_openxray.py').read_text()
assert 'inherited::OnFrame();' in composer and 'oxrmp::runtime::frame(g_actor, name().c_str())' in composer
print('PINNED_MANAGED_PROJECTILE_SOURCE_OK (owner stock ray/occlusion/ObjectHit, no delayed private pointer)')

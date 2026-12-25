"""Pinned native stock first trajectory candidate and exact guest/target owner audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as patch
import patch_managed_ai_attention as attention
edits=patch.edits(engine,attention.edits(engine,{}))
body=edits[engine/'src/xrGame/Level_Bullet_Manager.cpp'].decode()
header=edits[engine/'src/xrGame/Level_Bullet_Manager.h'].decode()
assert 'OXRMP_ManagedFirstContact(' in header and 'CBulletManager::OXRMP_ManagedFirstContact(' in body, 'native stock first contact probe absent'
probe=body.split('CBulletManager::OXRMP_ManagedFirstContact(',1)[1].split('bool CBulletManager::trajectory_check_error',1)[0]
for token in ('block_private_discharge(', 'draft.flags.allow_sendhit', 'trajectory_select_pick_time(', 'trajectory_position(', 'Level().ObjectSpace.RayQuery(', 'CDB::OPT_FULL_TEST', 'collide::rqtBoth', 'update_bullet(', 'data.collide_time'):
    assert token in probe, token
for forbidden in ('ObjectHit(', 'RegisterEvent(', 'FireShotmark(', 'AddBullet(', 'random_dir(', 'test_callback(', 'm_Bullets.', 'm_Events.'):
    assert forbidden not in probe, forbidden
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
proof=native[native.index('guest_target_once('):native.index('bool block_private_discharge(')]
for token in ('source.valid()', 'source.epoch!=native::connection_epoch()', 'OXRMP_IsHostParticipantID(source.actor_id)', 'engine_exclude_connect', 'OXRMP_ManagedFirstContact', 'HostAgentSource::bind', 'owner->owns(', 'local_scan_complete', 'AgentLife::alive', 'm_bALifeControl', 'LL_GetBoneVisible', 'game_mtl_idx', 'destroy_revision.load', 'same('):
    assert token in proof, token
stamp=(root/'adapters/openxray16/managed_projectile_stamp.hpp').read_text()
assert 'struct GuestTargetProbe' in stamp and 'source.same(x.source)' in stamp and 'target_entity' in stamp
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'probe_guest_target(source,draft->bullet)' in registry and 'if(target_ready)*target_ready=current&&verified&&target' in registry
assert 'no hit authority' in native and 'world discharge not admitted' in native
print('actual stock first trajectory segment and nearest public host NPC receipt, detached source only; no shot/hit authority')

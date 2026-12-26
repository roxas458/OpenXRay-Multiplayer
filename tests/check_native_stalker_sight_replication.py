#!/usr/bin/env python3
"""Read-only proof of actual stock stalker sight rotations on an exact detached rig."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def read(p):return (r/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
callback=stock('xrGame/stalker_animation_callbacks.cpp')
actual=callback.split('static void callback_rotation(CBoneInstance* bone)',1)[1].split('static void callback_rotation_blend',1)[0]
ordered(actual,'bone->mTransform.c','bone->mTransform.mulA_43(*parameter->m_rotation)','effector.IsActive()','bone->mTransform.c = position')
for name in ('head','shoulder','spine'):
    assert f'm_{name}_params.m_rotation = &object().sight().current_{name}_rotation()' in callback
    assert f'&callback_rotation, &m_{name}_params' in callback
renderer=stock('Layers/xrRender/SkeletonRigid.cpp')
ordered(renderer,'if (bi.callback_overwrite())','BuildBoneMatrix(bd, bi, parent, channel_mask)','bi.callback()(&bi)','bi.mRenderTransform.mul_43')
codec=read('core/include/oxrmp/native_npc_perception.hpp')
assert 'subscribe_sight=11,sight_snapshot=12' in codec
for token in ('struct SightPose','corpse_pose::Q','corpse_pose::valid','sight_payload','sight_snapshot(f.op)','sight_&&!sight_snapshot(f.op)',
              'r.sight&&!sight_snapshot(f.op)','wire::row_size(f.op,r)','bytes>wire::limit'):
    assert token in codec,token
patch=read('tools/patch_managed_ai_attention.py')
capture=patch.split('bool CStalkerAnimationManager::OXRMP_ObserveOrdinarySight',1)[1].split('void CStalkerAnimationManager::assign_bone_callbacks()',1)[0]
for token in ('m_object->Visual()','m_skeleton_animated','m_global.animation().valid()','m_script.animation().valid()',
              'm_object->sight().enabled()','auto& effect=m_object->weapon_shot_effector()','&m_head_params','&m_shoulder_params','&m_spine_params',
              'LL_BoneID','bi.callback()!=&callback_rotation','bi.callback_param()!=parameter',
              'parameter->m_blend','parameter->m_rotation!=expected','!_valid(*expected)'):
    assert token in capture,token
source=read('adapters/openxray16/native_npc_perception_capture.hpp')
assert 'OXRMP_ObserveOrdinarySight' in source
assert 'native_stalker_sight::capture' in source and 'sight_candidates' in source
assert 'typeid(*stalker)==typeid(CAI_Stalker)' in source
assert 'i<16' in source and 'corpse_pose::distance_cm2(center,npc.incarnation->position)' in source
assert 'source->birth(*obj' in source and 'scan.agents.same_birth' in source and 'campaign_native::visible_model(*obj)' in source
local=read('adapters/openxray16/native_stalker_sight.hpp')
for token in ('corpse_pose::native_rig::signature','LL_GetBoneRoot()','LL_GetBoneVisible','track_.accept',
              'mulA_43','mTransform.c','set_callback(bctCustom,rotate,&rotations_[i],FALSE)',
              'bi.callback()!=rotate','bi.callback_param()!=&rotations_[i]','bi.reset_callback()',
              'CalculateBones_Invalidate()','known_age_ms>=np::cycle_ttl_ms'):
    assert token in local,token
for denied in ('Actor()', 'CSightManager::', 'PlayCycle(', 'net_Spawn', '->Hit('):
    assert denied not in local,denied
mesh=read('adapters/openxray16/remote_npc_display.hpp')
assert 'native_stalker_sight::Playback sight_' in mesh
ordered(mesh,'sight_.update(*bones','bones->CalculateBones()','held_.position')
assert 'observed_cycle&&observed_cycle->sight?&*observed_cycle->sight:nullptr' in mesh
assert 'sight_.clear()' in mesh and 'if(!current_life(r.id,LifePhase::living))continue;' in mesh
assert '!monster_model_&&(!overlay||overlay->kind!=visual_overlay::Kind::death)?sight:nullptr' in mesh
net=read('net/src/native_npc_perception_impl.inc')
ep=read('net/src/native_npc_perception_endpoint.inc')
state=read('net/src/native_guest_actor_state.inc')
assert 'stage.sight?np::Op::sight_snapshot' in net and 'native_npc_perception_sight_requested' in net
assert 'queue(np::Op::subscribe_sight)' in ep and 'row.sight' in ep and 'AgentKind::stalker' in ep
assert 'native_npc_perception_sight_requested=false' in state
assert 'corpse_pose::blend_rotation' in codec and 'now<received_' in codec
# The previous host rejects unknown/new opcodes in its decoder but the
# unchanged server handler deliberately returns true on that null request.
assert 'if(!f||!np::subscription(f->op)||!native_guest_actor_host_enabled)return true;' in net

print('NATIVE_STALKER_SIGHT_REPLICATION_SOURCE_OK actual original ordinary three sight offsets, exact callback/bind rig, bounded read-only native visual playback')

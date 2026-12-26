#!/usr/bin/env python3
"""Check actual pinned callback/effector, overlay output and visual rotation order (no native build)."""
from math import cos, sin
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'engines/openxray16'
sys.path.insert(0,str(ROOT/'tools'))
import patch_managed_ai_attention as overlay
src=ENGINE/'src'
def ordered(s,*tokens):
    at=0
    for t in tokens:
        at=s.index(t,at)+len(t)
path=src/'xrGame/stalker_animation_callbacks.cpp'
stock=path.read_text(encoding='utf-8-sig')
patched=overlay.edits(ENGINE,{})[path].decode('utf-8-sig').replace('\r\n','\n')
def original(s):
    return s.split('static void callback_rotation(CBoneInstance* bone)',1)[1].split('static void callback_rotation_blend',1)[0]
assert original(stock)==original(patched), 'original callback body must not change'
ordered(original(stock),'if (!object->sight().enabled())','Fvector position = bone->mTransform.c;',
    'bone->mTransform.mulA_43(*parameter->m_rotation);','if (!effector.IsActive())',
    'bone->mTransform.c = position;', 'effector.GetDeltaAngle(angles);',
    *(f'angles.{v} = angle_normalize_signed(angles.{v});' for v in 'xyz'),
    'if (object->movement().current_params().cover())','angles.mul(0.f);','else','angles.mul(.1f);',
    'effector_transform.setXYZ(angles);','bone->mTransform.mulA_43(effector_transform);','bone->mTransform.c = position;')
eff=(src/'xrGame/EffectorShot.cpp').read_text(encoding='utf-8-sig')
getter=eff.split('void CWeaponShotEffector::GetDeltaAngle(Fvector& angle)',1)[1].split('}',1)[0]
assert ''.join(getter.split())=='{angle.x=-m_angle_vert;angle.y=-m_angle_horz;angle.z=0.0f;'
reader=patched.split('bool CStalkerAnimationManager::OXRMP_ObserveOrdinarySight',1)[1].split('void CStalkerAnimationManager::assign_bone_callbacks()',1)[0]
ordered(reader,'m_global.animation().valid()','m_script.animation().valid()','!m_object->sight().enabled()',
    'auto& effect=m_object->weapon_shot_effector();','const bool active=effect.IsActive();','if(active)',
    'effect.GetDeltaAngle(angles);','if(!_valid(angles))return false;',
    *(f'angles.{v}=angle_normalize_signed(angles.{v});' for v in 'xyz'),
    'angles.mul(m_object->movement().current_params().cover()?0.f:.1f);','shot_rotation.setXYZ(angles);',
    'bi.callback()!=&callback_rotation','parameter->m_rotation!=expected','actual_rotations[n]=*expected;',
    'if(active)actual_rotations[n].mulA_43(shot_rotation);','if(!_valid(actual_rotations[n]))return false;',
    'ids=actual_ids;rotations=actual_rotations;return true;')
assert reader.count('effect.GetDeltaAngle(')==1
for forbidden in ('effect.Update','effect.Shot','effect.Relax','GetLastDelta','ChangeHP','callback_rotation(','CalculateBones('):
    assert forbidden not in reader,forbidden
r=(ROOT/'adapters/openxray16/remote_npc_display.hpp').read_text()
s=r.split('(void)sight_.update(*bones,',1)[1].split('bones->CalculateBones();',1)[0]
assert '(!overlay||overlay->kind!=visual_overlay::Kind::death)?sight:nullptr' in s and 'Kind::fire' not in s
assert 'native_npc_perception::match(creature_cycles,r.id,r.model)' in r
# mulA_43(A) multiplies the actual A after the current B; all
# translations are discarded at the guest callback, exactly as on host.
mat=(src/'xrCore/_matrix.h').read_text()
ordered(mat.split('ICF SelfRef mulA_43',1)[1], 'B.set(*this);','mul_43(A, B);')
local=(ROOT/'adapters/openxray16/native_stalker_sight.hpp').read_text()
ordered(local,'const auto position=b->mTransform.c','actual.mulA_43(rotation)','actual.c=position;')
def mul(a,b):return tuple(tuple(sum(x*y for x,y in zip(row,col)) for col in zip(*b)) for row in a)
def x(t):return ((1.,0.,0.),(0.,cos(t),-sin(t)),(0.,sin(t),cos(t)))
def y(t):return ((cos(t),0.,sin(t)),(0.,1.,0.),(-sin(t),0.,cos(t)))
def err(a,b):return max(abs(g-h) for rowa,rowb in zip(a,b) for g,h in zip(rowa,rowb))
# A pair of deliberately noncommuting rotations rejects swapping sight and kick.
base=mul(y(.64),x(-.94))
for cover in (False,True):
    for a in (-.77,.85):
        kick=x(0. if cover else a*.1)
        for t in (-1.71,.63,2.4):
            sight=y(t)
            assert err(mul(kick,mul(sight,base)),mul(mul(kick,sight),base))<1e-12
            if not cover:assert err(mul(kick,mul(sight,base)),mul(mul(sight,kick),base))>.01
            else:assert err(mul(kick,mul(sight,base)),mul(sight,base))<1e-12
print('STOCK_NPC_FIRING_POSE_SOURCE_OK: original callback and read-only native effector; exact sight/cover composition, no fire replay')

#!/usr/bin/env python3
"""Read-only validation of actual pinned CWound persistence prerequisites, no build."""
from pathlib import Path
import subprocess, sys, ast
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
def read(path):return (engine/'src'/path).read_text(encoding='utf-8-sig')
wound=read('xrGame/Wound.cpp');condition=read('xrGame/EntityCondition.cpp')
assert '#define WOUND_MAX 10.f' in wound
assert 'output_packet.w_float_q8(m_Wounds[i], 0.f, WOUND_MAX)' in wound and 'void CWound::AddHit' in wound
assert 'm_Wounds[hit_type] += hit_power' in wound
assert 'output_packet.w_u8((u8)m_WoundVector.size())' in condition
assert 'pWound->AddHit(hit_power * ::Random.randF' in condition # must not use stock random AddWound to restore
assert 'BleedingSpeed() * m_fDeltaTime * m_change_v.m_fV_Bleeding' in condition
assert 'ChangeBleeding(m_change_v.m_fV_WoundIncarnation * m_fDeltaTime)' in condition
assert 'std::remove_if(m_WoundVector.begin(), m_WoundVector.end(), &RemoveWoundPred)' in condition
assert 'Level().GetGameTime()' in condition
native=(root/'adapters/openxray16/managed_wound_native.inc').read_text()
assert 'static_assert(ALife::eHitTypeMax==oxrmp::managed_wound::hit_types' in native
assert 'm_WoundVector.size()>mw::max_rows' in native and 'wound->GetBoneNum()>=rig->LL_BoneCount()' in native
assert 'wound->GetParticleBoneNum()!=BI_NONE' in native and 'wound->GetDestroy()' in native
assert 'snapshot.rows.reserve(m_WoundVector.size())' in native and 'mw::bits(wound->TypeSize' in native
assert 'staged.reserve(snapshot.rows.size())' in native and 'xr_new<CWound>(u16(row.bone))' in native
assert native.index('staged.reserve(snapshot.rows.size())')<native.index('m_WoundVector.swap(staged);m_bIsBleeding=snapshot.bleeding')
assert native.index('m_WoundVector.swap(staged);m_bIsBleeding=snapshot.bleeding')<native.index('const auto readback=OXRMP_CaptureWounds(owner)')
assert 'm_WoundVector.swap(staged);m_bIsBleeding=false;return false;' in native
assert 'wound->AddHit(mw::value(row.size_bits[type]),kind)' in native
assert native.index('CEntityCondition::UpdateHealth();')<native.index('CEntityCondition::UpdateWounds();')<native.index('OXRMP_CommitHealthPowerDeltas();')
assert 'step<=wound_clock_step_' in native and 'game_time<wound_clock_game_' in native and 'game_time-wound_clock_game_>5000' in native
assert 'level->GetGameTime()' in native and 'body_native_exact(actual)' in native
assert 'CEntityCondition::UpdateCondition(' not in native and 'CActor::Hit(' not in native and 'AddWound(' not in native
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'r->participant->capture_wounds(step)' in registry and 'if(!wounds||!wounds->rows.empty()||wounds->bleeding)return false;' in registry
assert 'advance_wound_clock(' not in registry # no wound gameplay admission yet
assert 'wound_clock_bound_=false;wound_clock_step_=0;wound_clock_game_=0;' in (root/'adapters/openxray16/native_host_body_owner.inc').read_text()
patch=(root/'tools/patch_host_body.py').read_text();assert 'OXRMP_CaptureWounds' in patch and 'OXRMP_RestoreWounds' in patch
ast.parse(patch)
print('PINNED_MANAGED_WOUND_NATIVE_SOURCE_OK (actual exact CWound snapshot/staged restore/stock health-step owner, unsupported checkpoint veto; no live damage)')

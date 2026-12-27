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
assert 'if(GodMode()){' in native and 'if(metabolism&&psActorFlags.test(AF_GODMODE_RT))' in native and 'SetConditionDeltaTime(seconds);UpdateSatiety();SetConditionDeltaTime(0.f);' in native
tick=native[native.index('bool CActorCondition::OXRMP_TickWounds'):native.index('namespace oxrmp::native_guest')]
assert tick.index('CEntityCondition::UpdateHealth();')<tick.index('CEntityCondition::UpdateWounds();')<tick.index('OXRMP_CommitHealthPowerDeltas();')
assert 'if(step==wound_clock_step_)' in native and 'managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,game_time)' in native
assert 'step<wound_clock_step_' in native and 'game_time<wound_clock_game_' in native and 'elapsed>5000' in native
assert native.index('if(step<wound_clock_step_||game_time<wound_clock_game_)return false;')<native.index('if(step==wound_clock_step_)')
assert 'level->GetGameTime()' in native and 'body_native_exact(actual)' in native
assert 'CEntityCondition::UpdateCondition(' not in native and 'CActor::Hit(' not in native and 'AddWound(' not in native
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'checkpoint_managed_ruck(h,lease,binding,step)' in registry
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
ruck=(root/'adapters/openxray16/managed_stock_ruck.hpp').read_text()
ruck_registry=(root/'adapters/openxray16/managed_ruck_registry.inc').read_text()
pending=(root/'adapters/openxray16/pending_inventory_native.inc').read_text()
assert 'pending_first_->owner.same(owner)&&custody_.owns(owner)' in pending
assert 'r.managed->wound_fresh=pending_inventory::managed_first_pending(owner)' in ruck_registry
assert ruck_registry.index('managed_first_pending(owner)')<ruck_registry.index('confirm_managed_first(owner,*stocked)')
assert 'inventory_source.wounds.reset();' in ruck_registry and '*stocked==inventory_source' in ruck_registry
assert 'seed.wounds.has_value()||m.wound_fresh' in frame and 'if(m.wound_fresh&&seed.wounds)return false;' in frame
assert 'if(!actual_clear||!actual_clear->rows.empty()||actual_clear->bleeding)return false;' in frame
assert frame.index('p.restore_wounds(step,restore)')<frame.index('m.ruck->bind_wound_capture')<frame.index('*readback==expected')
assert 'std::optional<std::optional<managed_wound::Snapshot>>{std::in_place,std::nullopt}' in frame
assert 'if(!actual->rows.empty()||actual->bleeding)return {};' in frame
assert 'if(r.managed->wound_known)return r.participant->advance_wound_clock(step);' in frame
assert 'if(!observe_wound_step(*r,current_step))return fault();' in frame
assert frame.index('if(!before_alive)return terminal_ack(before)')<frame.index('observe_wound_step(*r,current_step)')<frame.index('native_life.observe_wound_clock(')<frame.index('consume_managed_damage(*r,current_step,exact_ack)')
assert frame.index('sample_managed_life(&r,r.lease,r.member,step)')<frame.index('if(!retire_ruck(r))return false;')
assert 'guest_motion::living_health(hp)' in frame and 'r->actor->set_health(hp)' in frame and 'r->actor->get_health()!=hp' in frame
assert 'WoundCapture wound_capture_' in ruck and 's.wounds=*wound;' in ruck
# Only already accepted actual stock FireWound or closed melee marker
# may add a wound, with independently known current durable ownership.
projectile=(root/'adapters/openxray16/managed_projectile_native.inc').read_text()
assert 'const bool add_wound=durable_wounds&&(!armor||armor->adds_wound)&&wound_power*.5f>0.f;' in projectile
assert 'hit.add_wound=add_wound;' in projectile and 'm_WoundVector.empty()' in projectile
assert 'hit.durable_wounds!=wound_clock_bound_' in projectile
assert 'managed_projectile::wound_follows(*before,*after,bone,' in projectile and 'const auto type=melee?ALife::eHitTypeWound:ALife::eHitTypeFireWound;' in projectile
assert 'ruck_&&body_native_exact(step)&&wound_clock_current(step)&&capture_wounds(step,armor).has_value()' in native
assert 'ConditionHit(' not in frame
assert 'wound_clock_bound_=false;wound_clock_step_=0;wound_clock_game_=0;' in (root/'adapters/openxray16/native_host_body_owner.inc').read_text()
patch=(root/'tools/patch_host_body.py').read_text();assert 'OXRMP_CaptureWounds' in patch and 'OXRMP_RestoreWounds' in patch
ast.parse(patch)
print('PINNED_MANAGED_WOUND_NATIVE_SOURCE_OK (actual exact CWound snapshot/staged restore/stock health-step owner, exact live V3 capture/clock and legacy fail-closed; exact actual stock firearm wound receipt)')

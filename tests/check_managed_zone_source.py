#!/usr/bin/env python3
"""Read-only actual stock anomaly pulse source oracle (no native build)."""
import pathlib, sys
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
import patch_managed_zone as patch
pin=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
result=patch.edits(pin,{})
zone=result[pin/'src/xrGame/CustomZone.cpp'].decode()
mosq=result[pin/'src/xrGame/MosquitoBald.cpp'].decode()
header=result[pin/'src/xrGame/MosquitoBald.h'].decode()
source=(root/'adapters/openxray16/managed_zone_native.hpp').read_text()
impl=(root/'adapters/openxray16/runtime_impl.hpp').read_text()
# Original scheduler/phase and duplicate-frame gate remain; exactly one hook
# after the ordinary object's original Affect loop.
affect=zone.split('void CCustomZone::AffectObjects()',1)[1].split('void CCustomZone::UpdateBlowout()',1)[0]
assert affect.index('if (m_dwAffectFrameNum == Device.dwFrame)') < affect.index('if (Device.dwPrecacheFrame)') < affect.index('Affect(&(*it))') < affect.index('managed_zone_native::pulse(*this)')
assert zone.count('managed_zone_native::pulse(')==1
assert 'm_dwBlowoutExplosionTime >= (u32)m_iPreviousStateTime && m_dwBlowoutExplosionTime < (u32)m_iStateTime' in zone
assert 'OXRMP_ManagedBlowout' in header and 'OXRMP_PrimaryHit' in header
stock=mosq.split('void CMosquitoBald::Affect(SZoneObjectInfo* O)',1)[1].split('void CMosquitoBald::UpdateSecondaryHit()',1)[0]
assert 'OXRMP_PrimaryHit(*pGameObject' in stock and 'CreateHit(pGameObject->ID()' in stock and 'PlayHitParticles(pGameObject)' in stock
assert 'm_iPreviousStateTime' in mosq and 'm_dwAffectFrameNum != frame' in mosq and 'm_owner_id != u32(-1)' in mosq
assert mosq.count('power = Power(dist > 0.f ? dist : 0.f, Radius());')==1
assert 'visit_managed_attention' in source and 'managed_zone_ready' in source and 'record_managed_zone' in source
assert 'current_zone->OXRMP_ManagedTouch' in source and 'feel_touch_contact(&target)' in mosq
assert 'zone->OXRMP_PrimaryHit' in source and 'zone->OXRMP_SecondaryHit' in source
assert 'typeid(zone)!=typeid(CMosquitoBald)' in source and 'CSE_ALifeAnomalousZone' in source and 'host_world_row' in source
assert 'physics_world()->StepsNum()' in source and 'p.step==solved.step' in source and 'p.frame!=Device.dwFrame' in source
assert 'm_ObjectInfoMap' not in source and 'feel_touch_new' not in source and 'GE_HIT' not in source
assert 'checkpoint_clear()' in source and 'stock_destroyed()' in source
assert impl.index('native_guest_host_runtime::update();') < impl.index('managed_zone_native::refresh_owner_frame();')
# Both native zone lanes share the stock effect-frame guard. The original
# secondary loop/early-outs and original per-object condition event remain;
# only normal completion becomes a local source for the protected companion.
secondary=mosq.split('void CMosquitoBald::UpdateSecondaryHit()',1)[1]
assert secondary.index('if (m_dwAffectFrameNum == Device.dwFrame)') < secondary.index('m_dwAffectFrameNum = Device.dwFrame')
assert secondary.index('m_oxrmp_secondary_completed = false;') < secondary.index('if (Device.dwPrecacheFrame)')
assert secondary.index('if (!pGameObject)') < secondary.index('zone_ignore') < secondary.index('OXRMP_SecondaryHit(*pGameObject')
assert secondary.index('OXRMP_SecondaryHit(*pGameObject') < secondary.index('CreateHit(pGameObject->ID()') < secondary.index('m_oxrmp_secondary_completed=true;')
assert secondary.index('m_oxrmp_secondary_completed=true;') < secondary.index('managed_zone_native::secondary_pulse(*this)')
assert mosq.count('managed_zone_native::secondary_pulse(*this)')==1
assert mosq.count('power = m_fSecondaryHitPower * RelativePower(dist > 0.f ? dist : 0.f, Radius());')==1
assert 'OXRMP_ManagedSecondaryPulse' in header and 'OXRMP_SecondaryHit' in header
assert 'const auto source=proof(zone,secondary)' in source
assert 'seen[i]==source->id' in source and 'seen[seen_count++]=source->id' in source # same cross-lane once
assert 'capture_pulse(zone,false)' in source and 'capture_pulse(zone,true)' in source
assert 'p.source.phase.secondary' in source and 'power<=(secondary?0.f:.01f)' in source
proof=mosq.split('bool CMosquitoBald::OXRMP_ManagedSecondaryPulse',1)[1].split('bool CMosquitoBald::OXRMP_PrimaryHit',1)[0]
assert 'm_oxrmp_secondary_completed' in proof and 'm_oxrmp_secondary_frame != frame' in proof and 'm_oxrmp_secondary_time != Device.dwTimeGlobal' in proof
assert 'm_dwAffectFrameNum != frame' in proof and 'm_zone_flags.test(eUseSecondaryHit)' in proof
assert 'm_eZoneState != eZoneStateAwaking && m_eZoneState != eZoneStateBlowout && m_eZoneState != eZoneStateAccumulate' in proof
assert 'm_oxrmp_secondary_completed && m_oxrmp_secondary_frame == frame' in mosq.split('bool CMosquitoBald::OXRMP_ManagedBlowout',1)[1].split('bool CMosquitoBald::OXRMP_ManagedSecondaryPulse',1)[0]
print('PINNED_MANAGED_ZONE_SOURCE_OK (real primary or completed secondary stock callback, shared frame, exact native contact, original hit recipes)')

"""Exact stock zone phase/contact condition bridge; no radiation/psy/fake HP."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
stock=Path(sys.argv[1])/'src/xrGame' if len(sys.argv)>1 else root/'engines/openxray16/src/xrGame'
zone=(stock/'MosquitoBald.cpp').read_text(encoding='utf-8-sig')
assert 'Power(dist > 0.f ? dist : 0.f, Radius())' in zone and 'CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0,' in zone
assert 'AffectObjects();' in (stock/'CustomZone.cpp').read_text(encoding='utf-8-sig')
condition=(root/'adapters/openxray16/managed_zone_damage_native.inc').read_text()+'\n'+(root/'adapters/openxray16/managed_zone_damage_native.hpp').read_text()
provider=(root/'adapters/openxray16/managed_zone_registry.inc').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
queue=(root/'adapters/openxray16/managed_zone_damage.hpp').read_text()
def ordered(source,*seams):
    at=0
    for seam in seams: at=source.index(seam,at)+len(seam)
for kind in ('eHitTypeBurn','eHitTypeLightBurn','eHitTypeChemicalBurn','eHitTypeShock'):
    assert kind in condition
assert 'eHitTypeRadiation' not in condition and 'eHitTypeTelepatic' not in condition
ordered(condition,'OXRMP_ZoneDamageReady(', 'OXRMP_ApplyZoneDamage(', 'CDamageManager::HitScale(', 'hit.add_wound=false', 'CEntityCondition::ConditionHit(', 'OXRMP_CommitHealthPowerDeltas()', 'OXRMP_ClampHealthPower()')
ordered(provider,'managed_damage_owner(', 'prepare_zone_damage(', 'GetHitType()', 'managed_zone_stock::pulse(*zone,Device.dwFrame,secondary,pulse)', 'host_world_row(', 'zones.push(')
assert 'eZoneStateBlowout' in provider and 'managed_zone_stock::family(*zone)' in provider and 'm_owner_id!=u32(-1)' in provider
assert 'managed_zone_stock::entity_matches(*zone,*cse)' in provider and 'pulse.secondary!=secondary' in provider and 'pulse.state!=u8(zone->ZoneState())' in provider
assert 'story_objects().object(cse->m_story_id,true)!=cse' in provider
assert 'hit.secondary' in condition and 'power<=(secondary?0.f:.01f)' in condition and 'x.power>(x.secondary?0.f:.01f)' in queue
assert 'order' in queue and 'serial<=last_' in queue
ordered(frame,'consume_managed_damage(', 'apply_static_impact(', 'native_life.observe(', 'managed_medkit_step(', 'controller.observe(')
assert 'advanced&&p.actor_->g_Alive()&&!p.apply_static_impact(' in frame # lethal old pulse cannot lose its terminal vote to later solver read
assert 'zones.pending()' in registry[registry.index('bool managed_checkpoint_clear()'):registry.index('bool close_managed(bool boundary)')]
print('managed stock zone HP/power and exact native source, ordered receipts before terminal/medkit/pose')

# Source-check the actual ordinary stock schedule/activation and its
# already-supported real explosion callback, never a synthetic HP tick.
import runpy
patcher=runpy.run_path(str(root/'tools/patch_managed_zone.py'))
generated=patcher['edits'](stock.parent.parent,{})
original=(stock/'CustomZone.cpp').read_text(encoding='utf-8-sig')
assert 'm_zone_flags.set(eZoneIsActive, FALSE);' in original
assert 'void CCustomZone::CheckForAwaking()' in original and 'SwitchZoneState(eZoneStateAwaking)' in original
assert 'if (m_zone_flags.test(eZoneIsActive))\n            SwitchZoneState(eZoneStateBlowout);' in original
assert 'u_EventGen(P, GE_ZONE_STATE_CHANGE, ID());' in original and 'OnStateSwitch(EZoneState(S));' in original
overlay=generated[stock/'CustomZone.cpp'].decode('utf-8-sig').replace('\r\n','\n')
schedule=overlay[overlay.index('void CCustomZone::shedule_Update('):overlay.index('void CCustomZone::CheckForAwaking()')]
ordered(schedule,'m_zone_flags.set(eZoneIsActive, FALSE)','feel_touch_update(P, s.R)','info.zone_ignore == false',
        'if (!m_zone_flags.test(eZoneIsActive) && oxrmp::managed_zone_native::active_contact(*this))',
        'm_zone_flags.set(eZoneIsActive, TRUE)','CheckForAwaking()','inherited::shedule_Update(dt)')
assert schedule.count('managed_zone_native::active_contact(*this)')==1 and 'm_ObjectInfoMap.push_back' not in schedule
mosquito=generated[stock/'MosquitoBald.cpp'].decode('utf-8-sig').replace('\r\n','\n')
active=overlay[overlay.index('bool CCustomZone::OXRMP_ManagedActivationReady'):overlay.index('bool CCustomZone::OXRMP_ManagedPrimaryPulse')]
for guard in ('m_bBlowoutOnce','m_zone_flags.test(eUseSecondaryHit) && (!allow_secondary || !std::isfinite(m_fSecondaryHitPower)','eSpawnBlowoutArtefacts','eUseOnOffTime','eIgnoreSmall',
              'm_dwBlowoutExplosionTime >= u32(m_StateTime[eZoneStateBlowout])','feel_touch_disable',
              'std::find(feel_touch.begin(), feel_touch.end(), &target)','row.object == &target','form->Owner() != this'):
    assert guard in active
ordered(active,'target.Center(body.P)','sphere.intersect(body)','feel_touch_contact(&target)')
assert 'CreateHit(' not in active and 'SwitchZoneState(' not in active and 'enter_Zone(' not in active
bridge=(root/'adapters/openxray16/managed_zone_native.hpp').read_text()
assert 'managed_zone_stock::entity_matches(zone,*entity)' in bridge and 'story_objects().object(entity->m_story_id,true)!=entity' in bridge
contact=bridge[bridge.index('static bool observe_active_contact(CCustomZone& zone'):bridge.index('static void capture_pulse(')]
ordered(contact,'hint_current()','physics_world()->StepsNum()','owned_shape(zone)','visit_managed_attention(',
        'same_lifetime(lease)','solved.step!=step','Level().Objects.net_Find(guest.ID())','source->same(*checked)',
        'managed_zone_stock::contact(zone,target,awaken_hairs,stock_speed)','managed_zone_ready','contact=true','physics_world()->StepsNum()!=step','source->same(*checked)')
assert 'record_managed_zone(' not in contact and 'SwitchZoneState(' not in contact
ordinary=mosquito[mosquito.index('void CMosquitoBald::Affect('):mosquito.index('void CMosquitoBald::UpdateSecondaryHit()')]
assert 'CreateHit(' in ordinary and 'OXRMP_PrimaryHit(' in ordinary
assert 'managed_zone_native::pulse(*this)' in overlay and 'BornArtefact();' in overlay
# Actual secondary scheduling is still native, not managed time or a loop
# invented by the adapter. Predicate and exact frame originate in stock.
assert 'm_zone_flags.test(eUseSecondaryHit) && m_eZoneState != eZoneStateIdle && m_eZoneState != eZoneStateDisabled' in original
assert 'UpdateSecondaryHit();' in original
secondary=mosquito[mosquito.index('void CMosquitoBald::UpdateSecondaryHit()'):]
ordered(secondary,'if (m_dwAffectFrameNum == Device.dwFrame)','m_dwAffectFrameNum = Device.dwFrame','m_oxrmp_secondary_completed = false',
    'if (Device.dwPrecacheFrame)','if (!pGameObject)','zone_ignore','OXRMP_SecondaryHit(*pGameObject','CreateHit(pGameObject->ID()',
    'm_oxrmp_secondary_frame=Device.dwFrame','m_oxrmp_secondary_time=Device.dwTimeGlobal','m_oxrmp_secondary_completed=true','managed_zone_native::secondary_pulse(*this)')
assert 'record_managed_zone(' not in secondary
assert 'managed_zone_stock::power(*zone' in bridge and 'zone->GetHitType(),u16(0),power,direction,secondary' in bridge
print('PINNED_MANAGED_ANOMALY_ACTIVATION_SOURCE_OK (actual stock touch census flag, existing state machine and primary explosion callback)')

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
closed=(root/'adapters/openxray16/managed_zone_stock_native.hpp').read_text()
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
assert 'with_managed_zone_member' in source and 'registry.managed_zone_ready' in source and 'registry.record_managed_zone' in source and 'visit_managed_attention' not in source
assert 'current_zone->OXRMP_ManagedTouch' in source and 'feel_touch_contact(&target)' in zone
# Genuine protected actors cannot satisfy ordinary getReady() by design.
# Check the actual generated private zone gate against the actor provider
# and physics owner, not merely the presence of the contact hook.
participant=(root/'adapters/openxray16/native_host_participant.inc').read_text()
assert '!a.getReady()&&!a.is_spawned()&&!a.Local()' in participant
touch=zone.split('bool CCustomZone::OXRMP_ManagedTouch(CActor& target)',1)[1].split('bool CCustomZone::OXRMP_ManagedPrimaryPulse',1)[0]
assert '!target.getReady()' not in touch and 'target.getReady() || target.is_spawned()' in touch
for guard in ('&target == g_actor','target.Local()','target.getEnabled()','target.getVisible()',
              'target.spatial.node_ptr','!target.Visual()','!target.GetCForm()',
              'Level().Objects.net_Find(target.ID())','!Level().Objects.OXRMP_ExactHostParticipant(&target)',
              'Level().CurrentEntity()==&target','Level().CurrentControlEntity()==&target',
              '!physics_world() || physics_world()->Processing()'):
    assert guard in touch
assert touch.index('OXRMP_ExactHostParticipant(&target)') < touch.index('oxrmp_host_participant_body_exact') < touch.index('target.Radius()')
assert touch.index('feel_touch_disable') < touch.index('feel_touch.begin()') < touch.index('m_ObjectInfoMap') < touch.index('dynamic_cast<CCF_Shape*>')
assert touch.index('sphere.intersect(body)') < touch.index('feel_touch_contact(&target)') < touch.index('g_pGameLevel==scene && physics_world()==world')
assert touch.count('oxrmp_host_participant_body_exact')==2 and 'still==step' in touch
assert all(x not in touch for x in ('setReady(', 'setVisible(', 'setEnabled(', 'feel_touch_new(', 'enter_Zone(', 'push_back('))
ordinary=zone.split('bool CCustomZone::feel_touch_contact(IGameObject* O)',1)[1].split('float CCustomZone::RelativePower',1)[0]
assert 'IsVisibleForZones()' in ordinary and 'GetCForm())->Contact(O)' in ordinary and 'object->feel_touch_on_contact(this)' in ordinary
assert 'getReady()' not in ordinary  # genuine Actor/CForm contact accepts the nonpublished protected body
assert '!p.lease.same_lifetime(lease)' in source and 'p.step==solved.step' in source

assert 'managed_zone_stock::power(*zone' in source and 'common.OXRMP_PrimaryHit' in closed and 'common.OXRMP_SecondaryHit' in closed
assert 'typeid(zone)==typeid(CMosquitoBald)' in closed and 'typeid(entity)==typeid(CSE_ALifeAnomalousZone)' in closed and 'host_world_row' in source
# CoP native alias registrations use these same concrete client/server
# families. Do not equate any arbitrary server/script subclass with a real
# native source or admit a mincer/moving/campfire family accidentally.
factory=(pin/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert all(x in factory for x in ('ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_MBALD',
    'ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_ACIDF',
    'ADD(CMosquitoBald, CSE_ALifeAnomalousZone, CLSID_Z_DEAD',
    'ADD(CMosquitoBald, CSE_ALifeAnomalousZone, make_clsid("ZS_MBALD")',
    'ADD(CHairsZone, CSE_ALifeZoneVisual, make_clsid("ZS_BFUZZ")'))
assert 'typeid(zone)==typeid(CMosquitoBald)&&common_factory(zone.GetClassId())' in closed
assert 'typeid(zone)==typeid(CHairsZone)&&hairs_factory(zone.GetClassId())' in closed
assert 'cls==CLSID_Z_MBALD||cls==CLSID_Z_ACIDF||cls==CLSID_Z_DEAD||cls==xray::make_clsid("ZS_MBALD")' in closed
assert 'cls==CLSID_Z_BFUZZ||cls==CLSID_Z_RUSTYH||cls==xray::make_clsid("ZS_BFUZZ")' in closed
assert 'entity.m_tClassID==zone.GetClassId()' in closed and 'typeid(entity)==typeid(CSE_ALifeZoneVisual)' in closed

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
assert 'm_oxrmp_secondary_completed&&m_oxrmp_secondary_frame==frame' in mosq.split('bool CMosquitoBald::OXRMP_ManagedBlowout',1)[1].split('bool CMosquitoBald::OXRMP_ManagedSecondaryPulse',1)[0]
assert 'OXRMP_ManagedPrimaryPulse(frame,pulse)' in mosq and 'bool CCustomZone::OXRMP_ManagedPrimaryPulse' in zone
print('PINNED_MANAGED_ZONE_SOURCE_OK (real primary or completed secondary stock callback, shared frame, exact native contact, original hit recipes)')

hairs=result[pin/'src/xrGame/HairsZone.cpp'].decode()
hairs_header=result[pin/'src/xrGame/HairsZone.h'].decode()
stock_hairs=(pin/'src/xrGame/HairsZone.cpp').read_text(encoding='utf-8-sig')
stock_visual=(pin/'src/xrGame/ZoneVisual.cpp').read_text(encoding='utf-8-sig')
factory=(pin/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'ADD(CHairsZone, CSE_ALifeZoneVisual, CLSID_Z_BFUZZ' in factory and 'ADD(CHairsZone, CSE_ALifeZoneVisual, CLSID_Z_RUSTYH' in factory
assert 'typeid(zone)==typeid(CHairsZone)' in closed and 'cls==CLSID_Z_BFUZZ||cls==CLSID_Z_RUSTYH||cls==xray::make_clsid("ZS_BFUZZ")' in closed
assert 'typeid(entity)==typeid(CSE_ALifeZoneVisual)' in closed and 'zone.Visual()->dcast_PKinematicsAnimated()' in closed
assert '*kind==Family::hairs)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out)' in closed
assert 'OXRMP_ManagedHairsContact' in hairs_header and 'OXRMP_HairsHit' in hairs_header
assert 'GetVelocityActual()' in stock_hairs and 'if (sp > m_min_speed_to_react)' in stock_hairs
assert 'P.y = pGameObject->Position().y;' in stock_hairs and 'Power(pGameObject->Position().distance_to(P), Radius())' in stock_hairs
awake=hairs.split('void CHairsZone::CheckForAwaking()',1)[1].split('void CHairsZone::Load(',1)[0]
assert awake.index('GetVelocityActual()')<awake.index('if (sp > m_min_speed_to_react)')<awake.index('hairs_awaking_contact(*this)')
assert awake.index('hairs_awaking_contact(*this)')<awake.rindex('SwitchZoneState(eZoneStateAwaking)')
assert 'm_ObjectInfoMap.push_back' not in awake
assert 'OXRMP_ManagedActivationReady(false)' in hairs and 'actual_speed>m_min_speed_to_react' in hairs
assert 'P.y=target.Position().y;' in hairs and 'Power(target.Position().distance_to(P),Radius())' in hairs
assert hairs.count('CreateHit(pGameObject->ID()')==1 and 'OXRMP_HairsHit(*pGameObject' in hairs
assert 'void CVisualZone::UpdateBlowout()' in stock_visual and 'inherited::UpdateBlowout();' in stock_visual and 'PlayCycle(m_attack_animation)' in stock_visual
movement=(pin/'src/xrGame/PHMovementControl.cpp').read_text(encoding='utf-8-sig')
assert 'm_character->GetSavedVelocity(vVelocity);' in movement and 'fActualVelocity = vVelocity.magnitude();' in movement
assert 'oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,body,&target,exact_step)' in source
assert 'exact_step!=step' in source and 'body->GetSavedVelocity(saved)' in source and 'stock_speed=saved.magnitude()' in source
assert 'observe_active_contact(zone,true)' in source and 'state!=CCustomZone::eZoneStateIdle' in source
# Every real stock source still enters its original once-per-frame
# lane, but the complete owner cohort receives distinct pending receipts.
assert 'source_capacity=64' in source and 'owner_capacity=bootstrap::max_managed_guests' in source
assert 'capacity=source_capacity*owner_capacity' in source
capture=source.split('static void capture_pulse(',1)[1].split('void pulse(',1)[0]
for token in ('hints_current()','seen_count==source_capacity','const auto owners=hints','step<hint.step',
              'std::count_if(pending.begin(),pending.end()','owners.size()','proof(zone,secondary)',
              'seen[i]==source->id','struct Reservation','pending[slots[i]].reset()',
              'Pulse{*source,hint.actor,hint.lease,hint.epoch,step','reserved[count++]=i','count!=owners.size()',
              'reservation.committed=true;seen[seen_count++]=source->id','deliver(captured)'):
    assert token in capture,token
assert capture.index('count!=owners.size()')<capture.index('seen[seen_count++]=source->id')<capture.index('deliver(captured)')
refresh=source.split('void refresh_owner_frame()',1)[1]
for token in ('visit_managed_sensory_party','observed.size()<owner_capacity','pose.body==solved.body',
              'actor.ID()==pose.id&&entity.ID==pose.id','else malformed=true','current&&!malformed&&!observed.empty()'):
    assert token in refresh,token
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
member=registry.split('bool visit_managed_zone_member(',1)[1].split('bool visit_managed_sensory_party(',1)[0]
for token in ('frame_active_','row->lease.same_lifetime(expected)','verified_managed_motion_scope','acknowledged_motion',
              'solved_body_observation','native_observation(*r)','pose->body==initial->sample.body',
              'static_cast<const CActor&>','static_cast<const CSE_ALifeCreatureActor&>','after->solved==initial->solved','after->sample==initial->sample'):
    assert token in member,token
runtime=(root/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
borrow=runtime.split('bool with_managed_zone_member(',1)[1].split('bool managed_zone_ready(',1)[0]
for token in ('same_lifetime(expected)','exact_live(p.participant.lease,p.participant.member)','owner_.frame',
              'registry.visit_managed_zone_member(expected','pose.member==member->player()','inspect(registry,actor,entity,lease,pose,solved)',
              'current&&visited&&exact_live(expected,*member)'):
    assert token in borrow,token
assert 'native_guest_host_runtime::managed_zone_ready(' not in source and 'native_guest_host_runtime::record_managed_zone(' not in source
assert 'with_managed_zone_member(p.lease' in source and 'with_managed_zone_member(hint.lease' in source
owner_frame=source.split('void begin_owner_frame()',1)[1].split('bool checkpoint_clear()',1)[0]
assert 'hints.clear()' in owner_frame and 'if(p&&!same_frame(*p))p.reset()' in owner_frame
assert 'c->epoch!=native::connection_epoch()' in owner_frame and 'c->scene!=addr(g_pGameLevel)' in owner_frame
assert 'else for(auto& c:radio_contacts)c.reset()' in refresh

assert 'row->source.id==source.id&&row->lease.same_lifetime(lease)' in source
assert 'r->source.id==id&&r->lease.same_lifetime(owner)' in source
assert 'forget_radio(p.source.id,p.lease)' in source and 'forget_radio(source->id,hint.lease)' in source
print('MANAGED_NATIVE_ZONE_PARTY_SOURCE_OK exact once-per-stock-source independent selected-owner delivery and field clocks, bounded all-member capture')
print('PINNED_MANAGED_HAIRS_SOURCE_OK (actual stock wake speed, original visual anomaly phase/primary calculation, exact native body)')

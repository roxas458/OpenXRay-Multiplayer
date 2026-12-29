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

# Retail aliases are NOT the direct C++ CSE types used by the dedicated
# server fallback. Their pinned Lua base exports each instantiate the
# exact native-derived dynamic ALife wrapper. Rejecting that wrapper
# silently disabled the actual stock CoP anomaly lanes.
import re, hashlib, zipfile
server=pin/'src/xrServerEntities'
classes=server/'xrServer_Objects_ALife_Monsters.h'
anom_script=server/'xrServer_Objects_ALife_Monsters_script.cpp'
visual_script=server/'xrServer_Objects_ALife_Monsters_script3.cpp'
macros=(server/'xrServer_script_macroses.h').read_text(encoding='utf-8-sig')
exports=(pin/'src/xrScriptEngine/ScriptExportMacros.hpp').read_text(encoding='utf-8-sig')
assert 'struct CWrapperAbstractDynamicALife : public T, public luabind::wrap_base' in macros
for n in (1,2):
    block=macros.split('#define luabind_class_dynamic_alife'+str(n),1)[1].split('#define ',1)[0]
    assert 'DEFINE_LUABIND_CLASS_WRAPPER_'+str(n)+'(a, CWrapperAbstractDynamicALife<a>' in block
    assert 'wrapper>(name)' in exports.split('#define DEFINE_LUABIND_CLASS_WRAPPER_'+str(n),1)[1].split('#define ',1)[0]
assert 'luabind_class_dynamic_alife1(CSE_ALifeAnomalousZone, "cse_anomalous_zone", CSE_ALifeCustomZone)' in anom_script.read_text()
assert 'luabind_class_dynamic_alife2(CSE_ALifeZoneVisual, "cse_zone_visual", CSE_ALifeAnomalousZone, CSE_Visual)' in visual_script.read_text()
assert 'OXRMP_ZONE_WRAPPER_WITNESS_PRESENT' in result[classes].decode()
for path,name,cls in ((anom_script,'OXRMP_ManagedAnomalyScriptWrapper','CSE_ALifeAnomalousZone'),
                      (visual_script,'OXRMP_ManagedVisualZoneScriptWrapper','CSE_ALifeZoneVisual')):
    generated=result[path].decode()
    assert 'bool '+name+'(const CSE_ALifeAnomalousZone& entity) noexcept' in generated
    assert 'return typeid(entity)==typeid(CWrapperAbstractDynamicALife<'+cls+'>);' in generated
    assert generated.count('void '+cls+'::script_register(lua_State* luaState)')==1
    assert 'bool '+name+'(const CSE_ALifeAnomalousZone&) noexcept;' in result[classes].decode()
for target in ('CMakeLists.txt','xrGame.vcxproj'):
    contents=(pin/'src/xrGame'/target).read_text()
    assert anom_script.name in contents and visual_script.name in contents
for path,client in (('MosquitoBald_script.cpp','CMosquitoBald'),('HairsZone_script.cpp','CHairsZone'),
                    ('mincer_script.cpp','CMincer'),('mincer_script.cpp','CRadioactiveZone')):
    assert 'class_<'+client+', CGameObject>("'+client+'")' in (pin/'src/xrGame'/path).read_text()
scope=closed.split('inline bool retail_zone_pair(',1)[1].split('inline bool pulse(',1)[0]
for guard in ('g_object_factory','pSettings->r_clsid','OXRMP_MatchesScriptPair','retail_zone_source_current()',
              'OXRMP_ManagedVisualZoneScriptWrapper(entity)','OXRMP_ManagedAnomalyScriptWrapper(entity)',
              'typeid(entity)==typeid(CSE_ALifeZoneVisual)','typeid(entity)==typeid(CSE_ALifeAnomalousZone)'):
    assert guard in scope,guard
assert 'dynamic_cast<const CSE_ALifeAnomalousZone*>' not in scope
pairs=re.findall(r'retail_zone_pair\(zone,entity,"([^"]+)","([^"]+)","([^"]+)",(true|false)\)',scope)
assert len(pairs)==5 and len(set(pairs))==5
for cls,client,srv,script in (('ZS_MBALD','CMosquitoBald','se_zones.se_zone_anom','zone_mbald_s'),
    ('ZS_BFUZZ','CHairsZone','se_zones.se_zone_visual','zone_bfuzz_s'),
    ('ZS_RADIO','CRadioactiveZone','se_zones.se_zone_anom','zone_radio_s'),
    ('ZS_MINCE','CMincer','se_zones.se_zone_anom','zone_mincer_s'),
    ('ZS_GALAN','CMincer','se_zones.se_zone_anom','zone_galant_s')):
    assert 'case xray::make_clsid("'+cls+'")' in scope
    assert (client,srv,script,'true' if cls=='ZS_BFUZZ' else 'false') in pairs
    assert scope.index('case xray::make_clsid("'+cls+'")') < scope.index('"'+script+'"')
memo=closed.split('inline bool retail_zone_source_current()',1)[1].split('inline bool retail_zone_pair',1)[0]
for guard in ('FS.m_Flags.test(CLocatorAPI::flNeedRescan)','xr_FS.get()','Device.dwFrame','native_load_serial()',
              'GEnv.ScriptEngine->lua()','cop_resource("$game_scripts$","se_zones.script",retail_zone_source)'):
    assert guard in memo,guard
if len(sys.argv)>2:
    assert len(sys.argv)==4 and sys.argv[2]=='--scripts'
    with zipfile.ZipFile(sys.argv[3]) as archive:
        retail_script=archive.read('scripts/se_zones.script')
        pin_literal=closed.split('cop::Pin retail_zone_source{',1)[1].split('};',1)[0]
        size=int(pin_literal.split(',',1)[0]);sha_bytes=bytes(int(v,16) for v in re.findall(r'0x([0-9a-f]{2})(?=[,}])',pin_literal))
        stamp=int(re.search(r'UINT64_C\(0x([0-9a-f]+)\)',pin_literal)[1],16)
        actual_stamp=0xcbf29ce484222325
        for byte in retail_script:actual_stamp=((actual_stamp^byte)*1099511628211)&((1<<64)-1)
        assert len(retail_script)==size==5963 and hashlib.sha1(retail_script).digest()==sha_bytes and stamp==actual_stamp
        assert hashlib.sha1(retail_script).hexdigest()=='10a616226d309c4994ee1a78e1b0d042614a8076'
        assert b'class "se_zone_anom" (cse_anomalous_zone)' in retail_script and b'class "se_zone_visual" (cse_zone_visual)' in retail_script
        registration=archive.read('scripts/class_registrator.script').decode('cp1251')
        for cls,client,srv,script in (('ZS_MBALD','CMosquitoBald','se_zones.se_zone_anom','zone_mbald_s'),
            ('ZS_BFUZZ','CHairsZone','se_zones.se_zone_visual','zone_bfuzz_s'),
            ('ZS_RADIO','CRadioactiveZone','se_zones.se_zone_anom','zone_radio_s'),
            ('ZS_MINCE','CMincer','se_zones.se_zone_anom','zone_mincer_s'),
            ('ZS_GALAN','CMincer','se_zones.se_zone_anom','zone_galant_s')):
            assert re.search(r'^\s*cs_register\s*\(object_factory,\s*"'+client+r'",\s*"'+re.escape(srv)+r'",\s*"'+cls+r'",\s*"'+script+r'"\)',registration,re.M),cls
print('PINNED_RETAIL_COP_ZONE_WRAPPER_SOURCE_OK exact Lua-derived native registered CSE, five original classes, no arbitrary derived entity')

# The stock zone scheduler and actual fast/slow border must also see a
# current acknowledged guest near the same native shape. Otherwise a
# remote guest's radio contact clock expired between host-camera-only
# schedule passes. Keep stock dt, phase, contact and rendering callbacks.
stock_zone=(pin/'src/xrGame'/'CustomZone.cpp').read_text(encoding='utf-8-sig')
stock_sched=(pin/'src/xrEngine'/'xrSheduler.cpp').read_text(encoding='utf-8-sig')
stock_game_object=(pin/'src/xrGame'/'GameObject.h').read_text(encoding='utf-8-sig')
assert 'Device.vCameraPosition.distance_to(Position()) / 200.f' in stock_game_object
assert '#define FASTMODE_DISTANCE (50.f)' in stock_zone
assert 'const u32 dwMin = _max(u32(30), schedulerData.t_min);' in stock_sched
assert 'u32 dwMax = (1000 + schedulerData.t_max) / 2;' in stock_sched
assert 'item.Object->shedule_Scale()' in stock_sched and 'item.Object->shedule_Update(' in stock_sched
assert 'float shedule_Scale() const override;' in result[pin/'src/xrGame/CustomZone.h'].decode()
assert 'float CCustomZone::shedule_Scale() const' in zone
assert 'managed_zone_native::schedule_scale(*this,inherited::shedule_Scale())' in zone
border=zone.split('// check "fast-mode" border',1)[1].split('UpdateOnOffState();',1)[0]
assert 'cam_distance > FASTMODE_DISTANCE && !m_zone_flags.test(eAlwaysFastmode) &&' in border
assert '!oxrmp::managed_zone_native::fast_near(*this, FASTMODE_DISTANCE)' in border
assert border.index('fast_near(')<border.index('o_switch_2_slow()')<border.index('o_switch_2_fast()')<border.index('UpdateWorkload(dt)')
for start,end in (('void CCustomZone::UpdateWorkload(u32 dt)','void CCustomZone::UpdateCL()'),
                  ('bool CCustomZone::AlwaysTheCrow()','void CCustomZone::CalcDistanceTo('),
                  ('void CCustomZone::o_switch_2_fast()','void CCustomZone::save(')):
    assert stock_zone.split(start,1)[1].split(end,1)[0]==zone.replace('\r\n','\n').split(start,1)[1].split(end,1)[0],start
near=source.split('std::optional<float> guest_boundary_distance(',1)[1].split('std::optional<Source> proof(',1)[0]
for guard in ('managed_alife_proximity::owner_view','view->fresh(view->scope,Clock::now())','view->era!=era',
              'GetCForm()->getSphere()','zone.XFORM().transform_tiny','distance_to(view->positions[n])',
              'std::max(0.f','owned_shape(zone)','source->shape.bounds','source->shape.world',
              'managed_alife_proximity::scope(ai().alife())','managed_alife_proximity::era().load',
              'zone.OXRMP_ManagedActivationReady(*kind==managed_zone_stock::Family::common)'):
    assert guard in near,guard
paced=source.split('float schedule_scale(const CCustomZone& zone,float stock)',1)[1].split('bool active_contact(',1)[0]
assert 'guest_boundary_distance(' in paced and '200.f' in paced and 'bool fast_near(' in paced
for forbidden in ('SwitchZoneState','UpdateWorkload','record_managed_zone','feel_touch_new','setEnabled','m_zone_flags','CreateHit'):
    assert forbidden not in near and forbidden not in paced,forbidden
# Distance predicate specification (not a runtime scheduling test). Stock
# camera wins when closer, a valid guest at sphere edge uses min interval,
# stale or unauthenticated/unsupported shape cannot alter anything.
def scale(stock,distances,radius,valid):
    if not valid or not distances:return stock
    best=max(0.,min(distances)-radius)/200
    return best if best<stock and best<1 else stock
assert scale(2.,[220,100,21],22,True)==0
assert scale(.02,[150,151,152],10,True)==.02
assert scale(2.,[5],100,False)==2.
assert scale(2.,[260],20,True)==2.
# Original clamped scheduler at scale 0 uses 30ms with default stock bounds,
# far-away scale >=1 uses 1000ms, longer than the existing exact field clock.
assert 30+(1000-30)*scale(2.,[20],25,True)==30
assert min(1000,30+(1000-30)*2.)>300
print('PINNED_GUEST_NEAR_ZONE_SCHEDULING_SOURCE_OK original phase/dt/fast-mode, actual same-level acknowledged cohort pacing')

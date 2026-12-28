"""Exact stock zone phase/contact and durable radiation and psyche; no fake HP."""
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
assert 'eHitTypeRadiation' in condition and 'eHitTypeTelepatic' in condition
stock_condition=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
rad_stock=stock_condition.split('case ALife::eHitTypeRadiation:')[1].split('case ALife::eHitTypeExplosion:')[0]
ordered(rad_stock,'m_fBoostRadiationProtection','GetHitImmunity(pHDS->hit_type) - m_fBoostRadiationImmunity','m_fDeltaRadiation += hit_power','return NULL')
for fact in ('durable_wounds&&durable_metabolism&&OXRMP_MetabolismClockReady(owner,armor)',
             'm_fBoostRadiationProtection==0.f&&m_fBoostRadiationImmunity==0.f','type!=ALife::eHitTypeRadiation&&type!=ALife::eHitTypeTelepatic&&!CanBeHarmed()',
             'actor_->conditions().GetHitImmunity(type)!=g_actor->conditions().GetHitImmunity(type)',
             'metabolism_clock_bound_||!damage_wound_owner(armor)','const float one_delta=(armor?armor->effective:power)*GetHitImmunity(type)',
             'm_fDeltaRadiation==one_delta&&m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&m_fDeltaPsyHealth==0.f',
             'm_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax)',
             '!actual||*actual!=expected||GetHealth()!=hp||(worn_field&&OXRMP_CapturePsyHealth(owner,outfit)!=psy)||!actual_wounds||*actual_wounds!=*wounds'):
    assert fact in condition, fact
assert 'm.metabolism_known&&m.wound_known' in provider and 'm.wound_capture_fault=true' in provider
assert 'r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r)' in provider
wound_tick=(root/'adapters/openxray16/managed_wound_native.inc').read_text()
ordered(wound_tick,'if(metabolism){','if(radiation_restore>0.f)BoostRadiationRestore(radiation_restore);','CEntityCondition::UpdateRadiation();','m_change_v.m_fV_Radiation=rad_base;')
assert 'm_fV_RadiationHealth * m_fRadiation * m_fDeltaTime' in stock_condition
ordered(condition,'OXRMP_ZoneDamageReady(', 'OXRMP_ApplyZoneDamage(', 'CDamageManager::HitScale(', 'hit.add_wound=false', 'CEntityCondition::ConditionHit(', 'OXRMP_CommitHealthPowerDeltas()', 'OXRMP_ClampHealthPower()')
ordered(provider,'managed_damage_owner(', 'prepare_zone_damage(', 'GetHitType()', 'managed_zone_stock::pulse(*zone,Device.dwFrame,secondary,pulse)', 'host_world_row(', 'zones.push(')
assert 'eZoneStateBlowout' in provider and 'managed_zone_stock::family(*zone)' in provider and 'm_owner_id!=u32(-1)' in provider
assert 'managed_zone_stock::entity_matches(*zone,*cse)' in provider and 'pulse.secondary!=secondary' in provider and 'pulse.state!=u8(zone->ZoneState())' in provider
assert 'story_objects().object(cse->m_story_id,true)!=cse' in provider
assert 'hit.secondary' in condition and 'power<=((secondary||scripted_telepatic)?0.f:.01f)' in condition and 'x.power>(x.secondary?0.f:.01f)' in queue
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
        'managed_zone_native::radioactive_contact(*this)',
        'if (!m_zone_flags.test(eZoneIsActive) && (oxrmp_radio || oxrmp::managed_zone_native::active_contact(*this)))',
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
ordered(contact,'hints_current()','physics_world()->StepsNum()','owned_shape(zone)','with_managed_zone_member(',
        'same_lifetime(lease)','solved.step!=step','Level().Objects.net_Find(guest.ID())','source->same(*checked)',
        'managed_zone_stock::contact(*exact,target,awaken_hairs,stock_speed)','managed_zone_ready','contact=true','physics_world()->StepsNum()!=step','source->same(*checked)')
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

# Distinct native CRadioactiveZone actual source; the private per-contact
# clock is only advanced by original schedule/contact and AffectObjects.
stock_radio=(stock/'RadioactiveZone.cpp').read_text(encoding='utf-8-sig')
radio=generated[stock/'RadioactiveZone.cpp'].decode('utf-8-sig').replace('\r\n','\n')
radio_hdr=generated[stock/'RadioactiveZone.h'].decode('utf-8-sig')
stock_hdr=(stock/'CustomZone.h').read_text(encoding='utf-8-sig')
assert 'SZoneObjectInfo() : f_time_affected(Device.fTimeGlobal)' in stock_hdr
assert 'if (!result)\n        UpdateBlowout();' in stock_radio
assert 'if (Sh->Shapes().size() == 1)' in stock_radio and 'return Radius();' in stock_radio
assert 'float OXRMP_FieldPower(const CGameObject&,float nearest_radius);' in radio_hdr
assert 'return Power(target.Position().distance_to(pos),nearest_radius);' in radio
assert 'float power = OXRMP_FieldPower(*O->object,nearest_shape_radius(O));' in radio
ordinary=radio.split('void CRadioactiveZone::Affect(')[1].split('void CRadioactiveZone::feel_touch_new')[0]
ordered(ordinary,'float one = 0.1f','O->f_time_affected + one > Device.fTimeGlobal','clamp(O->f_time_affected, tg - (one * 3), tg)',
        'float power = OXRMP_FieldPower','if (power < EPS)','float send_power = power * one','while (O->f_time_affected + one < tg)',
        'CreateHit(O->object->ID(), ID(), dir, send_power, BI_NONE','O->f_time_affected += one')
factory=(stock.parent/'xrServerEntities/object_factory_register.cpp').read_text()
assert 'ADD(CRadioactiveZone, CSE_ALifeAnomalousZone, CLSID_Z_RADIO' in factory and 'ADD(CRadioactiveZone, CSE_ALifeAnomalousZone, make_clsid("ZS_RADIO")' in factory
closed=(root/'adapters/openxray16/managed_zone_stock_native.hpp').read_text()
for fact in ('typeid(zone)==typeid(CRadioactiveZone)','Family::radiation','zone.GetHitType()==ALife::eHitTypeRadiation',
             'typeid(entity)==typeid(CSE_ALifeAnomalousZone)','OXRMP_FieldPower(target,*nearest)'):
    assert fact in closed, fact
assert 'if(*kind==Family::radiation)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out);' in closed
assert 'source.spawned!=Device.dwFrame||row->source.revision==source.revision' in bridge
assert 'row->source.same_lifetime(source)' in bridge and 'now-row->observed<=.3f' in bridge
assert 'zone.is_spawned()' in bridge and 'zone.spawn_time()' in bridge and 'zone.Local()' in bridge
assert 'if(radio&&(!current||!inspected||!contact))forget_radio(source->id,hint.lease);' in bridge
assert 'radio_contacts)c.reset()' in bridge and 'now-row->observed>.3f' in bridge
field=bridge.split('if(family&&*family==managed_zone_stock::Family::radiation)')[1].split('Fvector direction{};float power{},impulse{};')[0]
ordered(field,'managed_zone_stock::contact(*zone','remember_radio(*ready_source','managed_zone_stock::radiation_power','managed_zone_damage::field_plan',
        'if(!plan->count)','proof(*zone,false)','same_frame(p)','record_managed_zone(guest,pose,solved.step,++serial', 'BI_NONE,plan->dose,Fvector().set(0.f,0.f,0.f),false,plan->count',
        'remember_radio(*still','committed->affected=plan->affected')
assert 'field_plan(' not in contact and 'record_managed_zone(' not in contact
assert 'field!=(*family==managed_zone_stock::Family::radiation)' in provider
assert 'power!=*raw*.1f' in provider and 'managed_zone_damage::Impact hit' in provider and 'secondary,field,count' in provider
assert 'x.field)return field_kind(x.type)&&!x.secondary&&x.bone==UINT16_MAX&&x.count>=1&&x.count<=3' in queue
assert 'while(p.affected+one<now)' in queue and 'p.count==3||next<=p.affected' in queue
rad_native=condition[condition.index('if(type==ALife::eHitTypeRadiation){',condition.index('bool CActorCondition::OXRMP_ApplyZoneDamage')):].split('    if(field){',1)[0]
ordered(rad_native,'for(u8 i=0;i<count;++i){','CEntityCondition::ConditionHit(&hit)==nullptr','m_fDeltaRadiation==one_delta','mw::value(expected.radiation_bits)+one_delta','m_fRadiation+=m_fDeltaRadiation','OXRMP_CaptureMetabolism(owner,outfit)')
assert 'delta+=one_delta' not in rad_native
print('PINNED_MANAGED_RADIO_FIELD_SOURCE_OK (actual radio zone contact clock, original phase Power and grouped native radiation hits)')

# Actual ordinary bone-0 native telepathic condition receipt: distinct from
# stock field dose, synthetic health loss, emission script or legacy state.
psy_stock=stock_condition.split('case ALife::eHitTypeTelepatic:')[1].split('case ALife::eHitTypeLightBurn:')[0]
ordered(psy_stock,'m_fBoostTelepaticProtection','GetHitImmunity(pHDS->hit_type) - m_fBoostTelepaticImmunity',
    'ChangePsyHealth(-hit_power)','m_fHealthLost = hit_power * m_fHealthHitPart','m_fDeltaHealth -= CanBeHarmed() ? m_fHealthLost : 0',
    'm_fDeltaPower -= hit_power * m_fPowerHitPart','bAddWound = false')
assert 'm_fHitBoneScale' not in psy_stock
assert active.count('case ALife::eHitTypeTelepatic:')==1
assert overlay[overlay.index('bool CCustomZone::OXRMP_ManagedPrimaryPulse'):overlay.index('bool CCustomZone::feel_touch_contact')].count('case ALife::eHitTypeTelepatic:')==1
assert mosquito[mosquito.index('bool CMosquitoBald::OXRMP_ManagedSecondaryPulse'):mosquito.index('bool CMosquitoBald::OXRMP_PrimaryHit')].count('case ALife::eHitTypeTelepatic:')==1
ordered(provider,'managed_damage_owner(', 'prepare_zone_damage(','type==ALife::eHitTypeTelepatic&&(!r->managed->psy_known',
    '!r->managed->metabolism_known||!r->managed->wound_known','!complete_supply_scene(*r)',
    'managed_zone_native::stock_revision_current(expected.revision)','GetHitType()!=type','pulse.type!=static_cast<u16>(type)',
    'cse->m_tHitType!=type','geometry(*zone,*cse)','zones.push(')
assert 'const bool psyche=hit.type==managed_zone_damage::Kind::telepatic' in provider and '(!psyche||m.psy_known)' in provider
assert 'case ALife::eHitTypeTelepatic:return Kind::telepatic' in condition
assert 'case Kind::telepatic:return ALife::eHitTypeTelepatic' in condition
assert 'type==ALife::eHitTypeTelepatic&&(!psy_clock_bound_||!capture_psy(step,armor))' in condition
ordered(condition,'if(type==ALife::eHitTypeTelepatic){','durable_wounds&&durable_metabolism&&durable_psy',
    'OXRMP_MetabolismClockReady(owner,armor)&&OXRMP_PsyClockReady(owner,armor)','m_fBoostTelepaticProtection==0.f&&m_fBoostTelepaticImmunity==0.f')
psy_native=condition[condition.index('if(type==ALife::eHitTypeTelepatic){',condition.index('bool CActorCondition::OXRMP_ApplyZoneDamage')):]
ordered(psy_native,'OXRMP_CaptureMetabolism(owner,outfit)','OXRMP_CapturePsyHealth(owner,outfit)','OXRMP_CaptureWounds(owner,outfit)',
    'effective=(armor?armor->effective:power)*GetHitImmunity(type)','hp_delta=CanBeHarmed()','power_delta=-(effective*m_fPowerHitPart)',
    'expected_hp=GetHealth()','expected_invulnerability=m_fInvulnerableTime','expected_psy_word=meta::capture_psy(expected_psy)','if(worn_surge)*attempted=true','CEntityCondition::ConditionHit(&hit)==nullptr','m_fHealthLost==effective*m_fHealthHitPart',
    'm_fDeltaPsyHealth==-effective&&m_fDeltaHealth==hp_delta','m_fDeltaPower==power_delta&&m_fDeltaRadiation==0.f',
    'if(!stock_delta)','return false;','OXRMP_CommitHealthPowerDeltas();','m_fPsyHealth+=m_fDeltaPsyHealth;m_fDeltaPsyHealth=0.f',
    'meta::capture(m_fSatiety,GetRadiation(),GetPower(),GetMaxPower())','GetHealth()!=expected_hp||m_fInvulnerableTime!=expected_invulnerability','meta::capture_psy(GetPsyHealth())!=expected_psy_word',
    'if(!owner->g_Alive())return true;','actual_wounds&&*actual_wounds==*wounds&&actual_psy==expected_psy_word')
assert "const bool worn_surge=armor&&scripted_telepatic&&type==ALife::eHitTypeTelepatic&&!first_wave" in condition
assert "(!oxrmp::managed_zone_damage::worn_condition_type(type)&&!worn_surge&&!worn_field)" in condition
assert "if(worn_surge||worn_field)hit.add_wound=armor->adds_wound" in condition
assert 'CActor::Hit(' not in condition and '->Die(' not in condition and 'ChangeHealth(' not in psy_native
assert 'x.field)return field_kind(x.type)' in queue
assert 'psychic_field.type=Kind::telepatic' in (root/'tests/managed_zone_queue.cpp').read_text()
print('PINNED_MANAGED_TELEPATHIC_ZONE_SOURCE_OK exact existing ordinary native pulse, no-wound stock psyche/HP/power deltas only for V6 actual owner; no Lua surge claim')


# Exact stock ordinary no-wound armor branch shares the native owner wear
# transaction. LightBurn uses Burn immunity and the same stock HP bone
# multiplier; ChemicalBurn and Shock use the original unscaled HP part.
burn_stock=stock_condition.split('case ALife::eHitTypeLightBurn:')[1].split('case ALife::eHitTypeChemicalBurn:')[0]
ordered(burn_stock,'GetHitImmunity(ALife::eHitTypeBurn) - m_fBoostBurnImmunity','hit_power * m_fHealthHitPart * m_fHitBoneScale','bAddWound = false')
for name,next_name in [('eHitTypeChemicalBurn','eHitTypeShock'),('eHitTypeShock','eHitTypeRadiation')]:
    branch=stock_condition.split('case ALife::'+name+':')[1].split('case ALife::'+next_name+':')[0]
    assert 'm_fHealthLost = hit_power * m_fHealthHitPart;' in branch and 'm_fHitBoneScale' not in branch and 'bAddWound = false' in branch
native=(root/'adapters/openxray16/managed_zone_damage_native.inc').read_text()
worn=native[native.index('// Actual no-wound zone HP/power.'):];ordered(worn,'OXRMP_CaptureWounds(owner,outfit)',
    'type==ALife::eHitTypeBurn||type==ALife::eHitTypeLightBurn','GetHitImmunity(burn?ALife::eHitTypeBurn:type)',
    '(armor?armor->effective:power)*immunity','expected_hp=burn?effective*m_fHealthHitPart*scale:effective*m_fHealthHitPart',
    'if(attempted)*attempted=true','CEntityCondition::ConditionHit(&hit)','!actual&&m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp',
    'm_fDeltaPower==-expected_power','OXRMP_CommitHealthPowerDeltas()','OXRMP_CaptureWounds(owner,outfit)!=before')
assert worn.count('CEntityCondition::ConditionHit(&hit)')==1
assert 'SHit hit(power,actual_direction,nullptr,bone' in native and 'hit.add_wound=false' in native
assert '(field&&!worn_field)||count!=1||first_wave' in native and '(!oxrmp::managed_zone_damage::worn_condition_type(type)&&!worn_surge&&!worn_field)' in native
domain=(root/'adapters/openxray16/managed_zone_damage_native.hpp').read_text().split('bool worn_condition_type')[1].split('inline std::optional<Kind>')[0]
for kind in ('eHitTypeBurn','eHitTypeLightBurn','eHitTypeChemicalBurn','eHitTypeShock'):assert kind in domain
assert 'eHitTypeRadiation' not in domain and 'eHitTypeTelepatic' not in domain
ordered(provider,'target.GetOutfit()','!managed_zone_damage::worn_condition_type(type)','worn_condition_readback','managed_jacket_damage_source',
    'prepare_zone_damage(type,worn->jacket)','else if(!r->participant->prepare_zone_damage(type))',
    'applied=remote_zone_settle(r,hit,step)','applied=p.actor_->GetOutfit()?apply_worn_zone(r,hit,step):p.apply_zone_damage(hit)')
print('PINNED_MANAGED_WORN_ORDINARY_ZONE_SOURCE_OK exact original HP/power, no wound, original raw hit and one wear scope, no radiation/psy or live outfit activation')

# Exact original weak gravity anomaly: the installed CoP class is
# ZS_MBALD/CMosquitoBald (not CMincer). Native no-wound Strike damage
# differs from static self/BI_NONE and keeps original bone 0 armor wear.
strike_stock=stock_condition.split('case ALife::eHitTypeStrike:')[1].split('case ALife::eHitTypeFireWound:')[0]
ordered(strike_stock,'case ALife::eHitTypePhysicStrike:', 'GetHitImmunity(pHDS->hit_type) - m_fBoostStrikeImmunity','m_fHealthLost = hit_power * m_fHealthHitPart','m_fDeltaHealth -= CanBeHarmed() ? m_fHealthLost : 0','m_fDeltaPower -= hit_power * m_fPowerHitPart','bAddWound = false')
assert 'm_fHitBoneScale' not in strike_stock
assert 'ADD(CMosquitoBald, CSE_ALifeAnomalousZone, make_clsid("ZS_MBALD")' in factory
assert 'ADD(CMincer, CSE_ALifeAnomalousZone, make_clsid("ZS_MINCE")' in factory and 'ADD(CMincer, CSE_ALifeAnomalousZone, make_clsid("ZS_GALAN")' in factory
ordered(closed,'if(zone.GetHitType()==ALife::eHitTypeStrike)','typeid(zone)==typeid(CMosquitoBald)','xray::make_clsid("ZS_MBALD")','std::strcmp(name,"zone_mine_gravitational_weak")')
assert active.count('case ALife::eHitTypeStrike:')==1
assert overlay[overlay.index('bool CCustomZone::OXRMP_ManagedPrimaryPulse'):overlay.index('bool CCustomZone::feel_touch_contact')].count('case ALife::eHitTypeStrike:')==1
assert mosquito[mosquito.index('bool CMosquitoBald::OXRMP_ManagedSecondaryPulse'):mosquito.index('bool CMosquitoBald::OXRMP_PrimaryHit')].count('case ALife::eHitTypeStrike:')==1
assert 'case ALife::eHitTypeStrike:return Kind::strike' in condition and 'case Kind::strike:return ALife::eHitTypeStrike' in condition
ordered(condition,'if(type==ALife::eHitTypeStrike)','GetHitImmunity(type)==g_actor->conditions().GetHitImmunity(type)','if(type==ALife::eHitTypeStrike){','durable_wounds&&durable_metabolism&&OXRMP_CaptureMetabolism(owner,armor).has_value()','m_fBoostStrikeImmunity==0.f','const bool strike=type==ALife::eHitTypeStrike,checked=armor||strike','OXRMP_CaptureWounds(owner,outfit)','physiology=strike?OXRMP_CaptureMetabolism(owner,outfit)','expected_physiology->power_bits=','CEntityCondition::ConditionHit(&hit)','stock_result=!checked||(!actual','OXRMP_CommitHealthPowerDeltas()','OXRMP_CaptureWounds(owner,outfit)!=before','OXRMP_CaptureMetabolism(owner,outfit)==expected_physiology')
armor=(root/'adapters/openxray16/managed_projectile_registry.inc').read_text()
ordered(armor,'strike=type==ALife::eHitTypeStrike&&bone==static_cast<s16>(BI_NONE)','zone=!strike&&managed_zone_damage::worn_condition_type(type)','(strike?(bone!=static_cast<s16>(BI_NONE)||ap!=0.f)', '(zone&&(bone!=0||ap!=0.f))','prepare_stock_armor_wear(owner,exact,owned,power,bone,ap,!strike&&!zone,type)')
assert 'type==ALife::eHitTypeStrike&&(!r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r))' in provider
assert '(type==ALife::eHitTypeStrike&&*family!=managed_zone_stock::Family::common&&*family!=managed_zone_stock::Family::gravity)' in provider
assert 'const bool strike=hit.type==managed_zone_damage::Kind::strike' in provider
# The stock living actor physics hit STOPS grounded/wall motion for strike,
# burn and shock. It never uses the nominal zone impulse in those domains.
move=(stock/'PHMovementControl.cpp').read_text(encoding='utf-8-sig')
apply=move[move.index('void CPHMovementControl::ApplyHit('):move.index('void CPHMovementControl::SetFrictionFactor')]
ordered(apply,'m_character->CastActorCharacter()', 'Environment() == CPHMovementControl::peOnGround || Environment() == CPHMovementControl::peAtWall','case ALife::eHitTypeBurn','case ALife::eHitTypeShock','case ALife::eHitTypeStrike','SetVelocity(Fvector().set(0, 0, 0))','if (hit_type == ALife::eHitTypeExplosion || hit_type == ALife::eHitTypeWound)','ApplyImpulse(dir, P)')
physics=(stock/'CharacterPhysicsSupport.cpp').read_text(encoding='utf-8-sig')
ordered(physics[physics.index('void CCharacterPhysicsSupport::in_Hit('):],'if (!(m_pPhysicsShell && m_pPhysicsShell->isActive()))','if (!is_killing && m_EntityAlife.g_Alive())','m_PhysicMovementControl->ApplyHit(H.direction(), H.phys_impulse(), H.type())')
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
stop=body[body.index('bool HostParticipant::apply_zone_motion('):body.index('bool HostParticipant::active_body_intact()')]
ordered(stop,'step<=hit.step','zd::stops_ground_motion','actor_->g_Alive()','actor_->PPhysicsShell()','active_body_intact()','support->Type()!=CCharacterPhysicsSupport::etActor','support->m_eState!=CCharacterPhysicsSupport::esAlive','support->m_flags.test(CCharacterPhysicsSupport::fl_block_hit)','body->PhysicsRefObject()!=actor_','oxrmp_read_host_participant_body','before.step!=step','body->CheckInvironment()','struct Restore','movement->CheckEnvironment(before.foot)','movement->Environment()!=expected','movement->ApplyHit(','0.f,*type','oxrmp_read_host_participant_body','after.step!=step','before.foot.x!=after.foot.x','env==peInAir?before.velocity.x==after.velocity.x','after.velocity.x==0.f')
assert 'ApplyImpulse(' not in stop and 'SetPosition(' not in stop and 'CActor::Hit(' not in stop
ordered(provider,'p.apply_zone_damage(hit)','p.actor_->g_Alive()&&!p.apply_zone_motion(hit,step)','last=hit.order')
print('PINNED_MANAGED_GRAVITY_STRIKE_SOURCE_OK exact CoP weak native gravity source, actual no-wound health/power/armor effect and stock living ground/wall movement stop; no synthetic impulse')

# Exact original strong/average CMincer living-only branch, unlike weak
# mosquito-bald. The original source itself computes the fifth-power pull;
# only actual BlowoutState/AffectObjects can witness a managed force or hit.
stock_gravi=(stock/'GraviZone.cpp').read_text(encoding='utf-8-sig')
stock_mincer=(stock/'Mincer.cpp').read_text(encoding='utf-8-sig')
stock_whirl=(stock/'TeleWhirlwind.cpp').read_text(encoding='utf-8-sig')
gravi=generated[stock/'GraviZone.cpp'].decode('utf-8-sig')
mincer=generated[stock/'Mincer.cpp'].decode('utf-8-sig')
ordered(stock_gravi,'bool CBaseGraviZone::BlowoutState()', 'UpdateBlowout();','AffectObjects();')
ordered(stock_gravi,'ThrowInCenter(zone_center)','GO->Center(go_center)','CheckAffectField(GO, dist_to_radius) && CanApplyPhisImpulse','AffectPull(GO, throw_in_dir, dist)','m_dwBlowoutExplosionTime < (u32)m_iPreviousStateTime','AffectPull(GO, throw_in_dir, BlowoutRadiusPercent(GO) * Radius())','AffectThrow(O, GO, throw_in_dir, dist)')
assert 'if (!smart_cast<CActor*>(EA))' in stock_mincer and 'inherited::AffectPullAlife(EA, throw_in_dir, dist)' in stock_mincer
assert 'm_fActorBlowoutRadiusPercent' in stock_mincer and 'm_telekinetics.Center()' in stock_mincer
for seam in ('void CTeleWhirlwindObject::raise(float step)','void CTeleWhirlwindObject::keep()','void CTeleWhirlwindObject::release()'):
    body=stock_whirl.split(seam,1)[1].split('\n}',1)[0]
    assert 'PPhysicsShell()' in body or 'm_pPhysicsShell' in body
    assert 'isActive()' in body
assert gravi.count('m_fThrowInImpulseAlive * rel_power * rel_power * rel_power * rel_power * rel_power')==1
assert 'AddControlVel(OXRMP_LivingPull(throw_in_dir,dist))' in gravi
plan=gravi.split('bool CBaseGraviZone::OXRMP_ManagedGravityPlan',1)[1].split('void CBaseGraviZone::AffectPullDead',1)[0]
ordered(plan,'actor.PPhysicsShell()','actor.Local()','BlowoutRadiusPercent(&actor)','ThrowInCenter(center);actor.Center(body)','CheckAffectField(&actor,dist/Radius())','const bool explosion=','pull=outer||!explosion','OXRMP_LivingPull(value,outer?dist:fraction*Radius())','power=Power(dist,Radius())')
assert 'CreateHit(' not in plan and 'Telekinesis().activate' not in plan and 'SetPosition(' not in plan
assert 'm_dwAffectFrameNum!=frame' in mincer and 'm_eZoneState!=eZoneStateBlowout' in mincer
assert 'm_fThrowInImpulseAlive,m_fActorBlowoutRadiusPercent' in mincer
for seam in ('typeid(zone)==typeid(CMincer)','ZS_MINCE','ZS_GALAN','zone_mine_gravitational_big','zone_gravi_zone','OXRMP_ManagedGravityPulse','OXRMP_ManagedGravityPlan'):
    assert seam in closed
lane=bridge.split('if(family&&*family==managed_zone_stock::Family::gravity)',1)[1].split('Fvector direction{};',1)[0]
ordered(lane,'gravity_plan(', 'proof(*zone,false)','same_frame(p)','if(pull)','record_managed_zone_pull','else if(raw>.01f','record_managed_zone(')
ordered(provider,'managed_zone_stock::geometry(*zone,*cse)','*family==managed_zone_stock::Family::gravity','OXRMP_ManagedTouch(actor)','gravity_plan(*zone,actor','pull!=gravity_pull','power!=raw','stock_revision_current(expected.revision)','controller.queue_zone_pull')
controller=(root/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
stock_calculate=move.split('void CPHMovementControl::Calculate(',1)[1].split('UpdateCollisionDamage()',1)[0]
ordered(stock_calculate,'if (bExernalImpulse)','vAccel.add(vExternalImpulse)','m_character->ApplyForce(vExternalImpulse)','vExternalImpulse.set(0.f, 0.f, 0.f)','bExernalImpulse = false','SetMaximumVelocity(mAccel / 10.f)','SetAcceleration(vAccel)')
queue_force=controller.split('bool HostController::queue_zone_pull(',1)[1].split('bool HostController::drive(',1)[0]
ordered(queue_force,'serial<=state_->zone_force_serial','exact_actor(state_->scope,true)!=&a','recheck(r,true)','bound(this,r)','r.step!=step','movement->bExernalImpulse!=bool(state_->zone_force_queued)','next.add(prior,incoming)','movement->AddControlVel(incoming)','state_->zone_force_queued=step')
force_drive=controller.split('if(state_->zone_force_queued){',1)[1].split('bool jumped=false',1)[0]
ordered(force_drive,'!force_authorized','force.x!=state_->zone_force.x','accel.add(force)','body->ApplyForce(force)','m->vExternalImpulse.set','m->bExernalImpulse=false','state_->zone_force_queued=0','state_->zone_force_applied=r->step','SetMaximumVelocity(accel.magnitude()/10.f)','SetAcceleration(accel)')
assert 'SetPosition(' not in force_drive and 'SetVelocity(' not in force_drive
assert 'facts.body_step>state_->zone_force_applied' in controller
assert 'const Fvector saved_input=accel;' in controller and 'a.NET_SavedAccel.set(saved_input)' in controller
assert 'controller.zone_pull_pending()' in registry[registry.index('bool managed_checkpoint_clear()'):registry.index('bool close_managed(bool boundary)')]
assert 'm.controller.zone_pull_pending()' in frame[frame.index('bool close_managed_participant('):]
assert '!m.controller.zone_pull_pending()' in (root/'adapters/openxray16/managed_sleep_registry.inc').read_text()
print('PINNED_MANAGED_MINCER_LIVING_PULL_SOURCE_OK (exact stock outer/inner force or explosion, per-owner native physical accumulator and genuine solve fence)')

# CoP ZS_RADIO is reused by original psychic, acidic and thermal field
# sections. Actual field receipt has zero direction, BI_NONE and one to
# three original separate small doses. It must not be reduced to the old
# bone-0 primary/secondary hit or an ordinary wound branch.
for prefix,typ in (('psychic','Telepatic'),('acidic','ChemicalBurn'),('thermal','LightBurn')):
    assert 'case ALife::eHitType'+typ+':' in closed
    for suffix in ('','_weak','_average','_strong'):
        assert '"zone_field_'+prefix+suffix+'"' in closed
assert 'typeid(zone)==typeid(CRadioactiveZone)&&zone.GetClassId()==xray::make_clsid("ZS_RADIO")' in closed
assert 'cop_field_section(zone.cNameSect().c_str(),zone.GetHitType())' in closed
assert 'row->type==type' in bridge and 'now,now,type}' in bridge
assert 'const auto type=zone->GetHitType();' in field
assert '*still,type,\n                BI_NONE,plan->dose' in field
assert 'zone_owner(target,pose,step,type,field)' in provider
assert 'if(field||!managed_zone_damage::worn_condition_type(type))return nullptr' in provider
assert 'unsupported_worn_field=hit.field&&p.actor_->GetOutfit()' in provider and 'r.managed->remote_active&&managed_zone_damage::field_kind(hit.type))unsupported_worn_field=false' in provider and 'rad||psyche||strike||hit.field' in provider
assert 'field&&(!r->managed->metabolism_known||!r->managed->wound_known||!complete_supply_scene(*r))' in provider
assert 'field_kind(Kind k)' in queue and 'Kind::radiation||k==Kind::telepatic||k==Kind::chemical_burn||k==Kind::light_burn' in queue
assert 'if(!field&&type!=ALife::eHitTypeRadiation&&type!=ALife::eHitTypeTelepatic&&!CanBeHarmed())' in condition
# Original hit processing commits each packet, not an aggregated damage
# multiple. Verify native delta, health/last-chance and physiology readback
# per dose including already invulnerable HP with genuine power/psy loss.
entity=(stock/'Entity.cpp').read_text(encoding='utf-8-sig')
alive=(stock/'entity_alive.cpp').read_text(encoding='utf-8-sig')
assert 'float lost_health = CalcCondition(pHDS->damage());' in entity
assert 'conditions().ConditionHit(&HDS)' in alive and 'conditions().SetConditionDeltaTime(0)' in alive
assert 'float CEntityAlive::CalcCondition' in alive and 'conditions().UpdateCondition();' in alive
assert '#define MIN_HEALTH -0.01f' in stock_condition
ordered(stock_condition,'if (Device.fTimeGlobal > m_fInvulnerableTime)','curr_health > m_fKillHitTreshold && curr_health + m_fDeltaHealth < 0','SetHealth(m_fLastChanceHealth)','m_fInvulnerableTime = Device.fTimeGlobal + m_fInvulnerableTimeDelta')
assert 'BI_NONE == u16(element)' in (stock/'damage_manager.cpp').read_text()
assert 'hit_scale = 1.f * m_default_hit_factor' in (stock/'damage_manager.cpp').read_text()
extra_native=condition[condition.index('    if(field){',condition.index('bool CActorCondition::OXRMP_ApplyZoneDamage')):].split('    if(type==ALife::eHitTypeTelepatic){',1)[0]
ordered(extra_native,'type==ALife::eHitTypeTelepatic,thermal=type==ALife::eHitTypeLightBurn','OXRMP_CaptureMetabolism(owner,outfit)','OXRMP_CaptureWounds(owner,outfit)','OXRMP_CapturePsyHealth(owner,outfit)',
    'GetHitImmunity(thermal?ALife::eHitTypeBurn:type)','effective=(armor?armor->effective:power)*immunity','thermal?effective*m_fHealthHitPart*scale:effective*m_fHealthHitPart',
    'for(u8 i=0;i<count;++i){','hp_delta=CanBeHarmed()?-lost:0.f','Device.fTimeGlobal>m_fInvulnerableTime',
    'expected_hp>m_fKillHitTreshold&&raw<0.f','expected_hp=m_fLastChanceHealth','expected_invulnerability=Device.fTimeGlobal+m_fInvulnerableTimeDelta',
    'clamp(expected_hp,-.01f,GetMaxHealth())','mw::value(expected.power_bits)+power_delta','mw::value(*expected_psy)+psy_delta','if(worn_field)*attempted=true',
    'CEntityCondition::ConditionHit(&hit)==nullptr','m_fHealthLost!=lost','m_fDeltaRadiation!=0.f||m_fDeltaPsyHealth!=psy_delta',
    'OXRMP_CommitHealthPowerDeltas();','m_fPsyHealth+=m_fDeltaPsyHealth','GetHealth()!=expected_hp','m_fInvulnerableTime!=expected_invulnerability',
    'if(!owner->g_Alive())','OXRMP_CaptureWounds(owner,outfit)','OXRMP_CapturePsyHealth(owner,outfit)!=expected_psy')
assert "const bool worn_field=armor&&field&&kind&&oxrmp::managed_zone_damage::field_kind(*kind)&&!scripted_telepatic&&!first_wave" in condition
assert "if(worn_field&&(!armor||scripted_telepatic||!oxrmp::managed_zone_damage::stock_field_type(type)))return false" in condition
assert "armor->adds_wound!=(worn_surge||worn_field)" in condition
assert 'ChangeHealth(' not in extra_native and 'HitOutfitEffect(' not in extra_native # actual native condition receiver owns hit, no second application
print('PINNED_MANAGED_COP_PSYCHIC_ACID_THERMAL_FIELDS_OK exact original native field recipes, actual sequential condition doses with per-owner health/power/psy and last-chance readback')

# Optional original user-provided config oracle. Inspect in-place only,
# never extract or include any retail asset in the repository or package.
if len(sys.argv)>2:
    import hashlib,re,zipfile
    assert len(sys.argv)==4 and sys.argv[2]=='--configs'
    with zipfile.ZipFile(sys.argv[3]) as archive:
        raw=archive.read('configs/zones/zone_mine_gravitational.ltx')
        expected_fields={
            'radioactive':('16c5f8cb9dd6d731adfd251235d7bc1abcc2e5c5cc01022a6a8da2fce05df151','radiation'),
            'acidic':('1bb686c4328681ae528d8ed09c33cac167ef4618039d9afb198496418b3b4397','chemical_burn'),
            'psychic':('190c4098dde51903abfc0e8d500feb0fb34d6981e50d5587f383460a4b1e6de9','telepatic'),
            'thermal':('e88e06afbe84be7ab3601aa75de38b09a2bff369f4f57130712cf603348b39cf','light_burn')}
        for name,(digest,typ) in expected_fields.items():
            data=archive.read('configs/zones/zone_field_'+name+'.ltx')
            assert hashlib.sha256(data).hexdigest()==digest
            clean='\n'.join(line.split(';',1)[0].strip() for line in data.decode('cp1251').splitlines())
            assert re.search(r'^class\s*=\s*ZS_RADIO$',clean,re.M) and re.search(r'^hit_type\s*=\s*'+typ+r'$',clean,re.M)
            for level in ('weak','average','strong'):
                variant='[zone_field_'+name+'_'+level+']:zone_field_'+name
                assert variant in clean and re.search(r'^max_start_power\s*=\s*[0-9.]+$',clean.split(variant,1)[1].split('[',1)[0],re.M)
            if name=='radioactive':
                declaration='[zone_radioactive]:zone_field_radioactive'
                alias=clean.split(declaration,1)[1].split('[',1)[0]
                assert re.search(r'^class\s*=\s*Z_RADIO$',alias,re.M)
                for level in ('weak','average','strong'):
                    variant='[zone_radioactive_'+level+']:zone_radioactive'
                    assert variant in clean and re.search(r'^max_start_power\s*=\s*[0-9.]+$',clean.split(variant,1)[1].split('[',1)[0],re.M)
        print('PRIVATE_COP_FIELD_ORACLE_OK exact original psychic/acidic/thermal plus both radiation class families and inherited recipes')
    assert hashlib.sha256(raw).hexdigest()=='5610d8156d2fd765b99e774e47f1ed0021059ebbff82f8573bb10c7b6025bc85'
    rows=raw.decode('cp1251').splitlines()
    parsed={};section=None
    for row in rows:
        row=row.split(';',1)[0].strip()
        if row.startswith('['):
            section=row.split(']',1)[0][1:];parsed[section]={}
        elif section and '=' in row:
            name,value=row.split('=',1);parsed[section][name.strip()]=value.strip()
    weak=parsed['zone_mine_gravitational_weak']
    assert weak['class']=='ZS_MBALD' and weak['hit_type']=='strike' and float(weak['hit_impulse_scale'])>0
    assert parsed['zone_mine_gravitational_strong']['class']=='ZS_MINCE' and parsed['zone_mine_gravitational_average']['class']=='ZS_GALAN'
    for name in ('zone_mine_gravitational_strong','zone_mine_gravitational_average'):
        row=parsed[name]
        assert row['hit_type']=='strike' and 0<float(row['throw_in_impulse_alive'])<=1000
        assert 0<float(row['actor_blowout_radius_percent'])<=1 and int(row['blowout_explosion_time'])<int(row['blowout_time'])
    assert 'zone_mine_gravitational_big]:zone_mine_gravitational_strong' in raw.decode('cp1251')
    assert 'zone_gravi_zone]:zone_mine_gravitational_average' in raw.decode('cp1251')
    print('PRIVATE_COP_GRAVITY_ORACLE_OK exact original strong/average/weak class recipes and inheritance, no raw game data distributed')
    print('PRIVATE_COP_WEAK_GRAVITY_ORACLE_OK exact original config identity, common native strike rather than Mincer, nonzero nominal stock impulse')

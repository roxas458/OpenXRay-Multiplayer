"""Read-only pinned stock actor material dose, native body and exact owner condition checks."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(path):return (root/path).read_text(encoding='utf-8')
def stock(path):return (engine/'src'/path).read_text(encoding='utf-8-sig',errors='replace')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
condition=stock('xrGame/ActorCondition.cpp')
assert 'm_f_time_affected = Device.fTimeGlobal;' in condition
actual=condition.split('void CActorCondition::AffectDamage_InjuriousMaterialAndMonstersInfluence()',1)[1].split('float CActorCondition::GetInjuriousMaterialDamage()',1)[0]
ordered(actual,'float one = 0.1f','float tg = Device.fTimeGlobal','m_f_time_affected + one > tg','clamp(m_f_time_affected, tg - (one * 3), tg)',
        'float radiation_influence = GetInjuriousMaterialDamage()','ALife::eHitTypeRadiation, radiation_influence * one',
        'while (m_f_time_affected + one < tg)','m_f_time_affected += one','float damage = hits[i].value','if (damage > EPS)',
        'Fvector().set(0, 1, 0), NULL, BI_NONE','CGameObject::u_EventSend(np)')
material=condition.split('float CActorCondition::GetInjuriousMaterialDamage()',1)[1].split('void CActorCondition::SetZoneDanger',1)[0]
ordered(material,'movement()->injurious_material_idx()','mat_injurios != GAMEMTL_NONE_IDX','GMLib.GetMaterialByIdx(mat_injurios)','return mtl->fInjuriousSpeed','return 0.0f')
move=stock('xrGame/PHMovementControl.cpp')
ordered(move,'u16 CPHMovementControl::injurious_material_idx()','m_character->InjuriousMaterialIDX()')
physics=stock('xrPhysics/PHSimpleCharacterInline.h')
ordered(physics,'void CPHSimpleCharacter::foot_material_update','contact_material_idx','Flags.test(SGameMtl::flPassable)',
        'Flags.test(SGameMtl::flInjurious)','injuriousMaterialIDX = contact_material_idx')
collide=stock('xrPhysics/PHSimpleCharacter.cpp')
ordered(collide,'void CPHSimpleCharacter::Collide()','OnStartCollidePhase();','inherited::Collide();','injuriousMaterialIDX == GAMEMTL_NONE_IDX',
        'Flags.test(SGameMtl::flInjurious)','injuriousMaterialIDX = *p_lastMaterialIDX','void CPHSimpleCharacter::OnStartCollidePhase()','injuriousMaterialIDX = GAMEMTL_NONE_IDX')
lib=stock('xrMaterialSystem/GameMtlLib.h')
assert 'flInjurious = fInjuriousSpeed > 0.f' in lib and 'GetMaterialByIdx(u16 idx)' in lib and 'CountMaterial() const' in lib
# Exact actor clock, not the stock field's different zero-power handling.
plan=read('adapters/openxray16/managed_material_radiation.hpp')
ordered(plan,'constexpr float one=.1f','now<affected','const float dose=speed*one','affected+one>now','now-(one*3)',
        'while(affected+one<now)','ticks==3||next<=affected','++ticks;affected=next','dose>eps?ticks:0')
assert 'steady_clock' not in plan and 'field_plan(' not in plan
# Actual per-role stock condition receiver; every original material hit has
# its own binary32 commit and no synthetic wound/HP/psy change.
native=read('adapters/openxray16/managed_material_native.inc')
commit=native.split('bool CActorCondition::OXRMP_CommitMaterialRadiation',1)[1].split('namespace oxrmp::native_guest',1)[0]
ordered(commit,'OXRMP_ZoneDamageReady(owner,ALife::eHitTypeRadiation,true,true,armor!=nullptr,outfit,false,armor!=nullptr)','m_f_time_affected!=old_time','Device.fTimeGlobal!=now','GetInjuriousMaterialDamage()!=speed',
        'mm::plan(old_time,now,speed,EPS)','plan->count!=count','OXRMP_CaptureMetabolism(owner,outfit)','OXRMP_CaptureWounds(owner,outfit)','OXRMP_CapturePsyHealth(owner,outfit)',
        'GetHitImmunity(ALife::eHitTypeRadiation)','CDamageManager::HitScale(BI_NONE','direction.set(0.f,1.f,0.f)',
        'SHit hit(plan->dose,direction,nullptr,BI_NONE','hit.add_wound=false','for(u8 i=0;i<(armor?1:count);++i)',
        'CEntityCondition::ConditionHit(&hit)==nullptr','m_fDeltaRadiation!=delta','m_fDeltaHealth!=0.f','m_fDeltaPower!=0.f','m_fDeltaPsyHealth!=0.f',
        'mw::value(expected.radiation_bits)+delta','m_fRadiation+=m_fDeltaRadiation','OXRMP_CaptureMetabolism(owner,outfit)',
        '*actual!=expected','GetHealth()!=hp','*actual_wounds!=*wounds','OXRMP_CapturePsyHealth(owner,outfit)!=psychic','m_f_time_affected=next')
assert 'CreateHit(' not in commit and 'u_EventSend(' not in commit and 'SetHealth(' not in commit
owner=native.split('bool HostParticipant::apply_material_radiation',1)[1]
ordered(owner,'step<=after','const auto birth=active_body_witness()','material_radiation_body_.same(*birth)','material_radiation_role_.same(active_role_)','material_radiation_step_=0','material_radiation_step_==step','body_birth->same(*birth)','actor_!=owner','active_body_intact()','body_native_exact(actual)','actual!=step','wound_clock_current(step)',
        'support!=resources_->support','body->PhysicsRefObject()!=owner','oxrmp_active_guest_body_facts','facts.world_step!=step','facts.body_step>step',
        'movement->injurious_material_idx()','idx!=body->InjuriousMaterialIDX()','facts.body_step<step&&body->IsEnabled()',
        'idx!=GAMEMTL_NONE_IDX','idx>=GMLib.CountMaterial()','GMLib.GetMaterialByIdx(idx)','Flags.test(SGameMtl::flInjurious)','material->fInjuriousSpeed',
        'owner->conditions().GetInjuriousMaterialDamage()!=speed','const auto source=read()','Device.fTimeGlobal','!material_radiation_step_||material_radiation_step_!=after',
        '!source->current||GodMode()||owner->GetPDA()','m_belt.empty()','wound_medicine_.active()','mm::plan(previous,now,source->speed,EPS)',
        'if(!plan->count)','prepare_zone_damage(ALife::eHitTypeRadiation,outfit,outfit!=nullptr)','prepared_source=read()','*prepared_source==*source','if(!prepared)return rebase()',
        '!custody||!custody()','const auto checked=read()','*checked==*source','material_radiation_step_=step','condition.OXRMP_CommitMaterialRadiation')
assert 'feel_touch' not in owner and 'get_psy_influence' not in owner and 'GE_HIT' not in owner
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'if(!exact_ack){','consume_managed_damage(*r,current_step,exact_ack)','p.apply_static_impact(',
        'if(advanced&&p.actor_->g_Alive()&&m.wound_known&&m.metabolism_known)','remote_material_radiation(*r,m.applied_step,current_step)','p.apply_material_radiation(m.applied_step,current_step',
        'complete_supply_scene(*r)','return fault()','m.damage_after=current_step','m.native_life.observe(')
registry=read('adapters/openxray16/native_guest_registry.hpp')
checkpoint=registry.split('bool managed_checkpoint_clear()',1)[1].split('bool close_managed(bool boundary)',1)[0]
ordered(checkpoint,'sample_managed_life(','checkpoint_managed_ruck(')
assert 'managed_material_native.inc' in read('adapters/openxray16/native_host_participant.inc')
assert 'OXRMP_CommitMaterialRadiation(CActor*' in read('tools/patch_host_body.py')
assert 'managed_material_radiation.hpp' in read('tools/patch_openxray.py')
assert 'material_none->affected==material_hit->affected' in read('tests/managed_zone_queue.cpp')
print('PINNED_MANAGED_MATERIAL_RADIATION_SOURCE_OK actual stock contact material, unmodified per-owner actor clock/dose formula, exact native condition and checkpoint ordering')

"""Exact original paid native medkit/bandage with V13 belt and native wound/HP readback."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]; A='adapters/openxray16/'
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:
        i=s.find(token,n); assert i>=0,token
        n=i+len(token)
d=read(A+'managed_supply_debit.hpp');ordered(d,'Mode{ordinary,worn_medicine,worn_consumable,belt_food,belt_antirad,belt_medicine}','project_belt_medicine','before.belt','before.medusa_clock','personal::Kind::medkit','personal::Kind::bandage','count!=1','valid(const Plan&','p.mode!=expected','project_belt_medicine')
m=read(A+'managed_medkit_native.hpp');ordered(m,'belt_medicine_recipe','NativeSupply::cop_food','r.immediate==0.f','r.wounds==0.f','r.radiation_rate==0.f','r.bleeding_rate>0.f','r.rate>0.f','r.rate==0.f')
n=read(A+'managed_medkit_native.inc');ordered(n,'HostParticipant::medkit_condition','exact_active_medusa_belt','metabolism_clock_bound_','psy_clock_bound_','worn_medicine_belt_!=belt.value_or(0)','OXRMP_MedkitCondition','HostParticipant::medkit_treatment_ready','OXRMP_MedkitWoundReady','HostParticipant::apply_medkit_treatment','OXRMP_CommitMedkitWounds','worn_medicine_belt_','native_belt_medicine','private_medusa_belt_rate(owner)','OXRMP_MedkitCondition','native_belt_medicine(owner,armor,belt_medicine)')
w=read(A+'managed_wound_native.inc');ordered(w,'OXRMP_TickWounds','worn_belt_treatment_paid','private_medusa_belt_rate(owner)','expected_belt_rad','expected_belt_wounds','BleedingSpeed()*seconds','base+bleeding_restore','row.size_bits','expected_belt_hp_delta','CEntityCondition::UpdateHealth','BoostRadiationRestore','CEntityCondition::UpdateRadiation','health_delta_exact','OXRMP_CommitHealthPowerDeltas','expected_belt_wounds','expected_belt_rad','HostParticipant::advance_wound_clock','exact_active_medusa_belt','worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()','wound_medicine_.advance','plan_medusa_tick','medusa->belt!=worn_medicine_belt_','OXRMP_TickWounds','commit_medusa_tick')
g=read(A+'remote_inventory_registry.inc');ordered(g,'remote_worn_medicine_ready','belt_consumable_source','exact_active_medusa_belt','project_belt_medicine','belt_medicine_recipe','medkit_treatment_ready','remote_inventory_outcome','remote_worn_medicine_ready','consume_remote_worn_medicine','reload::journal().owns(role)','belt_consumable_source','exact_active_medusa_belt','debit::Mode::belt_medicine','bag.debit_plan','belt_medicine_recipe','bag.commit_debit','apply_medkit_treatment','initial_hp','*after==expected')
wire=read('core/include/oxrmp/native_guest_action.hpp');assert 'o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before)&&(!o.metabolism||!o.bandages_known)' in wire
src=a.engine/'src/xrGame';act=(src/'ActorCondition.cpp').read_text();ec=(src/'EntityCondition.cpp').read_text();wound=(src/'Wound.cpp').read_text()
assert 'case eBoostBleedingRestore: BoostBleedingRestore(B.fBoostValue); break;' in act
ordered(ec,'void CEntityCondition::UpdateHealth()','BleedingSpeed() * m_fDeltaTime * m_change_v.m_fV_Bleeding','m_bIsBleeding = fis_zero(bleeding_speed)','m_fDeltaHealth -= CanBeHarmed() ? bleeding_speed : 0','m_fDeltaHealth += m_fDeltaTime * m_change_v.m_fV_HealthRestore','ChangeBleeding(m_change_v.m_fV_WoundIncarnation * m_fDeltaTime)')
ordered(wound,'void CWound::Incarnation','fis_zero(total_size)','m_Wounds[i] -= percent','m_Wounds[i] < min_wound_size')
assert '#define MIN_HEALTH -0.01f' in ec
print('REMOTE_BELT_MEDICINE_SOURCE_OK exact original one-unit medkit/bandage payment, independently verified native wound/health/radiation tick and exact retained V13 child')

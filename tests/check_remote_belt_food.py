"""Closed coexistence of paid stock HP-only food and exact V13 Medusa clock."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
A='adapters/openxray16/'
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
d=read(A+'managed_supply_debit.hpp');ordered(d,'Mode{ordinary,worn_medicine,worn_consumable,belt_food,belt_antirad,belt_medicine}','project_belt_food','before.belt','before.medusa_clock','food_kind','count!=1','valid(const Plan&','p.mode!=expected','project_belt_food')
c=read(A+'managed_consumable_native.hpp');ordered(c,'belt_food_values','v.fHealth==0.f','v.fRadiation==0.f','v.fSatiety>0.f','belt_food_recipe','r.timed','r.timed->rate>0.f','r.timed->radiation_rate==0.f','r.timed->bleeding_rate==0.f')
h=read(A+'managed_supply_checkpoint.hpp');ordered(h,'belt_consumable_source','medusa_belt_source(owner,before,false)','snapshot_live(*base_,owner,before)')
w=read(A+'managed_wound_native.inc');ordered(w,'worn_belt_treatment_paid','private_medusa_belt_rate(owner)','fis_zero(m_fMinWoundSize)','radiation_restore!=0.f','expected_belt_rad','ChangeRadiation(medusa_due)','CEntityCondition::UpdateRadiation','m_fRadiation+=m_fDeltaRadiation','expected_belt_rad','HostParticipant::advance_wound_clock','worn_medicine_belt_','exact_active_medusa_belt','wound_medicine_.advance','plan_medusa_tick','medusa->belt!=worn_medicine_belt_','OXRMP_TickWounds','worn_rad_paid,worn_belt_treatment_paid','commit_medusa_tick')
g=read(A+'remote_inventory_registry.inc');ordered(g,'remote_consumption_ready','belt_consumable_source','exact_active_medusa_belt','project_belt_food','preview_metabolism_supply','consume_remote_metabolism_supply','belt_consumable_source','exact_active_medusa_belt','debit::Mode::belt_food','bag.debit_plan','bag.commit_debit','apply_metabolism_supply','*after==expected')
wire=read('core/include/oxrmp/native_guest_action.hpp');assert 'o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before)&&(!o.metabolism||!o.bandages_known)' in wire
src=a.engine/'src/xrGame';actor=(src/'Actor.cpp').read_text();ec=(src/'EntityCondition.cpp').read_text()
ordered(actor,'UpdateArtefactsOnBeltAndOutfit()','void CActor::UpdateArtefactsOnBeltAndOutfit()','artefact->m_fRadiationRestoreSpeed * art_cond > 0.0f','else','conditions().ChangeRadiation((artefact->m_fRadiationRestoreSpeed * art_cond) * f_update_time)')
ordered(ec,'void CEntityCondition::ChangeRadiation(const float value) { m_fDeltaRadiation += value; }','void CEntityCondition::UpdateRadiation()','if (m_fRadiation > 0)','m_fDeltaRadiation -= m_change_v.m_fV_Radiation * m_fDeltaTime')
test=read('tests/native_guest_action.cpp')
ordered(test,'auto belt_food_before=worn_food_before,belt_food_after=worn_food_after','belt_food_before.medusa_carried=belt_food_before.medusa_belt_active=true',
    'belt_food_after.medusa_carried=belt_food_after.medusa_belt_active=true','ri::available(consume_request.verb,belt_food_before)',
    'belt_food_wire[3]==23','belt_food_read->value.medusa_belt_active&&ri::follows',
    'unsafe_belt_food.consume_mask=0','!ri::available(consume_request.verb,unsafe_belt_food)&&!ri::follows',
    'unsafe_belt_food.medusa_carried=false','!na::valid(unsafe_belt_food)','forged_belt_food.value.medusa_belt_active=false',
    'na::valid(forged_belt_food)&&!ri::follows','forged_belt_food.value.medusa_carried=false','na::valid(forged_belt_food)&&!ri::follows')
print('REMOTE_BELT_FOOD_SOURCE_OK exact paid HP-only native food, retained belt owner/custody and independent radiation delta readback; exact treatment peers retained')

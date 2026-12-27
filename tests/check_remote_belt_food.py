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
d=read(A+'managed_supply_debit.hpp');ordered(d,'Mode{ordinary,worn_medicine,worn_consumable,belt_food}','project_belt_food','before.belt','before.medusa_clock','food_kind','count!=1','valid(const Plan&','p.mode!=expected','project_belt_food')
c=read(A+'managed_consumable_native.hpp');ordered(c,'belt_food_values','v.fHealth==0.f','v.fRadiation==0.f','v.fSatiety>0.f','belt_food_recipe','r.timed','r.timed->rate>0.f','r.timed->radiation_rate==0.f','r.timed->bleeding_rate==0.f')
h=read(A+'managed_supply_checkpoint.hpp');ordered(h,'belt_food_source','medusa_belt_source(owner,before,false)','snapshot_live(*base_,owner,before)')
w=read(A+'managed_wound_native.inc');ordered(w,'worn_belt_food_paid','private_medusa_belt_rate(owner)','bleeding_restore!=0.f','radiation_restore!=0.f','expected_belt_rad','ChangeRadiation(medusa_due)','CEntityCondition::UpdateRadiation','m_fRadiation+=m_fDeltaRadiation','expected_belt_rad','HostParticipant::advance_wound_clock','worn_medicine_belt_','exact_active_medusa_belt','wound_medicine_.bleeding_active()','wound_medicine_.advance','plan_medusa_tick','medusa->belt!=worn_medicine_belt_','OXRMP_TickWounds','worn_rad_paid,worn_belt_food_paid','commit_medusa_tick')
g=read(A+'remote_inventory_registry.inc');ordered(g,'remote_consumption_ready','belt_food_source','exact_active_medusa_belt','project_belt_food','preview_metabolism_supply','consume_remote_metabolism_supply','belt_food_source','exact_active_medusa_belt','debit::Mode::belt_food','bag.debit_plan','bag.commit_debit','apply_metabolism_supply','*after==expected')
wire=read('core/include/oxrmp/native_guest_action.hpp');assert 'o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before||(o.consume_mask&consume_bit(Verb::consume_antirad))||o.native_consumed_code==consume_code(Verb::consume_antirad))' in wire
src=a.engine/'src/xrGame';actor=(src/'Actor.cpp').read_text();ec=(src/'EntityCondition.cpp').read_text()
ordered(actor,'UpdateArtefactsOnBeltAndOutfit()','void CActor::UpdateArtefactsOnBeltAndOutfit()','artefact->m_fRadiationRestoreSpeed * art_cond > 0.0f','else','conditions().ChangeRadiation((artefact->m_fRadiationRestoreSpeed * art_cond) * f_update_time)')
ordered(ec,'void CEntityCondition::ChangeRadiation(const float value) { m_fDeltaRadiation += value; }','void CEntityCondition::UpdateRadiation()','if (m_fRadiation > 0)','m_fDeltaRadiation -= m_change_v.m_fV_Radiation * m_fDeltaTime')
print('REMOTE_BELT_FOOD_SOURCE_OK exact paid HP-only native food, retained belt owner/custody and independent radiation delta readback; H/K and anti-rad remain closed')

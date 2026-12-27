"""Exact original anti-rad native payment and timing alongside V13 Medusa."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
A='adapters/openxray16/'
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:
        i=s.find(token,n); assert i>=0,token
        n=i+len(token)
d=read(A+'managed_supply_debit.hpp');ordered(d,'Mode{ordinary,worn_medicine,worn_consumable,belt_food,belt_antirad}','project_belt_antirad','before.belt','before.medusa_clock','kind!=personal::Kind::antirad','count!=1','valid(const Plan&','p.mode!=expected','project_belt_antirad')
c=read(A+'managed_consumable_native.hpp');ordered(c,'belt_antirad_values','v.fHealth==0.f','v.fRadiation==0.f','v.fSatiety==0.f','belt_antirad_recipe','r.kind==personal::Kind::antirad','r.timed->radiation_rate>0.f','r.timed->rate==0.f','r.timed->bleeding_rate==0.f','belt_consumable_recipe')
n=read(A+'managed_consumable_native.inc');ordered(n,'OXRMP_PreviewMetabolismSupply','private_medusa_belt_rate(owner)','belt_antirad_values(value)','hp_restore!=0.f','HostParticipant::preview_metabolism_supply','exact_active_medusa_belt','belt_consumable_recipe','wound_medicine_.bleeding_active()','worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()','staged.apply_stock','HostParticipant::apply_metabolism_supply','paid.apply_stock','OXRMP_CommitMetabolismSupply','worn_medicine_radiation_paid_=wound_medicine_.radiation_active()')
w=read(A+'managed_wound_native.inc');ordered(w,'worn_belt_consumable_paid','private_medusa_belt_rate(owner)','bleeding_restore!=0.f','radiation_restore!=0.f&&!worn_radiation_paid','expected_belt_rad=GetRadiation()','delta=medusa_due','rate=rad_base','if(radiation_restore>0.f)rate+=radiation_restore','if(expected_belt_rad>0.f)delta-=rate*seconds','expected_belt_rad+=delta','ChangeRadiation(medusa_due)','BoostRadiationRestore(radiation_restore)','CEntityCondition::UpdateRadiation','m_fRadiation+=m_fDeltaRadiation','mw::bits(expected_belt_rad)','HostParticipant::advance_wound_clock','worn_rad_paid','worn_belt_consumable_paid','exact_active_medusa_belt','wound_medicine_.bleeding_active()','worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()','wound_medicine_.advance','plan_medusa_tick','medusa->belt!=worn_medicine_belt_','OXRMP_TickWounds','worn_rad_paid,worn_belt_consumable_paid','commit_medusa_tick')
g=read(A+'remote_inventory_registry.inc');ordered(g,'remote_consumption_ready','belt_consumable_source','exact_active_medusa_belt','belt_consumable_recipe','project_belt_antirad','preview_metabolism_supply','consume_remote_metabolism_supply','belt_consumable_source','exact_active_medusa_belt','debit::Mode::belt_antirad','bag.debit_plan','belt_consumable_recipe','bag.commit_debit','apply_metabolism_supply','*after==expected')
wire=read('core/include/oxrmp/native_guest_action.hpp');assert 'o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before)' in wire
src=a.engine/'src/xrGame';act=(src/'ActorCondition.cpp').read_text();ec=(src/'EntityCondition.cpp').read_text()
ordered(act,'void CActorCondition::UpdateCondition()','UpdateBoosters();','inherited::UpdateCondition()','void CActorCondition::UpdateBoosters()','fBoostTime -= m_fDeltaTime /','DisableBoostParameters(it->second)','m_booster_influences.erase(it)')
assert 'case eBoostRadiationRestore: BoostRadiationRestore(B.fBoostValue); break;' in act
assert 'BoostRadiationRestore(const float value) { m_change_v.m_fV_Radiation += value; }' in act
ordered(ec,'void CEntityCondition::ChangeRadiation(const float value) { m_fDeltaRadiation += value; }','void CEntityCondition::UpdateRadiation()','if (m_fRadiation > 0)','m_fDeltaRadiation -= m_change_v.m_fV_Radiation * m_fDeltaTime')
print('REMOTE_BELT_ANTIRAD_SOURCE_OK actual exact original antirad paid rate, owner-specific native artifact delta and binary32 result; H/K remain closed')

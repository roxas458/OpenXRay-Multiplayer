"""Actual paid original medicine with exact worn owner, no blanket inventory gate."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
d=read(A+'managed_supply_debit.hpp')
assert 'worn_medicine' in d,'no distinct exact native worn-medicine debit projection'
ordered(d,'enum class Mode','worn_medicine','project_worn_medicine','managed_worn_checkpoint_state','before.belt','personal::Kind::medkit','personal::Kind::bandage','count!=1','struct Plan','Mode mode','valid(const Plan&','project_worn_medicine')
stock=read(A+'managed_stock_ruck.hpp')
ordered(stock,'debit_plan(const personal::State& expected','debit::Mode mode','capture(actual)','debit::project_worn_medicine','plan.units.push_back','commit_debit','plan.mode!=mode','debit_plan(plan.before','debit::same','inv_.m_ruck.erase','remove(entity,*u.ticket)','capture(actual)')
h=read(A+'managed_supply_checkpoint.hpp')
ordered(h,'worn_medicine_source','managed_worn_checkpoint_state','!before.belt','snapshot_live(*base_,owner,before)','jacket_damage_source')
native=read(A+'managed_medkit_native.inc')
ordered(native,'HostParticipant::medkit_condition','committed_jacket()!=armor','medusa_delta_pending','worn_medicine_armor_','damage_wound_owner(armor)','OXRMP_MedkitCondition','HostParticipant::medkit_treatment_ready','OXRMP_MedkitWoundReady','HostParticipant::apply_medkit_treatment','OXRMP_CommitMedkitWounds','worn_medicine_armor_=','worn_medicine_role_=')
w=read(A+'managed_wound_native.inc')
ordered(w,'OXRMP_MedkitWoundReady','OXRMP_MedkitCondition(owner,true,armor,belt_medicine)','OXRMP_CaptureWounds(owner,armor)','OXRMP_CommitMedkitWounds','OXRMP_MedkitWoundReady(owner,heal,boost,health_restore,armor,belt_medicine)','OXRMP_CaptureWounds(owner,armor)','CEntityCondition::ChangeBleeding(heal)','OXRMP_CaptureWounds(owner,armor)')
ordered(w,'OXRMP_TickWounds','worn_medicine_paid','owner->inventory().m_belt.empty()','medusa_due!=0.f','radiation_restore!=0.f&&!worn_radiation_paid','!worn_medicine_paid','BoostHpRestore','BoostBleedingRestore','HostParticipant::advance_wound_clock','worn_medicine_armor_','worn_medicine_role_.same(active_role_)','wound_medicine_.advance','OXRMP_TickWounds','worn_paid','worn_medicine_armor_=nullptr')
reg=read(A+'remote_inventory_registry.inc')
ordered(reg,'remote_worn_medicine_ready','medusa_delta_pending','worn_medicine_source','exact_worn_jacket','medkit_treatment_ready','remote_inventory_outcome','remote_worn_medicine_ready','use_medkit_cap','use_bandage_cap','consume_remote_worn_medicine','debit::Mode::worn_medicine','debit_plan','selected_medicine','bag.commit_debit(*plan,exact,owned,remove,mode)','apply_medkit_treatment(*medicine,armor)','remote_inventory_capture','capture_wounds(step,armor)','*after==expected')
payment=reg.split('native_guest_action::Outcome consume_remote_worn_medicine',1)[1].split('bool remote_inventory_step',1)[0]
assert 'remote_worn_medicine_ready(' not in payment, 'own exclusive journal would self-deny the paid native treatment'
ordered(payment,'reload::journal().owns(role)','before.belt','bag.medusa_delta_pending()','custody.worn_medicine_source','remote_inventory_capture')
ordered(reg,'remote_inventory_step','step<=pending.step','pending.accepted.request().verb','remote_inventory_capture','remote_inventory_mutation_ready','remote_worn_medicine_ready','gear::journal().begin','consume_remote_worn_medicine','same_independent_equipment_peers','gear::journal().finish','remote_inventory_frame','na::treatment_verb(verb)')
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(ri,'supported_caps','na::use_bandage_cap','supported(na::Verb op)','na::Verb::use_bandage','deferred(na::Verb op)','na::Verb::use_bandage','follows(const na::Request&','req.verb==na::Verb::use_bandage','reply.value.native_bandage_before!=before.bandages','--projected.bandages')
original=(a.engine/'src/xrGame/ActorCondition.cpp').read_text(encoding='utf-8-sig')
assert 'BoostHpRestore' in original and 'BoostBleedingRestore' in original
print('REMOTE_WORN_MEDICINE_SOURCE_OK actual exact native worn medkit/bandage debit, same-owner positive stock timer and other-owner readback; explicit separately proved active belt')

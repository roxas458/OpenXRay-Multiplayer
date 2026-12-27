"""Source-only check for the stock finite independent consumable type replacement."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
a=p.parse_args()
q=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def read(n):return (q/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
stock=(a.engine/'src/xrGame/ActorCondition.cpp').read_text(encoding='utf-8-sig')
booster=stock.split('bool CActorCondition::ApplyBooster(const SBooster& B,',1)[1].split('void disable_input()',1)[0]
ordered(booster,'B.fBoostValue > 0.0f','m_booster_influences.find(B.m_type)','DisableBoostParameters((*it).second)','m_booster_influences[B.m_type] = B','BoostParameters(B)')
ordered(stock,'void CActorCondition::UpdateBoosters()','m_booster_influences.find((EBoostParams)i)','fBoostTime -= m_fDeltaTime /','fBoostTime <= 0.0f','DisableBoostParameters(it->second)','m_booster_influences.erase(it)')
w=read('managed_medkit.hpp')
assert 'bool apply_stock(const Recipe& r)noexcept' in w,'missing per-type stock replacement'
replace=w.split('bool apply_stock(const Recipe& r)noexcept',1)[1].split('bool begin(',1)[0]
ordered(replace,'if(!valid(r))return false','if(r.rate>0.f)','hp_left_=r.seconds','rates_.hp=r.rate','if(r.bleeding_rate>0.f)','bleeding_left_=r.bleeding_seconds','rates_.bleeding=r.bleeding_rate','if(r.radiation_rate>0.f)','radiation_left_=r.radiation_seconds','rates_.radiation=r.radiation_rate','return true')
assert 'cancel()' not in replace and 'active()' not in replace
med=read('managed_medkit_native.inc')
ordered(med,'HostParticipant::medkit_treatment_ready','auto staged=wound_medicine_','staged.apply_stock(r)','OXRMP_MedkitWoundReady','HostParticipant::apply_medkit_treatment','auto next=wound_medicine_','next.apply_stock(r)','OXRMP_CommitMedkitWounds','wound_medicine_=next')
preview=read('managed_consumable_native.inc').split('HostParticipant::preview_metabolism_supply',1)[1]
ordered(preview,'wound_clock_current(step)','auto staged=wound_medicine_','staged.apply_stock(*r.timed)','OXRMP_PreviewMetabolismSupply','HostParticipant::apply_metabolism_supply','auto paid=wound_medicine_','paid.apply_stock(*r.timed)','OXRMP_CommitMetabolismSupply','if(r.timed)wound_medicine_=paid')
assert 'if(wound_medicine_.active()&&(worn_medicine_armor_!=armor||' in preview
assert 'worn_medicine_role_.same(active_role_)' in preview and 'worn_medicine_radiation_paid_!=wound_medicine_.radiation_active()' in preview
assert 'if(wound_medicine_.active())return' not in preview
reg=read('managed_medkit_registry.inc')
mask=reg.split('std::uint8_t managed_consumption_mask',1)[1].split('bool managed_jacket_ready',1)[0]
assert 'wound_medicine_.active()' not in mask and 'medkit.active()' in mask
ordered(mask,'wound_clock_current(step)','installed_recipe(na::extended_kinds[n])','preview_metabolism_supply')
consume=reg.split('MetabolismSupplyResult consume_managed_metabolism_supply',1)[1].split('bool managed_medkit_step',1)[0]
assert 'wound_medicine_.active()' not in consume and 'medkit.active()' in consume
ordered(consume,'preview_metabolism_supply','bag.commit_debit','apply_metabolism_supply','*actual==expected')
med_lane=reg.split('native_guest_action::Outcome consume_managed_medkit',1)[1].split('struct MetabolismSupplyResult',1)[0]
assert '(!known&&r.participant->wound_medicine_.active())' in med_lane
ordered(med_lane,'medkit_treatment_ready','bag.commit_debit','apply_medkit_treatment','*after==expected')
# Active timers are not durable and cannot cross a save/retirement barrier.
assert 'wound_medicine_.active()||r->managed->medkit_fault' in read('native_guest_registry.hpp')
assert 'm.medkit.active()||r.participant->wound_medicine_.active()||m.medkit_fault' in read('native_guest_managed_frame.inc')
print('NATIVE_CONSUMABLE_OVERLAP_SOURCE_OK pinned same-type replacement, independent positive timers, exact paid native owner and durable fences')

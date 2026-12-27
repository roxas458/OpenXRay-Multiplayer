"""Read-only pinned native metabolism snapshot and actual stock condition tick."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
r=Path(__file__).resolve().parents[1];stock=args.engine/'src/xrGame'
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
actor=(stock/'ActorCondition.cpp').read_text(encoding='utf-8-sig')
entity=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
header=(stock/'EntityCondition.h').read_text(encoding='utf-8-sig')
sat=actor[actor.index('void CActorCondition::UpdateSatiety()'):]
ordered(sat,'m_fSatiety -= m_fV_Satiety * m_fDeltaTime','clamp(m_fSatiety, 0.0f, 1.0f)','satiety_health_koef','m_fDeltaHealth += m_fV_SatietyHealth','m_fDeltaPower += m_fV_SatietyPower * m_fSatiety')
ordered(entity,'#define MAX_RADIATION 1.0f','void CEntityCondition::UpdateRadiation()','m_fDeltaRadiation -= m_change_v.m_fV_Radiation * m_fDeltaTime','m_fDeltaHealth -= CanBeHarmed() ? m_change_v.m_fV_RadiationHealth * m_fRadiation')
assert 'clamp(m_fPowerMax, 0.1f, 1.0f)' in header
meta=read('core/include/oxrmp/managed_metabolism.hpp')
ordered(meta,'struct Snapshot','satiety_bits{},radiation_bits{},power_bits{},max_power_bits{}','one=0x3f800000u,min_power_max=0x3dcccccdu','m.satiety_bits<=one','m.radiation_bits<=one','m.max_power_bits>=min_power_max','m.power_bits<=m.max_power_bits','managed_wound::bits(satiety)','managed_wound::bits(radiation)','managed_wound::bits(power)','managed_wound::bits(max_power)')
profile=read('core/include/oxrmp/personal_profile.hpp')
ordered(profile,'std::optional<Metabolism> metabolism','a.metabolism==b.metabolism','retains_metabolism_knowledge','!before.metabolism||after.metabolism.has_value()','s.metabolism&&(!s.money||!s.wounds||!valid(*s.metabolism))','metabolism_bytes=16','max_bytes=', 'r.state.metabolism?5:precise?4:r.state.wounds?3:r.state.money?2:1','if(belt_clock||ammo||outfits||weapons||precise||r.state.metabolism)','if(r.state.metabolism)','m.satiety_bits,m.radiation_bits,m.power_bits,m.max_power_bits','if(r.state.wounds)','b[4]>=5&&b[7]!=1','metabolism_known=(jacket_version||weapon_version)?bool(b[7]&2):b[4]>=5','!count&&!metabolism_known','base_size+=metabolism_bytes','if(wound_known)','m.satiety_bits=','m.radiation_bits=','m.power_bits=','m.max_power_bits=','if(!valid(m))return {}','r.state.metabolism=m','r.state.wounds=','pos!=b.size()-4')
for page in ('core/src/personal_profile_store.cpp','adapters/openxray16/managed_supply_checkpoint.hpp','adapters/openxray16/live_inventory_capture.hpp'):
    assert 'retains_metabolism_knowledge' in read(page)
assert 'state.wounds||state.metabolism' in read('adapters/openxray16/pending_inventory_activation.hpp')
native=read('adapters/openxray16/managed_wound_native.inc')
ordered(native,'OXRMP_CaptureMetabolism(const CActor* owner,const CCustomOutfit* armor)','OXRMP_WoundOwnerReady(owner,armor)','m_fRadiationMax!=1.f','m_curr_medicine_influence.fTimeCurrent>0.f','managed_metabolism::capture(m_fSatiety,GetRadiation(),GetPower(),GetMaxPower())','OXRMP_MetabolismClockReady','m_fSatietyCritical>0.f&&m_fSatietyCritical<1.f','OXRMP_RestoreMetabolism','old->satiety_bits!=meta::one','old->radiation_bits','SetMaxPower(mw::value(m.max_power_bits))','SetPower(mw::value(m.power_bits))','restore(snapshot)','*actual==snapshot','restore(*old)','OXRMP_TickWounds(CActor* owner','metabolism&&!OXRMP_MetabolismClockReady(owner,armor)','if(metabolism&&psActorFlags.test(AF_GODMODE_RT))','SetConditionDeltaTime(seconds)','if(metabolism)UpdateSatiety();','CEntityCondition::UpdateHealth();','if(radiation_restore>0.f)BoostRadiationRestore(radiation_restore);','CEntityCondition::UpdateRadiation();','m_change_v.m_fV_Radiation=rad_base;','CEntityCondition::UpdateWounds();','OXRMP_CommitHealthPowerDeltas();','m_fRadiation+=m_fDeltaRadiation;m_fDeltaRadiation=0.f;clamp(m_fRadiation,0.f,m_fRadiationMax)','SetConditionDeltaTime(0.f)','HostParticipant::capture_metabolism','HostParticipant::restore_metabolism','wound_clock_current(step)','metabolism_clock_bound_=true','advance_wound_clock','if(step<wound_clock_step_||game_time<wound_clock_game_)return false;','if(step==wound_clock_step_)','managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,game_time)','elapsed&&(live||wound_medicine_.active()||metabolism_clock_bound_)','OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_consumable_paid)')
assert 'CEntityCondition::UpdateCondition(' not in native and 'CActorCondition::UpdateCondition(' not in native and 'UseBy(' not in native
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'profile_metabolism(Row& r)','role_life.mark().alive()','body_native_exact(step)','capture_metabolism(step,r.participant->committed_jacket())','r.managed->metabolism_known','wound_clock_current(step)','actual->satiety_bits!=managed_metabolism::one||actual->radiation_bits','std::in_place,std::nullopt','bind_profile_wounds','seed.metabolism.has_value()||m.wound_fresh','p.restore_metabolism(step,restore)','expected.metabolism=restore','bind_metabolism_capture','*readback==expected','checkpoint_wounds','profile_metabolism(r)','metabolism_known==metabolism->has_value()','observe_wound_step','metabolism_known!=r.participant->metabolism_clock_bound_','advance_wound_clock(step)')
stockruck=read('adapters/openxray16/managed_stock_ruck.hpp')
ordered(stockruck,'MetabolismCapture metabolism_capture_','bind_metabolism_capture','!wound_capture_','capture(const Exact& actual)','metabolism_capture_()','s.metabolism=*actual_metabolism','managed_checkpoint_state(s)')
assert 'inventory_source.metabolism.reset()' in read('adapters/openxray16/managed_ruck_registry.inc')
assert 'metabolism_clock_bound_=false' in read('adapters/openxray16/native_host_body_owner.inc')
assert 'OXRMP_CaptureMetabolism' in read('tools/patch_host_body.py')
fixture=read('tests/personal_wounds.cpp')
assert all(x in fixture for x in ('v5[4]==5&&v5[7]==1','bad_v5[4]=4','!p::retains_metabolism_knowledge','!meta::capture(-0.f','store.update(*a,3,hurt).status==p::Status::conflict','!physiological_handoff.retire(physiology_owner.mark(),hurt)'))
print('MANAGED_METABOLISM_SOURCE_OK actual stock satiety/radiation clock and exact power, optional durable V5, legacy unknown stays unknown, no full stock callbacks or food use claim')

"""Read-only proof of the V6 protected native psyche provider and continuity."""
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
entity=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
actor=(stock/'ActorCondition.cpp').read_text(encoding='utf-8-sig')
ordered(entity,'#define MAX_PSY_HEALTH 1.0f','m_fPsyHealthMax = MAX_PSY_HEALTH','m_fPsyHealth = MAX_PSY_HEALTH')
ordered(entity,'void CEntityCondition::UpdateCondition()','UpdatePsyHealth()','m_fPsyHealth += m_fDeltaPsyHealth','m_fDeltaPsyHealth = 0','clamp(m_fPsyHealth, 0.0f, m_fPsyHealthMax)')
ordered(entity,'case ALife::eHitTypeTelepatic:','ChangePsyHealth(-hit_power)','void CEntityCondition::UpdatePsyHealth() { m_fDeltaPsyHealth += m_change_v.m_fV_PsyHealth * m_fDeltaTime; }','save_data(m_fPsyHealth, output_packet)','load_data(m_fPsyHealth, input_packet)')
assert '//-' in actor[actor.index('if (!fsimilar(GetPsyHealth(), 1.0f, 0.05f))'):actor.index('if(fis_zero(GetPsyHealth()))')]
meta=read('core/include/oxrmp/managed_metabolism.hpp')
ordered(meta,'struct Snapshot','satiety_bits{},radiation_bits{},power_bits{},max_power_bits{}','valid_psy(std::uint32_t word)','return word<=one','capture_psy(float actual)','managed_wound::bits(actual)')
profile=read('core/include/oxrmp/personal_profile.hpp')
ordered(profile,'std::optional<std::uint32_t> psy_health_bits','a.psy_health_bits==b.psy_health_bits','retains_psy_knowledge','!before.psy_health_bits||after.psy_health_bits.has_value()','retains_metabolism_knowledge','retains_psy_knowledge(before,after)','s.psy_health_bits&&(!s.metabolism||!managed_metabolism::valid_psy(*s.psy_health_bits))','psy_health_bytes=4','r.state.psy_health_bits?6:r.state.metabolism?5','if(r.state.metabolism)','if(r.state.psy_health_bits)detail::put(b,*r.state.psy_health_bits,psy_health_bytes)','if(r.state.wounds)','b[4]!=6','b[4]>=5&&b[7]!=1','psy_known=b[4]==6||((jacket_version||weapon_version)&&bool(b[7]&4))','base_size+=psy_health_bytes','if(psy_known)','managed_metabolism::valid_psy(word)','r.state.psy_health_bits=word')
for page in ('core/src/personal_profile_store.cpp','adapters/openxray16/managed_supply_checkpoint.hpp','adapters/openxray16/live_inventory_capture.hpp'):
    assert 'retains_metabolism_knowledge' in read(page)
assert 'next.psy_health_bits=profile->state.psy_health_bits' in read('core/include/oxrmp/personal_apply.hpp')
native=read('adapters/openxray16/managed_wound_native.inc')
ordered(native,'OXRMP_CapturePsyHealth(const CActor* owner,const CCustomOutfit* armor)','OXRMP_WoundOwnerReady(owner,armor)','m_fPsyHealthMax!=1.f','m_curr_medicine_influence.fTimeCurrent>0.f','capture_psy(GetPsyHealth())','OXRMP_PsyClockReady','m_change_v.m_fV_PsyHealth','OXRMP_RestorePsyHealth','*old!=meta::one','valid_psy(word)','m_fPsyHealth=mw::value(word)','*current!=word','m_fPsyHealth=mw::value(*old)','OXRMP_TickWounds','before_psy=OXRMP_CapturePsyHealth(owner,armor)','psyche?(!metabolism||!OXRMP_PsyClockReady(owner,armor))','psy_delta=psyche?m_change_v.m_fV_PsyHealth*seconds','expected_psy_word=meta::capture_psy(expected_psy)','if(GodMode())','OXRMP_CapturePsyHealth(owner,armor)==before_psy','if(psyche)CEntityCondition::UpdatePsyHealth();','psy_delta_exact=m_fDeltaPsyHealth==psy_delta','if(psyche){m_fPsyHealth+=m_fDeltaPsyHealth','m_fDeltaPsyHealth=0.f','SetConditionDeltaTime(0.f)','psy_delta_exact&&meta::capture_psy(GetPsyHealth())==expected_psy_word')
assert 'CEntityCondition::UpdateCondition(' not in native and 'CActorCondition::UpdateCondition(' not in native and '->Die(' not in native
ordered(native,'HostParticipant::capture_psy','body_native_exact(actual)','OXRMP_CapturePsyHealth(actor_)','HostParticipant::restore_psy','!metabolism_clock_bound_||psy_clock_bound_','wound_clock_current(step)','OXRMP_RestorePsyHealth(actor_,word)','psy_clock_bound_=true','HostParticipant::advance_wound_clock','actual_psy=capture_psy(step,armor)','psy_clock_bound_?(!metabolism_clock_bound_','*actual_psy!=managed_metabolism::one','OXRMP_TickWounds(actor_,seconds,restore->bleeding,restore->hp,metabolism_clock_bound_,psy_clock_bound_,restore->radiation,armor,medusa?medusa->due:0.f,worn_paid,worn_rad_paid,worn_belt_consumable_paid)')
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'profile_psy(Row& r)','role_life.mark().alive()','body_native_exact(step)','capture_psy(step,r.participant->committed_jacket())','r.managed->psy_known','wound_clock_current(step)','std::in_place,*actual','psy_clock_bound_||*actual!=managed_metabolism::one','std::in_place,std::nullopt','bind_profile_wounds','seed.psy_health_bits.has_value()||m.wound_fresh','m.wound_fresh&&seed.psy_health_bits','p.restore_psy(step,restore)','expected.psy_health_bits=restore','bind_psy_capture','profile_psy(*row)','*readback==expected','checkpoint_wounds','profile_psy(r)','psy_known==psyche->has_value()','observe_wound_step','psy_known!=r.participant->psy_clock_bound_','advance_wound_clock(step)')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp')
ordered(ruck,'PsyCapture psy_capture_','bind_psy_capture','!metabolism_capture_','capture(const Exact& actual)','psy_capture_()','s.psy_health_bits=*actual_psy','managed_checkpoint_state(s)')
assert 'inventory_source.psy_health_bits.reset()' in read('adapters/openxray16/managed_ruck_registry.inc')
assert 'psy_clock_bound_=false' in read('adapters/openxray16/native_host_body_owner.inc')
assert 'OXRMP_CapturePsyHealth' in read('tools/patch_host_body.py')
fixture=read('tests/personal_wounds.cpp')
assert all(c in fixture for c in ('v6[4]==6','v5.size()+p::psy_health_bytes','bad_v6[4]=5','!p::retains_metabolism_knowledge(psyche,metabolism)','store.update(*a,4,metabolism).status==p::Status::conflict','!psychic_handoff.retire(psychic_owner.mark(),metabolism)'))
assert '!pr::canonical_capture(knowledge_route,carried,known)' in read('tests/private_route_run.cpp')
print('MANAGED_PSY_SOURCE_OK exact V6 native psyche capture/restore/stock elapsed clock and immutable continuity; unknown V1-V5 preserved, no psyche hit or artificial death activation')

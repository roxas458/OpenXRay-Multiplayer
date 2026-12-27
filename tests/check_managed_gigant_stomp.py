#!/usr/bin/env python3
"""Read-only source regression: exact original global kick marker, independently proved living guests."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
from patch_managed_ai_attention import edits
patched=edits(engine,{})
def original(p):return (engine/'src/xrGame'/p).read_text(encoding='utf-8-sig')
def overlay(p):return patched[engine/'src/xrGame'/p].decode('utf-8-sig').replace('\r\n','\n')
def read(p):return (root/p).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)
stock='ai/monsters/pseudogigant/pseudo_gigant.cpp'
assert 'set_threaten_data("stand_kick_0", 0.43f)' in original(stock)
old=original(stock);out=overlay(stock)
# The original actor0 and prop/particle/sound effects and ordinary jump victim
# check are truly unchanged, rather than replaced or replayed by OXRMP.
assert out[out.index('void CPseudoGigant::on_threaten_execute()'):]==old[old.index('void CPseudoGigant::on_threaten_execute()'):]
ordered(old,'PlayParticles(m_kick_particles, pos, Direction())','pA->MovingState() & ACTOR_DEFS::mcJump','m_kick_damage - m_kick_damage * dist_to_enemy / m_threaten_dist_max','clamp(hit_value, 0.f, 1.f)','HS.dir = (Fvector().set(0.f, 1.f, 0.f))','HS.power = (hit_value)','LL_GetBoneRoot()','ALife::eHitTypeStrike')
ordered(out,'void CPseudoGigant::OXRMP_ManagedStompPulse()','if(m_oxrmp_stomp_marker==u64(-1))return','++m_oxrmp_stomp_marker','m_oxrmp_stomp_frame=Device.dwFrame','gigant_stomp(*this)')
anim=overlay('ai/monsters/control_animation.cpp')
ordered(anim,'!event.handled && (event.time_perc < cur_perc)','event.handled = true','SAnimationSignalEventData anim_event','anim_event.oxrmp_global=&part==&m_data.global','m_man->notify(ControlCom::eventAnimationSignal')
ctrl=overlay('ai/monsters/control_threaten.cpp')
ordered(ctrl,'void CControlThreaten::activate()','m_oxrmp_stomp_consumed=false','void CControlThreaten::on_event','eAnimationCustom','dynamic_cast<CPseudoGigant*>','!m_oxrmp_stomp_consumed&&event_data->oxrmp_global','stand_kick_0','event_data->time_perc==m_data.time','event_data->motion==skeleton->ID_Cycle_Safe','check_capturer(this,ControlCom::eControlAnimation)','if(exact)m_oxrmp_stomp_consumed=true','m_object->on_threaten_execute()','if(exact)giant->OXRMP_ManagedStompPulse()')
assert ctrl.count('m_object->on_threaten_execute();')==1
source=read('adapters/openxray16/managed_gigant_stomp_native.hpp')
ordered(source,'jumping||!std::isfinite(kick)','distance>=range','kick-kick*distance/range','clamp(hit,0.f,1.f)','giant.GetScriptControl()','typeid(giant)!=typeid(CPseudoGigant)','typeid(*giant.StateMan)!=typeid(CStateManagerGigant)','giant.OXRMP_ManagedStompWitness','frame!=Device.dwFrame','dynamic_cast<CControlThreaten*>','controller->is_active()','check_capturer(controller,ControlCom::eControlDir)','host->birth(giant,false)','scan.agents.same_birth','AgentLife::alive','host->owns(giant,false)','OXRMP_MatchesScriptPair(cls,"CPseudoGigant","se_monster.se_monster","gigant_s")','body->PhysicsRefObject()!=&giant','body->RestrictionType()!=rtMonsterMedium','expected.frame!=Device.dwFrame','expected.same(*actual)')
bridge=read('adapters/openxray16/managed_zone_native.hpp')
ordered(bridge,'bool stomp_current','p.owner.lease.alive()','p.source.frame==Device.dwFrame','p.step==physics_world()->StepsNum()','managed_gigant_stomp::current','bool deliver_stomp','with_managed_zone_member','lease.same_lifetime','native_guest_actor::same_identity','solved.step!=p.step','solved.jumping','registry.record_managed_gigant_stomp(guest,pose,solved.step,++serial,p.source)')
ordered(bridge,'void gigant_stomp(CPseudoGigant& giant)','if(!hints_current()||capture_order==UINT64_MAX)return','managed_gigant_stomp::proof(giant)','stomp_pending.size()','reservation.committed=true','earlier_source(slot->owner.lease,slot->capture_order)','deliver_stomp(pulse)','void refresh_owner_frame()','flush_sources()')
ordered(bridge,'bool earlier_source','p->capture_order<ordering','p->owner.lease.same_lifetime(lease)','void flush_sources','pending[i]->capture_order','stomp_pending[i]->capture_order','std::sort(order.begin(),order.begin()+count','a.order<b.order','deliver_stomp(captured);p.reset()','deliver(captured);p.reset()')
assert 'for(const auto& p:stomp_pending)if(p)return false' in bridge
assert 'for(auto& p:stomp_pending)if(p&&p->source.frame!=Device.dwFrame)p.reset()' in bridge
registry=read('adapters/openxray16/managed_zone_registry.inc')
queue=registry[registry.index('bool queue_managed_gigant_stomp('):registry.index('bool consume_managed_damage(')]
ordered(queue,'target.GetOutfit()','managed_gigant_stomp::current(expected)','zone_owner(target,pose,step,ALife::eHitTypeStrike)','r->managed->solved->jumping','target.MovingState()&ACTOR_DEFS::mcJump','melee_motion_ready(step)','managed_gigant_stomp::current(expected)','rig->LL_GetBoneRoot()!=0','managed_gigant_stomp::power','managed_zone_damage::Kind::strike,0,*hit_power,{0.f,1.f,0.f},true,false,1','managed_gigant_stomp::current(expected)','r->managed->zones.push(hit,step)','r->managed->damage_order=hit.order')
for forbidden in ('u_EventSend(','on_threaten_execute(','EnemyMan.add_enemy','Actor()->','lock_accel_for(','SetHealth('):assert forbidden not in queue,forbidden
assert 'remote_zone_settle(r,hit,step)' in registry and 'apply_zone_motion(hit,step)' in registry
assert 'managed_gigant_stomp_native.hpp' in read('tools/patch_openxray.py')
print('MANAGED_GIGANT_STOMP_SOURCE_OK original animation marker and exact same-frame living guest Strike/rollback owner')

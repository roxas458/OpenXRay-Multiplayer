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
assert out[out.index('void CPseudoGigant::on_threaten_execute()'):].replace('    if(m_oxrmp_stomp_world_only)return; // only actual private-target native marker\n','')==old[old.index('void CPseudoGigant::on_threaten_execute()'):]
ordered(old,'PlayParticles(m_kick_particles, pos, Direction())','pA->MovingState() & ACTOR_DEFS::mcJump','m_kick_damage - m_kick_damage * dist_to_enemy / m_threaten_dist_max','clamp(hit_value, 0.f, 1.f)','HS.dir = (Fvector().set(0.f, 1.f, 0.f))','HS.power = (hit_value)','LL_GetBoneRoot()','ALife::eHitTypeStrike')
ordered(out,'void CPseudoGigant::OXRMP_ManagedStompPulse()','if(m_oxrmp_stomp_marker==u64(-1))return','++m_oxrmp_stomp_marker','m_oxrmp_stomp_frame=Device.dwFrame','gigant_stomp(*this)')
anim=overlay('ai/monsters/control_animation.cpp')
ordered(anim,'!event.handled && (event.time_perc < cur_perc)','event.handled = true','SAnimationSignalEventData anim_event','anim_event.oxrmp_global=&part==&m_data.global','m_man->notify(ControlCom::eventAnimationSignal')
ctrl=overlay('ai/monsters/control_threaten.cpp')
ordered(ctrl,'void CControlThreaten::activate()','m_oxrmp_stomp_consumed=false','void CControlThreaten::on_event','eAnimationCustom','dynamic_cast<CPseudoGigant*>','!m_oxrmp_stomp_consumed&&event_data->oxrmp_global','stand_kick_0','event_data->time_perc==m_data.time','event_data->motion==skeleton->ID_Cycle_Safe','check_capturer(this,ControlCom::eControlAnimation)','if(exact)m_oxrmp_stomp_consumed=true','m_object->on_threaten_execute()','if(exact)giant->OXRMP_ManagedStompPulse()')
assert ctrl.count('m_object->on_threaten_execute();')==1
source=read('adapters/openxray16/managed_gigant_stomp_native.hpp')
ordered(source,'jumping||!std::isfinite(kick)','distance>=range','kick-kick*distance/range','clamp(hit,0.f,1.f)','giant.GetScriptControl()','typeid(giant)!=typeid(CPseudoGigant)','typeid(*giant.StateMan)!=typeid(CStateManagerGigant)','host->birth(giant,false)','scan.agents.same_birth','AgentLife::alive','host->owns(giant,false)','OXRMP_MatchesScriptPair(cls,"CPseudoGigant","se_monster.se_monster","gigant_s")','body->PhysicsRefObject()!=&giant','body->RestrictionType()!=rtMonsterMedium','giant.OXRMP_ManagedStompWitness','frame!=Device.dwFrame','dynamic_cast<CControlThreaten*>','controller->is_active()','check_capturer(controller,ControlCom::eControlDir)','expected.frame!=Device.dwFrame','expected.same(*actual)')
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

# Initiate the exact stock controller with a fresh selected protected actor,
# preserving the original captures/cooldown, then reborrow only that key.
manager=overlay('ai/monsters/control_manager_custom.cpp')
section=manager[manager.index('void CControlManagerCustom::check_threaten()'):manager.index('// MELEE JUMP',manager.index('void CControlManagerCustom::check_threaten()'))]
ordered(section,'m_threaten->OXRMP_PrepareManaged()','if(!managed)','m_man->check_start_conditions(ControlCom::eControlThreaten)','m_object->check_start_conditions(ControlCom::eControlThreaten)','if(managed)m_object->OXRMP_HandoffSpecial()','m_man->capture(this, ControlCom::eControlThreaten)','ctrl_data->animation = m_threaten_anim','ctrl_data->time = m_threaten_time','m_man->activate(ControlCom::eControlThreaten)')
ordered(ctrl,'bool CControlThreaten::OXRMP_PrepareManaged()','if(is_active())return false','m_oxrmp_stomp_target={}','m_man->is_captured_pure()||m_object->EnemyMan.get_enemy()','ID_Cycle_Safe("stand_kick_0").valid()','OXRMP_ManagedStompCooldownReady()','gigant_stomp_target(*giant,nullptr,selected)','OXRMP_ManagedStompCanStart(selected.foot)','is_face_target(selected.foot,PI_DIV_6)','m_oxrmp_stomp_target=selected','void CControlThreaten::activate()','m_man->capture_pure(this)','m_man->path_stop(this)','m_man->move_stop(this)','m_oxrmp_stomp_target.foot:m_object->EnemyMan.get_enemy()->Position()','global.set_motion(skel->ID_Cycle_Safe(m_data.animation))','global.actual = false','add_anim_event(')
ordered(ctrl,'void CControlThreaten::update_schedule()','if(m_oxrmp_stomp_target.key.active())','m_object->EnemyMan.get_enemy()||m_object->GetScriptControl()','notify(ControlCom::eventThreatenEnd,0)','gigant_stomp_target(*giant,&m_oxrmp_stomp_target.key,current)','m_oxrmp_stomp_target.key.same(current.key)','angle_to_target(current.foot)','void CControlThreaten::on_release()','m_oxrmp_stomp_target={}')
ordered(ctrl,'if(exact)m_oxrmp_stomp_consumed=true','if(m_oxrmp_stomp_target.key.active())','if(exact&&oxrmp::managed_ai_attention_native::gigant_stomp_target(*giant,&m_oxrmp_stomp_target.key,current)','m_oxrmp_stomp_target.key.same(current.key)&&!giant->EnemyMan.get_enemy()','giant->OXRMP_ManagedGuestStompExecute();','return;','m_object->on_threaten_execute()')
ordered(out,'bool CPseudoGigant::OXRMP_ManagedStompCooldownReady()','inherited::check_start_conditions(ControlCom::eControlThreaten)','m_time_next_threaten<=time()','bool CPseudoGigant::OXRMP_ManagedStompCanStart','OXRMP_ManagedStompCooldownReady()&&OXRMP_ManagedStompRange(point)','void CPseudoGigant::OXRMP_ManagedGuestStompExecute()','m_oxrmp_stomp_world_only=true','on_threaten_execute();','OXRMP_ManagedStompPulse();','void CPseudoGigant::on_threaten_execute()','PlayParticles(m_kick_particles, pos, Direction())','if(m_oxrmp_stomp_world_only)return;','Actor()->Cameras()')
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
sel=ai[ai.index('bool gigant_stomp_target('):ai.index('bool monster_notice(')]
ordered(sel,'managed_gigant_stomp::canonical(giant)','giant.EnemyMan.get_enemy()','if(!expected)return !giant.control().is_captured_pure()&&!giant.animation_movement_controlled()','expected->incarnation==origin->birth','control->OXRMP_ManagedTarget(*expected)','pose.id==expected->guest','pose.birth==expected->birth','pose.native_client==expected->client','monster_matches(guest,*relation)','giant.OXRMP_ManagedStompRange','select_sensory_candidate(giant','direct_guest_view(giant,guest','with_managed_zone_member(pick->lease','lease.same_lifetime','exact_frame_body','registry.managed_gigant_stomp_role','MeleeKey key{','expected&&!expected->same(key)','after->birth!=origin->birth')
for forbidden in ('EnemyMan.add_enemy','set_enemy(','u_EventSend(','Actor()->','new CActor'):assert forbidden not in sel,forbidden
reg=read('adapters/openxray16/native_guest_registry.hpp')
ordered(reg[reg.index('bool managed_gigant_stomp_role('):reg.index('bool record_managed_gigant_stomp(')],'target.GetOutfit()','zone_owner(target,pose,step,ALife::eHitTypeStrike)','r->managed->solved->step!=step','melee_motion_ready(step)','LL_GetBoneRoot()!=0','role=r->managed->exact.managed->role')
print('MANAGED_GIGANT_TARGET_SOURCE_OK original cooldown/capture/activation, exact guest role and current marker, no actor0 fallback')

# The given CoP data has a nonzero panic threshold for the giant. No retail
# config is bundled here: the actual pinned original controller body is the
# behavioral witness, with the original ordinary melee gate kept separate.
stock_start=old[old.index('bool CPseudoGigant::check_start_conditions('):old.index('void CPseudoGigant::on_activate_control(')]
ordered(stock_start,'inherited::check_start_conditions(type)','type == ControlCom::eControlThreaten','m_time_next_threaten > time()','!EnemyMan.get_enemy()','dist > m_threaten_dist_max','dist < m_threaten_dist_min')
for forbidden in ('panic_threshold(', 'get_danger_type(', 'at_home(', 'Morale.', 'can_attack_on_move('):
    assert forbidden not in stock_start and forbidden not in sel,forbidden
assert 'managed_melee_species_native::ready(giant)' not in sel
ordinary=read('adapters/openxray16/managed_melee_species_native.hpp')
assert 'monster.panic_threshold()' in ordinary and 'threshold<=1.f&&fis_zero(threshold)' in ordinary
print('MANAGED_GIGANT_STOCK_RANGE_COMPAT_SOURCE_OK actual special-state cooldown/range independent of ordinary panic decision')

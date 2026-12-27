#!/usr/bin/env python3
"""Read-only source oracle for actual host wound/terminal edge and prior common group."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding='utf-8-sig')
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
a='adapters/openxray16/'
life=read(a+'managed_life_edge.hpp')
ordered(life,'struct WoundClock','std::optional<WoundClock> wound_','gap()noexcept{last_.reset();wound_.reset();}','ack_gap()noexcept{last_.reset();}','observe_wound_clock(',
        'terminal_||!wound_','a.role.same(role)','a.body.same(body)','wound_->link.same(link)','a.base==b','a.world==world','member.campaign()','a.scope.identity==identity','a.scope.token==token','a.scope.grant!=grant','a.scope.world!=world_epoch','a.role_id!=role_id','step<a.step',
        '!before_alive','before<=0.f','after_alive!=(after>0.f)','if(after_alive){a.step=step;','step>a.step','gap();terminal_=true','ManagedEdge(b,member,world,exact,role_id,step)')
ordered(life,'observe(const bootstrap::BaselineId&','acknowledged.op!=native_guest_role::Op::acknowledge','native_guest_role::same_owner','if(actor_alive)','last_=Alive','link.alive()','wound_=WoundClock{*last_,link}')
frame=between(read(a+'native_guest_managed_frame.inc'),'bool sample_managed_life(','bool frame_managed(')
ordered(frame,'active_body_witness()','native_guest_role_current(lease)','const auto link=lease.body_lifetime()','native_guest_role::Op::grant','native_guest_role::same_owner','if(ack&&!exact_ack)m.native_life.gap()','auto fault=','managed_condition_fault(','auto confirmed=','r->actor->set_health(0.f)','managed_death(edge)','auto terminal_ack=','if(exact_ack)','native_life.observe(','if(!before_alive)return terminal_ack(before)','observe_wound_step(*r,current_step)','native_life.observe_wound_clock(','current_step,before_alive,before,after_alive,after','return confirmed(*edge)','if(!after_alive)return terminal_ack(after)','if(!exact_ack)','if(!ack&&m.wound_known)m.native_life.ack_gap()','damage_armed=false','if(advanced&&(m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending()))return fault()','apply_static_impact(current_step,current_step,false)','else{','consume_managed_damage(*r,current_step,exact_ack)','apply_static_impact(m.damage_armed','native_life.observe(','return confirmed(*edge)')
rollback=read(a+'party_rollback_runtime.inc')
fault=between(rollback,'void managed_condition_fault(','void managed_emission_native_history_loaded(')
ordered(fault,'r.managed_frozen','session()','owner_epoch','r.epoch!=epoch','r.level!=level','loaded_lineage.id!=campaign','campaign_world::capture()==facts','authority.open()','authority.session!=epoch','authority.world!=world','r.managed_revoke=r.managed_frozen=true;r.managed_schedule=false')
assert 'ManagedEdge' not in fault and 'observer_recovery.offer' not in fault
assert 'matching_member(saved.member,*group)' in read(a+'host_only_rollback.hpp')
print('MANAGED_TERMINAL_WOUND_SOURCE_OK current exact already-dead native sample, owned clock death beats stale queued hits, hard gaps and prior common checkpoint')

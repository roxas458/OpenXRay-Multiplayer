#!/usr/bin/env python3
"""Read-only source oracle: uncertain local R/T/Y readback fences shared writes, never lost ACK."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding='utf-8-sig')
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
a='adapters/openxray16/'
j=read(a+'managed_pm_reload.hpp')
post=between(j,'bool fault_after(','void fail()')
ordered(post,'std::lock_guard','!owner.alive()','phase_!=Phase::idle&&!owner_.same(owner)','owner_=owner;phase_=Phase::fault')
assert 'phase_!=Phase::idle' in j[j.index('bool blocked()'):j.index('void reset_world()')]
r=read(a+'pending_inventory_native.inc')
post=between(r,'bool equipment_postcondition_fault(','bool bind_debit(')
ordered(post,'guest_story::live(exact)','exact.role!=guest_story::Role::managed_host_participant','view_scope_','guest_story::same_owner_scope','view_life_.same(owner)','custody_.owns(owner)','rl::journal().fault_after(owner)','world_fault()')
assert 'rl::journal().blocked()' in r[r.index('bool world_busy()'):r.index('namespace fs=')]
assert 'rl::journal().reset_world()' in r[r.index('void shutdown()'):]
assert 'return runtime().equipment_postcondition_fault(exact,owner)' in r
assert 'pending_inventory::managed_world_drop_blocked()' in read(a+'party_rollback_runtime.inc')
reg=read(a+'managed_medkit_registry.inc')
gear=between(reg,'if(na::weapon_verb(verb))','// H/G/F')
ordered(gear,'caps&na::capability(verb)','const auto recovery=','managed_equipment_postcondition_fault(*admitted,owner)','try{','managed_reload_pm(*admitted)','managed_pm_hand(*admitted','row=find(h)','native_result.status==gear::Status::recovery)return recovery()','managed_medkit_inventory(*row)','!actual)return recovery()','!(*actual==*before)','return recovery()','refused.status==na::Status::denied','native_result.status!=gear::Status::applied','return recovery()','applied.status!=na::Status::applied','source.status!=na::Status::idle','na::weapon_follows(verb,source,applied)','return recovery()','return applied;','catch(...){return recovery();}')
# The new actual combat transaction may also fence after a committed native
# effect. Restrict the earlier no-fault assertion to unrelated supply/refresh.
fire=between(reg,'native_guest_action::Outcome consume_managed_discharge(','void managed_action_frame(')
ordered(fire,'const auto result=projectile::execute_guest_discharge','const auto postcommit_fault=','managed_attribution_postcommit_fault','managed_equipment_postcondition_fault(admitted,owner)')
echo=between(reg,'if(na::echo_active_verb(verb))','if(verb==na::Verb::drop_echo)')
ordered(echo,'managed_echo_active_ready','const auto recovery=','managed_equipment_postcondition_fault','managed_echo_active(*admitted,equip)',
        'native_result.status==gear::Status::recovery','managed_medkit_inventory(*row)','*actual==*projected','na::matches_verb(verb,applied)')
prior=reg[:reg.index('if(na::weapon_verb(verb))')].replace(fire,'').replace(echo,'')
assert 'managed_equipment_postcondition_fault' not in prior
assert 'managed_equipment_postcondition_fault' not in reg[reg.index('// H/G/F'):]
print('MANAGED_EQUIPMENT_POSTCONDITION_SOURCE_OK exact local owner uncertainty blocks later saves/actions; no lost-ACK or refresh fault')

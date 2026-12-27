#!/usr/bin/env python3
"""Actual attached AI sensory and independent supported native condition receiver."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(path):return (root/path).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
ep=read('net/src/checkpoint_native_load_vote_endpoint.inc')
reg=read('adapters/openxray16/native_guest_registry.hpp')
owner=read('adapters/openxray16/remote_native_registry_owner.hpp')
runtime=read('adapters/openxray16/native_guest_host_runtime.hpp')
provider=read('adapters/openxray16/managed_projectile_registry.inc')
ordered(ep,'Endpoint::checkpoint_native_condition_party()','checkpoint_native_load_vote_active()','checkpoint_load_vote_controls_clear(now)',
    'checkpoint_native_sensory_party()','Endpoint::checkpoint_native_sensory_party()','checkpoint_load_vote_cohort(now)',
    'native_guest_role_current(row.lease)','native_guest_motion::exact_scope')
sensory=reg[reg.index('bool visit_remote_sensory_party('):reg.index('bool visit_remote_ai_member(')]
ordered(sensory,'!remote_pending_mode_||frame_active_','checkpoint_native_sensory_party()','party->size()>bootstrap::max_managed_guests',
    'same_party','checkpoint_native_sensory_party()','count_if(rows_.begin()','a.lease.same_lifetime','observer_action::same(a.binding,b.binding)',
    'remote_live_scene::same_grant','if(!same_party())return false','visit_remote_visuals','seen[n]','same_party()',
    'exact->managed->role_life.mark().same(role)','exact->participant->actor_!=&actor','exact->actor->ID!=pose.id',
    'inspect(actor,static_cast<const CSE_ALifeCreatureActor&>(*exact->actor)','!current||malformed||!same_party()',
    'if(!seen[n])return false')
member=reg[reg.index('bool visit_remote_ai_member('):reg.index('// Synchronous checked READ-ONLY visual observer.')]
ordered(member,'expected.alive()','checkpoint_native_sensory_party()','same_party','visit_remote_sensory_party',
    'row->actor.get()==&entity','row->participant->actor_==&actor','native_guest_role_current(lease)',
    'solved_body_observation','selected=Pick','!complete||malformed||!selected','remote_receipt_current','acknowledged_motion',
    'same_party()','remote_live_scene::same_grant','actual->sample==w.sample.sample','native_guest_actor::same_identity',
    'auto* r=current()','inspect(static_cast<const CActor&>','return current()!=nullptr')
ordered(owner,'visit_ai_sensory','owner_.owner_thread()','frame_!=Device.dwFrame','owner_.frame','registry.visit_remote_sensory_party',
    'with_ai_member','owner_.owner_thread()','frame_!=Device.dwFrame','current_active(expected)','owner_.frame',
    'registry.visit_remote_ai_member','lease.same_lifetime(expected)','inspect(registry,actor,entity,lease,pose,solved)')
ordered(runtime,'template<class Visitor>inline bool with_managed_projectile_member','remote_pending::native_owner().has_native_roles()',
    'remote_pending::native_owner().with_ai_member','runtime().with_managed_projectile_member')
ordered(runtime,'template<class Visitor>inline bool with_managed_melee_member','remote_pending::native_owner().has_native_roles()',
    'remote_pending::native_owner().with_ai_member','runtime().with_managed_melee_member')
ordered(runtime,'template<class Visitor>bool visit_managed_sensory_party_ai','if(remote_ai_owner())return remote_pending::native_owner().visit_ai_sensory',
    'return runtime().visit_managed_sensory_party')
ordered(provider,'managed_damage_owner','bool allow_remote=false','remote_pending_mode_&&allow_remote','!motion',
    'verified_managed_motion_scope','acknowledged_motion','damage_armed','body_native_exact(body)','primary_motion_pair(false)',
    'if(remote_pending_mode_)','!allow_remote||!owner->managed','remote_inventory_context()','remote_inventory_new_writes_allowed()',
    'remote_inventory_world(*r,false)','remote_inventory_receipt(*r)','checkpoint_native_condition_party()','current.lease.same_lifetime(lease)',
    'current.acknowledged.solved.role==owner->managed->role')
ordered(provider,'remote_jacket_condition_source','remote_inventory_world(r,false)','remote_inventory_receipt(r)',
    'active.custody.jacket_damage_source(owner,audited)','active.custody.snapshot_live(active.durable,owner,audited)',
    'remote_jacket_condition_settle','remote_jacket_condition_source(r,owner,before)',
    'active.custody.note_jacket_wear(owner,before,after,receipt)','active.custody.snapshot_live(active.durable,owner,after)')
ordered(provider,'bool apply_worn_condition','if(remote_pending_mode_){if(!remote_jacket_condition_source',
    'prepare_stock_armor_wear','finish_stock_armor_wear','if(remote_pending_mode_)return remote_jacket_condition_settle',
    'pending_inventory::settle_managed_jacket_damage')
ordered(provider,'Row* projectile_owner','managed_damage_owner(target,pose,step,true)','projectiles.ready()',
    'queue_managed_projectile','projectiles.push(hit,step)','Row* melee_owner','managed_damage_owner(target,pose,step,true)',
    'melee.ready()','queue_managed_melee','melee.push(hit,step)')
for path in ('managed_ai_attention_native.hpp','managed_projectile_native.hpp','managed_stalker_contact_native.hpp'):
    assert 'native_guest_host_runtime::visit_managed_sensory_party_ai(' in read('adapters/openxray16/'+path),path
assert 'native_guest_host_runtime::remote_ai_owner()||!begin()' in read('adapters/openxray16/managed_stalker_contact_native.hpp')
ordered(read('adapters/openxray16/runtime_impl.hpp'),'remote_pending::native_owner().update(endpoint,listener,writer,bank,content)',
    'managed_ai_attention_native::refresh_owner_frame()','managed_stalker_contact_native::refresh_owner_frame()','managed_projectile_native::refresh_owner_frame()')
ordered(read('adapters/openxray16/remote_active_role_registry.inc'),'frame_authenticated_managed','remote_receipt_current(h,lease,binding,exact)',
    'sample_managed_life(r,lease,binding,step)','controller.observe(story,witness)')
ordered(read('adapters/openxray16/native_guest_managed_frame.inc'),'if(advanced&&!consume_managed_damage(*r,current_step,exact_ack))',
    'native_life.observe(','return confirmed(*edge)')
print('REMOTE_NATIVE_AI_OWNER_SOURCE_OK complete attached actual native sensory/stock contact; independently owned supported attack receiver')

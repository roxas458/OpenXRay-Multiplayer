#!/usr/bin/env python3
"""Exact staged native managed role admission; source-only, no builds."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
reg=read('adapters/openxray16/native_guest_registry.hpp')
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
owner=read('adapters/openxray16/native_host_body_owner.inc')
world=read('adapters/openxray16/native_host_body_world.inc')
contacts=read('adapters/openxray16/native_host_primary_contact_world.inc')
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
assert 'bool managed_admission_ready(' in frame
admit=frame.split('bool managed_admission_ready(',1)[1].split('bool begin_managed(',1)[0]
ordered(admit,'pending_inventory::managed_requested()','OXRMP_MANAGED_ADMISSION_READY_PRESENT','pending_inventory::managed_admission_ready','managed_hooks_.available(lease)','acknowledged_motion','managed_admission_preflight')
assert 'complete_supply_scene' in admit and 'checkpoint_wounds' in admit and 'checkpoint_clock_clear' in admit
assert 'managed_motion_' in admit and 'bootstrap::max_managed_guests' in admit
begin=frame.split('bool begin_managed(',1)[1].split('solved_body_observation(',1)[0]
ordered(begin,'managed_admission_ready','std::make_unique<ManagedState>','claim_managed','install_ruck','managed_hooks_.begin','activate_body','primary_motion_pair(true)','controller.open')
refresh=reg.split('bool refresh_prepared(',1)[1].split('bool erase_prepared(',1)[0]
assert '!has_managed_role()' not in refresh and 'managed_admission_ready' in refresh
assert 'std::stable_partition' in reg or 'existing_first' in reg
assert 'PreflightHostBodyCore(' in world and 'PrepareHostBodyCore(' in world
assert 'PreflightHostBodyParty' in contacts and 'HostActor0PairCurrent' in contacts
fixture=read('tests/native_host_primary_contact.cpp')
ordered(fixture,'!oxrmp_preflight_host_body_party','m->host_resource_dormant','world->PreflightHostBodyCore','m->host_resource_dormant','world->PrepareHostBodyCore')
assert 'm.jacket_pending||m.jacket_drop_pending||m.echo_pending||m.echo_drop_pending||m.medusa_pending||m.box_pending' in admit
assert 'managed_admission_preflight' in owner and 'oxrmp_preflight_host_body_party' in owner
wire=read('net/src/native_guest_action_impl.inc')
endpoint=read('net/src/native_guest_action_endpoint.inc')
physical=wire.split('bool action_physical_single(',1)[1].split('bool action_shared_single_current(',1)[0]
single=wire.split('bool action_shared_single_current(',1)[1].split('static bool independent_medicine_verb(',1)[0]
assert 'probes.size()!=1' in physical and 'other->state!=ENET_PEER_STATE_DISCONNECTED' in physical
assert 'native_guest_action_readonly' in single and 'action_physical_single(peer,p)' in single and 'ScopeMode::single' in single
for name in ('action_combat_current','action_jacket_drop_current','action_echo_drop_current'):
    assert 'if(!action_shared_single_current(peer,p,now))return ' in wire.split(name+'(ENetPeer* peer',1)[1].split('\n}',1)[0],name
for name in ('action_extended_mask','action_expanded_boxes_mask'):
    assert 'if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return 0;' in wire.split(name+'(ENetPeer* peer',1)[1].split('\n}',1)[0],name
for name in ('action_jacket_current','action_echo_current','action_medusa_current','action_echo_active_current'):
    assert 'if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;' in wire.split(name+'(ENetPeer* peer',1)[1].split('\n}',1)[0],name
for name in ('action_treatment_current','action_consumption_mask'):
    assert 'if(!action_medicine_current(peer,p,now))return ' in wire.split(name+'(ENetPeer* peer',1)[1].split('\n}',1)[0],name
ordered(wire,'bool action_private_current(', 'ScopeMode::private_medicine', 'stamp->party.size()!=probes.size()', 'other->state!=ENET_PEER_STATE_CONNECTED', 'observer_paired(', 'action_role_retained_ack(', 'expected.lease.same_lifetime(c.lease)', 'same(expected.binding,*c.actions.binding)', 'expected.acknowledged.solved.role==ack->solved.role', 'action_dialogue_blocks_host(', 'sleep_blocks_host(', 'a.deferred&&!compatible', 'found==stamp->party.size()')
ordered(wire,'bool action_verb_current(', 'Verb::refresh_weapon', 'independent_medicine_verb(verb)', 'action_medicine_current(', 'else if(!action_shared_single_current(', 'action_consumption_mask(', 'action_caps(peer,p,now)&na::capability(verb)')
assert 'action_verb_current(e.peer,p,now,req->verb)||sleep_blocks_host(p)' in wire
ordered(endpoint.split('bool Endpoint::handle_native_guest_action(',1)[1],'!na::subscription(a.pending->verb)&&!p_->action_verb_current','value=handle(accepted)')
ordered(endpoint,'bool Endpoint::set_native_guest_action_readonly_host(', 'clear_action_provider_stamps(a)', 'Mode::readonly',
        'bool Endpoint::set_native_guest_action_host(', 'clear_action_provider_stamps(a)', 'private_base=na::use_medkit_cap|na::refresh_weapon_cap',
        'capabilities&~(private_base|(independent_ground?ground_base:0))','native_guest_party_members()', 'Mode::private_medicine','action_private_current(', 'action_physical_single(', 'Mode::single')
# The independent native provider is integrated separately; until that
# source lands this branch still proves the existing readonly fallback.
if 'managed_independent_medicine_frame(h,lease,binding)' in frame:
    assert 'managed_independent_medicine_frame(h,lease,binding)' in frame and 'else managed_action_frame(h,lease,binding)' in frame
    provider=read('adapters/openxray16/managed_medkit_registry.inc')
    assert 'set_native_guest_action_readonly_host' in provider and 'set_native_guest_action_host' in provider
else:
    readonly=frame.split('void managed_readonly_action_frame(',1)[1].split('bool frame_managed(',1)[0]
    ordered(readonly,'enable_native_guest_action_readonly_host','!na::subscription','verified_managed_motion_scope','acknowledged_motion','managed_medkit_inventory','known_supply_outcome(na::Status::idle,*state,0)')
    assert 'else managed_action_frame(h,lease,binding)' in frame
print('MANAGED_NATIVE_PARTY_ADMISSION_SOURCE_OK')

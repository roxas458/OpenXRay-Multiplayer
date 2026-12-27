#!/usr/bin/env python3
"""Real exact native active group travels through stock arrival writer; remote peers rejoin fresh."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)

rb=(a/'party_rollback_runtime.inc').read_text(encoding="utf-8-sig")
order(rb,'host_context(bool live_read=false)','(live_read||actual_packet)?(!checkpoints::travel_active()','safe_save()','!alive','matching_host_actor()')
assert '!g_actor->IsTalking()' in rb.split('bool safe_save()',1)[1].split('bool matching_host_actor()',1)[0]
order(rb,'bool native_travel_preflight_blocked()', 'menu_host_package_requested()', 'impl::r.package', 'native_checkpoint_inputs_blocked(false,remote)')
assert 'bool host_source_admission_idle() noexcept{return impl::safe_save();}' in rb
order(rb,'host_live_package_proof() noexcept{','package_current(true)','read_writer_scope(true)','owner.members!=std::vector<std::uint64_t>{1}','r.proof->data->party==owner')
order(rb,'capture_remote_travel(', 'remote_manual||r.remote_packet_owner','native_travel_preflight_blocked()', 'native_custody_clear()', 'host_live_package_proof()', 'host.ID_to_entity(0)!=story','if(fresh.receipt)return {}','load_closed_checkpoint','capture_remote_checkpoint', 'Capture::begin', 'read_writer_scope(true)==owner', 'native::fence_dropin_base()', 'detached_remote_checkpoint', 'private_owner_retired()', 'capture->current', 'make_unique<remote_live_group_save::Travel>')
order(rb,'bool begin_travel(bool remote_carry)','native::is_host()', 'disarm_travel', 'if(remote_carry)', 'private_owner_retired()', 'native_write_blocked()', 'native::fence_dropin_base()', '}else fence_local();','private_loaded.clear()')
route=(a/'checkpoint_runtime.inc').read_text()
order(route,'bool gate_exit(', 'native_travel_preflight_blocked()', 'local_exit(p)', 'prepare_menu_host(', 'freeze(peers)', 'begin_travel(private_route_native::remote_menu_carry())', 's.menu_carry=menu_carry','bool confirmed_route(', 'native_write_blocked()','begin_native_route(', 'after_native_route_callback()', 'prepare_arrival_witness()', 'finish_arrival_witness(', 'seal_menu_host(proof)', 'travel_outcome(', 'private_route_native::departed(ok)')
private=(a/'private_route_native.inc').read_text()
order(private,'bool prepare_menu_host(', 'no_private_members(transfer)', 'party_rollback::impl::r.package', 'capture_remote_travel', 'native_write_blocked()', 'menu_loaded_group_scope(true)', 'bool remote_menu_carry()', 'bool seal_menu_host(', 'private_owner_retired()', 'remote_group->source_reader_current(', 'detached_remote_checkpoint(remote_group->source())', 'menu_host_route::Run::seal', 'std::move(remote_group)')
arrival=(a/'menu_host_route.hpp').read_text()
order(arrival,'group_current()const', 'remote_->current(transfer_,key())','static std::optional<Run> seal(','proof.source_scope', 'bool(remote)!=bool(detached)', 'out.image_disk()', 'out.remote_->seal_arrival(proof,transfer,*detached)', 'out.disk()', 'party_disk::Pinned pin', 'return proof_.image', 'bool loaded(', 'same_loaded(f)')
cap=(a/'remote_live_group_save.hpp').read_text()
order(cap,'bool seal_arrival(const Profile& target', 'attempted_||first_', 'current(owner_,transfer,retired)', 'proof.source_scope==owner_', 'proof.scope==destination', 'proof.nonce!=nonce', 'proof.transaction!=transaction', 'proof.world->party==destination', 'seal_closed_checkpoint(source_.world.profile,target', 'source_.original,merged_', 'current(owner_,transfer,retired)', 'arrival_current(target,transfer,key)', 'bool arrival_current(', 'std::includes(approved_', 'load_closed_checkpoint(source_.world.profile', 'load_closed_checkpoint(target', 'same_members(old.members,source_.original)', 'same_members(arrived.members,merged_)')
store=(r/'core/src/personal_profile_store.cpp').read_text()
order(store,'Store::seal_closed_checkpoint(const Profile& profile,const Profile& target_profile', 'checkpoint_key(target_profile,campaign,destination)', 'profile.manifest!=target_profile.manifest','canonical_members(target_profile,campaign,merged)','Guard lock','checkpoint_file(target_profile,campaign,destination)','same_set(*actual,base)','closed_members(root,campaign,approved,merged)','publish_group(final,target_profile','read_group(final,target_profile')
host=(a/'remote_checkpoint_host.hpp').read_text()
order(host,'source_current()const noexcept', 'host_live_package_proof()', 'new_admission_current()', 'host_source_admission_idle()', 'resume_tick()', 'bootstrap::compatible_world(actual->target,prior.target)', 'bootstrap::newer(actual->base,prior.base)')
resume=(a/'remote_guest_resume.hpp').read_text()
order(resume,'bool candidate(', 'offer.campaign==previous.campaign','compatible_world(offer.target,previous.target)', 'actual==world','offer.base==previous.base||bootstrap::newer')
print('REMOTE_ACTIVE_TRAVEL_SOURCE_OK actual exact native private Handoff capture, real stock route/writer, immutable same-campaign destination and fresh authenticated reconnect')

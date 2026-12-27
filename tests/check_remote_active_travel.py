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
order(rb,'capture_remote_travel(', 'remote_manual||r.remote_packet_owner','native_travel_preflight_blocked()', 'native_custody_clear()', 'host_live_package_proof()', 'host.ID_to_entity(0)!=story','first_bank().discard_older(history.load)','load_closed_checkpoint','capture_remote_checkpoint', 'Capture::begin', 'read_writer_scope(true)==owner', 'native::fence_dropin_base()', 'detached_remote_checkpoint', 'private_owner_retired()', 'capture->current', 'make_unique<remote_live_group_save::Travel>')
order(rb,'bool begin_travel(bool remote_carry)','native::is_host()', 'disarm_travel', 'if(remote_carry)', 'private_owner_retired()', 'native_write_blocked()', 'native::fence_dropin_base()', '}else fence_local();','private_loaded.clear()')
route=(a/'checkpoint_runtime.inc').read_text()
order(route,'bool gate_exit(', 'native_travel_preflight_blocked()', 'local_exit(p)', 'prepare_menu_host(', 'freeze(peers)', 'begin_travel(private_route_native::remote_menu_carry())', 's.menu_carry=menu_carry','bool confirmed_route(', 'native_write_blocked()','begin_native_route(', 'after_native_route_callback()', 'prepare_arrival_witness()', 'finish_arrival_witness(', 'seal_menu_host(proof)', 'travel_outcome(', 'private_route_native::departed(ok)')
private=(a/'private_route_native.inc').read_text()
order(private,'bool prepare_menu_host(', 'no_private_members(transfer)', 'party_rollback::impl::r.package', 'capture_remote_travel', 'native_write_blocked()', 'menu_loaded_group_scope(true)', 'bool remote_menu_carry()', 'bool seal_menu_host(', 'private_owner_retired()', 'remote_group->source_reader_current(', 'detached_remote_checkpoint(remote_group->source())', 'menu_host_route::Run::seal', 'std::move(remote_group)')
arrival=(a/'menu_host_route.hpp').read_text()
order(arrival,'group_current()const', 'remote_->current(transfer_,key())','static std::optional<Run> seal(','proof.source_scope', 'bool(remote)!=bool(detached)', 'out.image_disk()', 'out.remote_->seal_arrival(proof,transfer,*detached)', 'out.disk()', 'party_disk::Pinned pin', 'return proof_.image', 'bool loaded(', 'same_loaded(f)')
cap=(a/'remote_live_group_save.hpp').read_text()
order(cap,'bool seal_arrival(const Profile& target', 'attempted_||first_||!first_receipt_current()', 'current(owner_,transfer,retired)', 'proof.source_scope==owner_', 'proof.scope==destination', 'proof.nonce!=nonce', 'proof.transaction!=transaction', 'proof.world->party==destination', 'seal_closed_checkpoint(source_.world.profile,target', 'source_.original,merged_', 'current(owner_,transfer,retired)', 'arrival_current(target,transfer,key)', 'bool arrival_current(', 'std::includes(approved_', 'load_closed_checkpoint(source_.world.profile', 'load_closed_checkpoint(target', 'same_members(old.members,source_.original)', 'same_members(arrived.members,merged_)')
store=(r/'core/src/personal_profile_store.cpp').read_text()
order(store,'Store::seal_closed_checkpoint(const Profile& profile,const Profile& target_profile', 'checkpoint_key(target_profile,campaign,destination)', 'profile.manifest!=target_profile.manifest','canonical_members(target_profile,campaign,merged)','Guard lock','checkpoint_file(target_profile,campaign,destination)','same_set(*actual,base)','closed_members(root,campaign,approved,merged)','publish_group(final,target_profile','read_group(final,target_profile')
host=(a/'remote_checkpoint_host.hpp').read_text()
order(host,'source_current()const noexcept', 'host_live_package_proof()', 'new_admission_current()', 'host_source_admission_idle()', 'resume_tick()', 'bootstrap::compatible_world(actual->target,prior.target)', 'bootstrap::newer(actual->base,prior.base)')
resume=(a/'remote_guest_resume.hpp').read_text()
order(resume,'bool candidate(', 'offer.campaign==previous.campaign','compatible_world(offer.target,previous.target)', 'actual==world','offer.base==previous.base||bootstrap::newer')
# An absent supplemental first member is still one immutable row. Carry the
# same unspent historical trial (not a recreated first receipt) only through
# a complete actual stock source writer, exact new scene load, and destination
# common writer. Ensure an active/captured/changed member cannot use this lane.
first=(a/'pending_inventory_activation.hpp').read_text()
order(first,'class FirstEnrollment final','matches_unspent(', '!spent_&&!confirmed_&&(secondary_||authenticated_)', 'same_checkpoint(key_,key)', 'member_.expected_revision==member.expected_revision', 'member_.state==member.state')
carry=cap[cap.index('static bool forward_first('):cap.index('std::optional<pending_inventory::FirstEnrollment> take_first_receipt')]
order(carry,'bank.discard_older(before)', 'bank.matches_scope(source,before)','for(const auto& receipt:bank.slots_)','first_row(row)','receipt->matches_unspent(source,*row)','for(auto& receipt:bank.slots_)if(receipt)receipt->key_=destination','bank.key=destination;bank.load=after','bool first_receipt_current()', 'for(const auto& receipt:bank.slots_)','select_member(source_.original', 'select_member(merged_', '!first_row(old)||!first_row(next)', 'matches_unspent(source_.key,*old)','std::any_of(images_.begin()', 'Capture out(', 'out.first_receipt_current()', 'bool carry_first_receipt(', 'same_checkpoint(*sealed_key_,destination)', 'forward_first(source_.key,source_.world.stock_load','static bool carry_closed_first(', 'saved.verified_member(exact,destination', 'static bool carry_dormant_arrival_first(', 'route.verified_arrival_member(actual')
assert 'FirstEnrollment(' not in carry, 'travel/save must move the old proof, not mint a new one'
order(cap,'bool carry_arrival_first(', 'if(bank.empty())return true', 'arrival_current(target,transfer,actual.key)', 'first_receipt_current()', 'actual.reader.scene==source_.world.scene_birth', 'actual.reader.load!=source_.world.stock_load+1', 'forward_first(source_.key,source_.world.stock_load,actual.key,actual.reader.load,')
order(arrival,'bool loaded(', 'same_loaded(f)', '!group_current()', 'remote_->loaded_first(transfer_,f)', 'carry_dormant_arrival_first(*group_,f)', 'phase_=Phase::loaded')
closed=(a/'menu_host_loaded_group.hpp').read_text()
order(closed,'bool seal(', 'store.copy_closed_checkpoint', 'store.load_closed_checkpoint', 'pending_inventory::same_members(actual.members,members_)','sealed_=destination','verified_member(', 'same(source_,fresh)', 'same_checkpoint(*sealed_,destination)', 'select_member(members_,exact)')
order(closed,'verified_arrival_member(', 'actual.reader.scene==source_.reader.reader.scene', 'actual.reader.load!=source_.reader.reader.load+1', 'current(source_.transfer,actual.key)', 'select_member(members_,exact)')
order(rb,'bool publish_local()', 'dropin_local::publish', 'carry_first_receipt(', 'menu_loaded_group_scope()', 'Capture::carry_closed_first(', 'r.package=*m')
assert 'if(fresh.receipt)return {}' not in rb, 'absent first enrollment cannot indefinitely block original travel'
print('REMOTE_ACTIVE_TRAVEL_SOURCE_OK actual exact native private Handoff capture, real stock route/writer, immutable same-campaign destination and fresh authenticated reconnect')

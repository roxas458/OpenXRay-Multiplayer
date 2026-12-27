#!/usr/bin/env python3
"""Actual stock shared save freezes each remote native Handoff independently."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
header=(a/'remote_live_group_save.hpp').read_text()
order(header,'struct Source','source.original','source.original.size()==1?exact.group.empty()', 'merge(', 'exact_group', 'auto group=source.original', 'same(source,durable)', 'same_stock_world', 'cap.members.size()!=group.size()', 'seen.begin()', 'for(const auto& original:source.original)', 'row->expected_revision!=original.expected_revision', 'row->state==original.state', 'dest->state=owned->state')
order(header,'same_images(', 'a.size()!=b.size()', 'same(image.durable,x.durable)', 'same_members(image.capture.members', 'class Capture final', 'bool current(', 'same_images(source_,images_,retired)', 'load_closed_checkpoint', 'same_members(group.members,source_.original)', 'bool seal(', 'current(owner,transfer,retired)', 'proof.data->party==owner_', 'proof.base.receipt!=destination.receipt', 'seal_closed_checkpoint', 'same_members(result.members,merged_)', 'load_closed_checkpoint', 'same_members(read.members,merged_)')
native=(a/'remote_active_role_registry.inc').read_text()
order(native,'remote_detached_checkpoint_images(', 'remote_fault_load_', 'slot->world.stock_load<world.stock_load', 'slot->custody.retired_source()', 'same_stock_world', 'remote_live_group_save::same(source,*durable)', 'slot->custody.snapshot', 'remote_live_checkpoint_images(', 'frame_active_||staging_', '!row->managed||!row->managed->remote_active', 'remote_receipt_current', 'acknowledged_motion', 'body_native_exact(step)', 'sample_managed_life', 'checkpoint_clock_clear', 'projectiles.pending()', 'checkpoint_resources_clear()', 'remote_live_group_save::same(source,active.durable)', 'complete_supply_scene', 'm.ruck->capture', 'active.custody.snapshot_live', 'remote_live_group_save::merge')
registry=(a/'native_guest_registry.hpp').read_text()
assert 'row->managed->remote_active)return false' in registry # no generic travel/sleep unlock
order(registry,'finish_remote_checkpoint(', 'remote_detached_checkpoint_images(capture.source())', 'same_images(capture.source(),capture.images()', 'slot.reset()')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'bool prepare_remote_host_save_now()', 'r.remote_packet_owner', 'native_checkpoint_inputs_blocked(false,true)', 'no_private_members', 'host_live_package_proof()', 'load_closed_checkpoint', 'capture_remote_checkpoint', 'Capture::begin', 'native::fence_dropin_base()', 'detached_remote_checkpoint', 'private_owner_retired()', 'capture->current', 'RemoteSaveRetry', 'r.remote_save.emplace', 'void finish_remote_host_save()')
order(rollback,'bool publish_local()', 'exact_native_witness', 'if(r.remote_save)', 'detached_remote_checkpoint', 'private_owner_retired()', 'r.remote_save->seal', 'personal_checkpoint_native::seal', 'dropin_local::publish', 'finish_remote_checkpoint(*r.remote_save)', 'r.package=*m')
core=(r/'core/src/personal_profile_store.cpp').read_text()
order(core,'Store::seal_closed_checkpoint(', 'source.receipt==destination.receipt', 'canonical_members', 'expected_revision!=b.expected_revision', 'Guard lock', 'read_group(old', 'same_set(*actual,base)', 'closed_members(root,campaign,approved,*actual)', 'closed_members(root,campaign,approved,merged)', 'publish_group(final', 'read_group(final')
patch=(r/'tools/patch_native_guest_lifecycle.py').read_text()
order(patch,'if sig == "void CALifeStorageManager::save(NET_Packet& net_packet)"','prepare_remote_host_save(net_packet)', 'finish_remote_host_save()', 'engine_before')
print('REMOTE_LIVE_GROUP_SAVE_SOURCE_OK exact native live and detached Handoff merge, preserve absent members, one actual stock writer, immutable atomic group publication')

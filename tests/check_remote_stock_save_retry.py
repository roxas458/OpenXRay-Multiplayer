#!/usr/bin/env python3
"""Original local stock manual/auto save, bounded defer, independent retry custody."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
name=(a/'stock_save_request.hpp').read_text()
order(name,'bool valid_slot','value.find_first_of','c<32','ascii.compare(0,6,"oxrmp_")','first=="con"','std::optional<Value> decode','bytes[n-2]','bytes[n-1]>1','std::find(bytes,bytes+n-2,0)','valid_slot(name)')
rb=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rb,'struct RemoteSaveRetry','remote_live_group_save::Images audited','remote_save_retry','struct DeferredStockSave','ReaderWorld history','deferred_stock_saves','host_context(bool live_read=false)','actual_packet=r.remote_packet_owner','(live_read||actual_packet)?')
order(rb,'retry_remote_host_save(', 'history.scene!=old.world.scene_birth', 'history.load!=old.world.stock_load', 'remote_save_retry.reset()', 'owner.epoch<old.world.epoch', 'prior.proof.base==prior.package.base', 'dropin_local::discover(transfer)', 'dropin_local::same(*latest,prior.package)', 'detail::load_image(transfer,prior.package)', 'load_closed_checkpoint', 'same_members(group.members,old.original)', 'current.world.epoch=owner.epoch', 'same_stock_world(image.world,current.world)', 'image.world=current.world', 'detached_remote_checkpoint(current)', 'private_owner_retired()', 'same_images(current,audited,*detached)', 'Capture::begin')
order(rb,'stock_local_actor_sender(', 'local->ID.value()==sender','story->owner==local', 'host.ID_to_entity(0)==story', 'queue_stock_save(', 'value.until<=now()', 'stock_save_replay==value.serial', 'deferred_stock_saves.size()>=4','begin_remote_stock_save(', 'stock_local_actor_sender(sender)', 'packet.r_tell()', 'stock_save_request::decode(packet.B.data+start,n)', 'history=native_reader_world()', 't+20000', 'if(stock_save_replay)', 'request=*prior', 'if(local_stock_save)', 'queue_stock_save(std::move(request))','LocalStockSave{&packet')
order(rb,'bool prepare_remote_host_save_now()', 'r.remote_packet_owner=true', 'native_checkpoint_inputs_blocked(false,true)', 'retry_remote_host_save(', 'if(remote_save_retry)return false', 'host_live_package_proof()', 'capture_remote_checkpoint', 'native::fence_dropin_base()', 'detached_remote_checkpoint', 'capture->current', 'remote_save_retry=RemoteSaveRetry', 'bool prepare_remote_host_save(NET_Packet& packet)', 'local_stock_save->packet!=&packet', 'prepare_remote_host_save_now()', 'consume_stock_save', 'queue_stock_save(local_stock_save->request)', 'void try_deferred_stock_save()', 'row.until', '!current_stock_request(row)', 'native_checkpoint_inputs_blocked(false,true)', 'row.next=t+500', 'M_SAVE_GAME', 'Level().Send(packet,net_flags(TRUE))', 'stock_save_feedback(value.slot.c_str())', 'MainMenu()->Screenshot')
order(rb,'packet_writer_marker()', 'r.remote_packet_owner', 'r.remote_save->late()', 'history.scene!=source.world.scene_birth', 'source.key.receipt', 'remote_packet_marked=true','bool publish_local()', 'r.remote_packet_owner&&!r.remote_packet_marked', 'r.remote_save->seal', 'dropin_local::publish','finish_remote_checkpoint(', 'r.package=*m', 'if(r.remote_save)remote_save_retry.reset()', 'void host_save_completed()', 'StockSaveFeedback{request.value.slot,request.history,published,request.serial}')
order(rb,'void local_lineage_new_game()', 'remote_save_retry.reset()', 'deferred_stock_saves.clear()','bool recovery_image(', 'remote_save_retry.reset()', 'deferred_stock_saves.clear()')
patch=(r/'tools/patch_checkpoints.py').read_text()
order(patch,'packet_writer_marker()', 'writeOXRMPChunk(oxrmp::party_rollback::packet_writer_chunk','begin_remote_stock_save(net_packet,sender.value())', 'end_remote_stock_save(packet)', 'alife().save(net_packet)', 'stock_save_feedback(S)', 'AddCustomStatic("game_saved"')
# The actual verified menu-host write uses a same-directory staging
# transaction, never the ordinary truncating stock writer branch. Early
# failure restores both native name buffers, even for update=true.
atomic=(a/'stock_save_file.hpp').read_text()
order(atomic,'target_stamp(const fs::path& target)', 'fs::symlink_status(target,ec)', 'fs::hard_link_count(target)!=1', 'bool sync_staged', 'FlushFileBuffers(file)', 'bool publish', 'header[1]!=7', 'target.extension()!=".scop"', 'valid_slot(target.stem().string())', 'io::safe_dir(dir)', 'before=target_stamp(target)', 'io::make_private_leaf(candidate)', 'std::ofstream out(payload', 'out.flush();out.close()', 'checkpoint_file::verify(payload', 'sync_staged(payload)', 'current=target_stamp(target)', '*current==*before', 'MoveFileExW(payload.c_str(),target.c_str()', 'MOVEFILE_REPLACE_EXISTING', 'checkpoint_file::verify(target')
order(patch,'VerifiedSaveNames', 'guarded&&!committed', 'xr_strcpy(name,old_name)', 'xr_strcpy(last,old_last)', 'oxrmp_names{m_save_name,g_last_saved_game,saveBackup,oxrmp_prior_last,verify}', 'else if (verify && oxrmp::party_rollback::menu_host_package_requested() && !oxrmp::dropin_local::opt_in())', 'stock_save_file::publish(std::filesystem::path(normalized)', 'FS.rescan_path(game_saves_path,false)', 'IWriter* writer = FS.w_open(temp)', 'if (published && verify)', 'party_rollback::saved_bytes', 'if (!published)', 'oxrmp_names.committed=true')
life=(r/'tools/patch_native_guest_lifecycle.py').read_text()
order(life,'if sig == "void CALifeStorageManager::save(NET_Packet& net_packet)"','prepare_remote_host_save(net_packet)', 'finish_remote_host_save()', 'engine_before')
runtime=(a/'runtime_impl.hpp').read_text()
order(runtime,'remote_join_menu::host_transfer().visit_native_owner(', 'remote_pending::native_owner().update(', 'return owned;', 'try_deferred_stock_save()', 'try_remote_late_enrollment()')
# Stage-specific diagnostic at original server packet, empty/live custody
# handoff, first writer and exact common publication. Rate-limit repeated
# owner-frame waiting logs; never manufacture local success feedback.
for evidence in ('report_save_gate("packet/local actor sender")','report_save_gate("prepare/native custody")',
                 'report_save_gate("first/actor identity or owner")','report_save_gate("complete/owner or image")',
                 'report_save_gate("serialize/source facts")','report_save_gate("serialize/world witness")',
                 'OXRMP shared checkpoint gate: %s'):
    assert evidence in rb,evidence
assert 'if(!stage||!menu_host_package_requested()' in rb
print('REMOTE_STOCK_SAVE_RETRY_SOURCE_OK actual local sender and stock request, verified deferred UI, exact detached custody retry, distinct immutable packet writer edition')

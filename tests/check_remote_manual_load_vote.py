#!/usr/bin/env python3
"""Local stock load is gated before any inverse, not controlled by remote path."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
header=(a/'remote_manual_load.hpp').read_text()
order(header,'select_saved_image','inspect_selected(transfer,live,stock)','!lookup.absent&&!lookup.receipt','if(lookup.receipt)','campaign_target(live.target,lookup.receipt->package.base)','return SelectedImage','CacheUseLock lock(transfer,false)','directory_iterator','dropin_local::max_cache_entries','owned_stem','++labels>dropin_local::max_exports','!remote_native_load_vote::campaign_target(live.target,m->base)','candidate->bytes!=stock','class Target final','static std::optional<Target> select','selected.parent_path()!=stock_root','single_cache_file(selected)','checkpoint_size::valid_image','select_saved_image(live,transfer,std::move(*stock))','load_closed_checkpoint','exact_group','out.current(true)')
order(header,'bool current(bool disk=false)','equal_bytes(stock_,image_->bytes)','remote_member_auth::members','load_closed_checkpoint','same_members(saved.members,group_)','class Run final','Phase::voting','deadline_(now+30000)','bool queue','target_.current(true)','Phase::queued','bool authorize','ticket!=ticket_','target_.current(true)','Phase::authorized','bool server_expected','bool server_accepted','bool dispatched','bool client_expected','bool depart','bool retire','bool birth','bool input','!pin','std::memcmp','Phase::reader','bool read_complete','image!=target_.image()','target_.matches(loaded)','follows_stock_restore(read_before_,loaded.reader,crosses())','loaded.reader.scene!=new_scene_','Phase::loaded','bool returned','bool writer_owner','prepare_writer','enter_writer')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'bool manual_remote_load_requested','manual_remote_load_server_blocked()','Target::select','remote_manual.emplace','begin_remote_load_vote','cancel_remote_manual','bool authorize_remote_manual_event','if(tagged(event))','remote_vote_event(event)','same_source','capture_remote_checkpoint(live)','authorize(local_slot,event,now())','consume_remote_load_vote','return true; // existing exact native inverse','bool manual_remote_cross_event','authorize_remote_manual_event(slot,event,true)','dispatch_options','packet.w_begin(M_LOAD_GAME)','Level().Send','remote_manual->dispatched','bool manual_remote_load_event','authorize_remote_manual_event(local_slot,event,false)','bool manual_remote_load_native_allowed','observer_recovery.requires_pinned()','impl::r.authorized&&impl::r.ticket')
order(rollback,'void remote_manual_tick','remote_load_vote_progress','RemoteLoadVote::declined','RemoteLoadVote::cancelled','cancel_remote_manual','RemoteLoadVote::unanimous','remote_manual->queue(t)','Engine.Event.Defer','Phase::loaded','private_owner_retired()','prepare_writer','host_save_started()','oxrmp_checkpoint','Phase::entered','host_save_completed')
order(rollback,'party_disk::Pinned loading(','remote_manual&&remote_manual->pinned()','remote_manual->loading(slot,native_reader_world(),now())','observer_recovery.loading(slot)','bool recovery_image','remote_manual->input(slot,bytes,n,tagged,native_reader_world(),now())','private_route_native::load_input','void loaded(','remote_manual->read_complete','native::ordinary_load_verified()')
patch=(r/'tools/patch_checkpoints.py').read_text();life=(r/'tools/patch_native_guest_lifecycle.py').read_text()
order(patch,'manual_remote_load_requested(saved_game)','manual_cross_load_requested(saved_game)','net_packet.w_begin(M_LOAD_GAME)')
order(patch,'recovery_image(save_name,stream->begin()','host_pinned_load_input_ok()','unload();','reload(m_section)')
order(life,'manual_remote_cross_event(reinterpret_cast<const char*>(P1),P2)','manual_remote_load_event(reinterpret_cast<const char*>(P1),P2)','engine_before')
bridge=(a/'bridge.cpp').read_text()
order(bridge,'begin_remote_load_vote(', 'remote_checkpoint_listener_current','begin_checkpoint_native_load_vote(target,ticket,pin)', 'remote_load_vote_progress(', 'checkpoint_native_load_vote_state(ticket)', 'vote->target==target', 'vote->accepted==vote->required', 'consume_remote_load_vote(', 'RemoteLoadVote::unanimous','commit_checkpoint_native_load_vote(ticket)')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text()
order(scene,'persistent_.remote_acknowledged','checkpoint_native_load_vote_view(*own)','Choice::pending','answer_checkpoint_native_load_vote','vote_sent_=', 'void keyboard(','SDL_SCANCODE_F6||key==SDL_SCANCODE_F7','motion_accepted_','persistent_.motion_receipt()','load_vote_->ticket!=vote_sent_','load_vote_intent_=','COMMON LOAD: F6 agree / F7 refuse')
# Vote prompt must not be hidden by the later journal integration.
assert 'if(((load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))&&journal_.visible())' in scene
assert 'if(observer_journal_display::open_key(key)&&load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)return true;' in scene
assert 'const float hud_top=minimap_drawn?float(Device.dwHeight)*.32f+8.f:25.f;' in scene
assert 'if(load_vote_||sleep_vote_)journal_top=hud_top+(load_vote_&&sleep_vote_?175.f:155.f);' in scene
assert 'hud_top+(load_vote_?150.f:130.f)' in scene
print('REMOTE_MANUAL_LOAD_VOTE_SOURCE_OK exact local prior stock/group pin, vote-only current native authority, original load inverse and verified reader/writer, separate automatic death rollback')

# Cross-map request must use the exact same local stock server/receiver, not
# stock QuickLoad or a fabricated new game, and retain only value custody.
order(header,'bool depart','server!=server_target_','transition_sealed_=true','bool retire','scene!=read_before_.scene','Phase::retired','bool birth','read_before_.scene==UINT64_MAX','scene!=read_before_.scene+1','Phase::destination','party_disk::Pinned loading','actual.scene==new_scene_','actual.load==read_before_.load','target_.current()','bool input','std::memcmp','Phase::reader','bool read_complete','target_.matches(loaded)','Phase::returning','bool returned','scene!=new_scene_','Phase::loaded','bool writer_owner','owner.epoch>owner_.epoch','loaded.reader==read_complete_')
order(rollback,'bool manual_remote_load_stock_allowed','server_expected','psNET_direct_connect','local->flags.bLocal','local->ID.value()==sender','same_source','bool manual_remote_load_client_expected','same_source','client_expected','bool manual_remote_load_cross_departing','same_source','remote_load_vote_progress','RemoteLoadVote::unanimous','native_checkpoint_inputs_blocked(false,true)','remote_manual->depart','native::ordinary_load_begin()','private_owner_retired()','return true; // next call is the original MakeReconnect')
order(rollback,'void manual_cross_load_accepted','manual_remote_load_stock_allowed(slot,sender)','server_accepted','void manual_cross_scene_birth','remote_manual->birth','void manual_cross_scene_teardown','remote_manual->retire','void manual_cross_load_returned','remote_manual->returned')
assert 'if(!remote_manual||!remote_manual->carry_reset())cancel_remote_manual()' in rollback
order(patch,'manual_remote_load_stock_allowed(game_name.c_str(),sender.value())','alife().load_game(game_name.c_str(), true)','manual_cross_load_accepted(game_name.c_str(),sender.value())')
order(patch,'P->r_stringZ_s(saved_name)','manual_remote_load_client_expected(saved_name)','manual_remote_load_cross_departing(saved_name,wrapper.level_name(),m_caServerOptions.c_str())','MakeReconnect();')
assert 'OXRMP common checkpoint load not verified; no new-game fallback' in patch
order(rollback,'struct CancelledCrossReply','restore_remote_cross_options()noexcept','pending_reply(history)','cancelled_cross_reply=CancelledCrossReply','void manual_cross_load_accepted')
order(patch,'manual_remote_load_ignore_cancelled_reply(saved_name)','manual_remote_load_client_expected(saved_name)')

# A genuine unspent supplemental first trial is preserved only through
# an actual verified voted native reader and the exact previous/selected
# immutable closed groups. A restored imitation cannot mint another trial.
first=(a/'remote_live_group_save.hpp').read_text()
carry=first[first.index('static bool carry_rollback_first('):first.index('std::optional<pending_inventory::FirstEnrollment> take_first_receipt')]
order(carry,'bank.discard_older(before.load)','if(bank.empty())return true','actual.reader.load!=before.load+1','bank.matches_scope(old,before.load)','dropin_local::valid(source)','dropin_local::valid(target)','source.campaign!=target.campaign','compatible_world(source.target,target.target)','actual.campaign!=target.campaign','same_checkpoint(actual.key,next)','dropin_local::marker(transfer)!=target.campaign','prior_approved=remote_member_auth::members','approved=remote_member_auth::members','*prior_approved!=*approved','load_closed_checkpoint(source.target','load_closed_checkpoint(target.target','prior.status!=personal::Status::restored','restored.status!=personal::Status::restored','forward_first(old,before.load,next,actual.reader.load','select_member(prior.members,member)','select_member(restored.members,member)','first_row(original)','first_row(chosen)','original->expected_revision!=chosen->expected_revision','original->state==chosen->state','return chosen; // forward_first checks every exact unspent proof')
assert 'FirstEnrollment(' not in carry
order(rollback,'void loaded(', 'remote_manual&&remote_manual->pinned()', 'remote_manual->read_complete(slot,bytes,*actual,now())','Capture::carry_rollback_first(remote_manual->source(),remote_manual->target().package()', 'remote_manual->target().transfer(),remote_manual->prior_reader(),*actual','native::ordinary_load_verified()', 'remote_manual->fail();private_loaded.clear();r.managed_frozen=true')

# Historical original local saves must remain selectable after the bounded
# disposable transfer pair has been evicted. Only an actual complete native
# writer + exact closed group creates a private immutable SHA-256 receipt.
# Neither an incoming basename/path nor a bare checksum creates authority.
archive=(a/'remote_common_archive.hpp').read_text()
order(archive,'struct Receipt','Digest image,group','std::string name(', 'checkpoint_digest::valid(digest)','out+=".receipt"','Bytes encode(', 'format::encode(r.package)','std::optional<Receipt> decode(', 'encode(result)==bytes','bool same_group_key(', 'x.campaign==y.campaign','x.base.level==y.base.level','x.base.receipt==y.base.receipt','bool same_image(', 'same_group_key(a.package,b.package)','std::optional<fs::path> directory(', 'seeded(transfer)', 'private_directory(transfer,true)', 'private_directory(transfer.parent_path(),true)','common-save-receipts-v1','make_private_directory(root)','private_directory(root,true)','std::optional<Receipt> read(', 'single_cache_file(file)','decode(*bytes)','r->image!=digest','marker(transfer)!=r->package.campaign')
order(archive,'bool exact_writer(', 'proof.base==package.base','proof.campaign!=package.campaign','proof.data->object_digest','proof.data->party==save_world_witness::Scope{package.world,package.base.epoch,package.base.level,0,{1}}', 'image->receipt!=package.base.receipt','fingerprint(image->bytes.data()', 'bool remember(', 'exact_writer(package,image,proof)', 'remote_member_auth::members(remote_member_auth::Role::host','load_closed_checkpoint','pending_inventory::exact_group','checkpoint_digest::sha256(image->bytes.data()', 'group_digest(package,group.members)', 'directory(transfer,true)','PublishLock lock(*root)','if(fs::exists(fs::symlink_status(*root/leaf)))','same_image(*old,wanted)','receipt_limit','write_receipt(*root,leaf,data,lock)', 'read(transfer,wanted.image)','same_image(*committed,wanted)','Lookup inspect_digest(', 'read(transfer,digest)','Lookup inspect_selected(', 'checkpoint_size::valid_image(stock.size())', 'sha256(stock.data(),stock.size())','inspect_digest(transfer,digest)','m.campaign!=live.campaign', 'm.world==live.world', 'compatible_world(m.target,live.target)', 'stock.size()!=m.base.byte_count', 'fingerprint(stock.data(),stock.size())!=m.base.receipt','r.receipt->image!=digest')
assert 'fs::remove(' not in archive and 'remove_verified_cache' not in archive and 'io::write(*root,leaf,data,true)' not in archive
order(header,'remote_common_archive::inspect_selected(transfer,live,stock)','campaign_target(live.target,lookup.receipt->package.base)','pinned->bytes=std::move(stock)','return SelectedImage','candidate->bytes!=stock','if(!exact||!image)return {};','static std::optional<Target> select','select_saved_image','load_closed_checkpoint','exact_group','remote_common_archive::matches_group(*chosen->archive,group.members)','out.current(true)')
order(rollback,'bool publish_local()', 'r.remote_save->seal', 'personal_checkpoint_native::seal','dropin_local::publish','finish_remote_checkpoint','r.package=*m','closed_group&&!remote_common_archive::remember(dir,*m,image,*r.proof)')
first=(a/'remote_first_enrollment_registry.inc').read_text()
order(first,'pending_inventory::prepare','pending_inventory::exact_group','host_live_package_proof()','first_bank.remember_cohort','plan.origin=remote_native_owner_startup::Origin::returning_checkpoint','load_image(directory,package)','remote_common_archive::remember(directory,package,origin_image,sealed_host->proof)')
assert 'remote_common_archive.hpp' in (r/'tools/patch_openxray.py').read_text()
assert 'stock_save_request::valid_slot(slot)||(slot.size()<=95&&checkpoint_file::valid_slot' in header
assert 'name.size()>stock_save_request::max_basename' in (a/'pending_inventory_startup.hpp').read_text()

# An already enrolled campaign cannot use the ordinary solo Load fallback
# just because its last guest disconnected. The sole host uses the SAME
# verified local target and one-use native reader, but not a synthetic vote.
net=(r/'net/src/checkpoint_native_load_vote_endpoint.inc').read_text()
empty=net[net.index('bool Endpoint::checkpoint_native_no_guests()'):net.index('std::optional<remote_native_load_vote::State> Endpoint::checkpoint_native_load_vote_view') ]
order(empty,'!p_->server','!is_ready()','p_->checkpoint_only','!p_->members.empty()','!p_->probes.empty()','!p_->checkpoint_peers.empty()','p_->checkpoint_load_vote->ballot.blocked()','checkpoint_load_vote_controls_clear','ENET_PEER_STATE_DISCONNECTED','disconnected(p_->host)','checkpoint_attached_current()','checkpoint_source_current()','disconnected(p_->checkpoint_listener)')
order(rollback,'bool sole_remote_manual_current()','menu_host_marked()','!native_guest_host_runtime::remote_manual_load_required()','private_owner_retired()','native::remote_load_no_guests()','bool manual_remote_load_server_blocked()','menu_host_marked()','host_package_directory()','!menu_host_route::no_private_members(transfer)','bool manual_remote_load_requested','const bool sole_host=','sole_remote_manual_current()','Target::select','remote_manual.emplace','if(sole_host)','remote_manual->queue(now())','Engine.Event.Defer','begin_remote_load_vote')
order(rollback,'bool authorize_remote_manual_event','same_source','capture_remote_checkpoint(live)','authorize(local_slot,event,now())','remote_manual->sole_host()? !sole_remote_manual_current()','consume_remote_load_vote')
order(rollback,'bool manual_remote_load_stock_allowed','remote_manual->sole_host()','sole_remote_manual_current()','bool manual_remote_load_client_expected','remote_manual->sole_host()','sole_remote_manual_current()','bool manual_remote_load_cross_departing','same_source','remote_manual->sole_host()? !sole_remote_manual_current()','remote_load_vote_progress','RemoteLoadVote::unanimous')
order(rollback,'void remote_manual_tick','Phase::queued||remote_manual->phase()==Phase::dispatched','remote_manual->sole_host()','sole_remote_manual_current()','cancel_remote_manual()')
assert 'bool sole_host()const noexcept{return sole_host_;}' in header
order(bridge,'bool remote_load_no_guests()','is_host()','shared_campaign()','host_load==LoadStage::idle','checkpoint_native_no_guests()','bool begin_remote_load_vote')
assert 'if(remote_manual&&!remote_manual->sole_host())native::cancel_remote_load_vote' in rollback
assert 'CHECK(primary.checkpoint_native_no_guests())' in (r/'tests/checkpoint_transfer_enet.cpp').read_text()
assert 'no_guest_listener.checkpoint_native_no_guests()' in (r/'tests/checkpoint_transfer_enet.cpp').read_text()
print('REMOTE_SOLE_HOST_LOAD_SOURCE_OK actual empty native owner and transport, selected historical group retained, no zero-member transport ballot')

# The publisher retains bounded, interrupted write stages as files/directories
# in its transfer root; they are not editions. Test the shared *directory*
# budget separately from how many full labels we allow the selector to read.
import re
package=(a/'dropin_local_package.hpp').read_text()
assert 'if(++scanned>max_cache_entries)' in package
entry_limit=int(re.search(r'max_cache_entries\s*=\s*(\d+)',package)[1])
edition_limit=int(re.search(r'max_exports\s*=\s*(\d+)',package)[1])
# 24 retained exports, 23 retirement markers, 2 abandoned stages per
# edition, candidate pointer and campaign/lineage. No quota violation.
entries=2*edition_limit+(edition_limit-1)+2*edition_limit+3
assert edition_limit==24 and entries==122 and entries<=entry_limit<=1024
order(header,'remote_common_archive::inspect_selected','if(lookup.receipt)','return SelectedImage','++visited>dropin_local::max_cache_entries','extension()!=".baseline"',
      'owned_stem','++labels>dropin_local::max_exports','io::read(item.path()',
      'candidate->bytes!=stock','if(!exact||!image)return {};')

# Terminal approval must not repeatedly rescan a changed multi-MB local
# save each host frame until the original 30s ballot expires.
order(rollback,'void remote_manual_tick','if(vote==native::RemoteLoadVote::unanimous)',
      'if(!remote_manual->queue(t))','cancel_remote_manual();','return;',
      'Engine.Event.Defer("Game:QuickLoad"')

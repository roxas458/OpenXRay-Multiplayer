#!/usr/bin/env python3
"""Local stock load is gated before any inverse, not controlled by remote path."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
header=(a/'remote_manual_load.hpp').read_text()
order(header,'class Target final','static std::optional<Target> select','selected.parent_path()!=stock_root','single_cache_file(selected)','checkpoint_size::valid_image','CacheUseLock lock(transfer,false)','directory_iterator','max_exports*4','owned_stem','!remote_native_load_vote::campaign_target(live.target,m->base)','candidate->bytes!=*stock','load_closed_checkpoint','exact_group','out.current(true)')
order(header,'bool current(bool disk=false)','equal_bytes(stock_,image_->bytes)','remote_member_auth::members','load_closed_checkpoint','same_members(saved.members,group_)','class Run final','Phase::voting','deadline_(now+30000)','bool queue','target_.current(true)','Phase::queued','bool authorize','ticket!=ticket_','target_.current(true)','Phase::authorized','bool server_expected','bool server_accepted','bool dispatched','bool client_expected','bool depart','bool retire','bool birth','bool input','!pin','std::memcmp','Phase::reader','bool read_complete','image!=target_.image()','target_.matches(loaded)','loaded.reader.scene!=(crosses()?new_scene_:read_before_.scene)','loaded.reader.load<=read_before_.load','Phase::loaded','bool returned','bool writer_owner','prepare_writer','enter_writer')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'bool manual_remote_load_requested','manual_remote_load_server_blocked()','Target::select','remote_manual.emplace','begin_remote_load_vote','cancel_remote_manual','bool authorize_remote_manual_event','if(tagged(event))','remote_vote_event(event)','same_source','capture_remote_checkpoint(live)','authorize(local_slot,event,now())','consume_remote_load_vote','return true; // existing exact native inverse','bool manual_remote_cross_event','authorize_remote_manual_event(slot,event,true)','dispatch_options','packet.w_begin(M_LOAD_GAME)','Level().Send','remote_manual->dispatched','bool manual_remote_load_event','authorize_remote_manual_event(local_slot,event,false)','bool manual_remote_load_native_allowed','observer_recovery.requires_pinned()','impl::r.authorized&&impl::r.ticket')
order(rollback,'void remote_manual_tick','remote_load_vote_progress','RemoteLoadVote::declined','RemoteLoadVote::cancelled','cancel_remote_manual','RemoteLoadVote::unanimous','remote_manual->queue(t)','Engine.Event.Defer','Phase::loaded','private_owner_retired()','prepare_writer','host_save_started()','oxrmp_checkpoint','Phase::entered','host_save_completed')
order(rollback,'party_disk::Pinned loading(','remote_manual&&remote_manual->pinned()','remote_manual->loading(slot,native_reader_world(),now())','observer_recovery.loading(slot)','bool recovery_image','remote_manual->input(slot,bytes,n,tagged,native_reader_world(),now())','private_route_native::load_input','void loaded(','remote_manual->read_complete','native::ordinary_load_verified()')
patch=(r/'tools/patch_checkpoints.py').read_text();life=(r/'tools/patch_native_guest_lifecycle.py').read_text()
order(patch,'manual_remote_load_requested(saved_game)','manual_cross_load_requested(saved_game)','net_packet.w_begin(M_LOAD_GAME)')
order(patch,'recovery_image(save_name,stream->begin()','manual_remote_load_input_ok()','unload();','reload(m_section)')
order(life,'manual_remote_cross_event(reinterpret_cast<const char*>(P1),P2)','manual_remote_load_event(reinterpret_cast<const char*>(P1),P2)','engine_before')
bridge=(a/'bridge.cpp').read_text()
order(bridge,'begin_remote_load_vote(', 'remote_checkpoint_listener_current','begin_checkpoint_native_load_vote(target,ticket,pin)', 'remote_load_vote_progress(', 'checkpoint_native_load_vote_state(ticket)', 'vote->target==target', 'vote->accepted==vote->required', 'consume_remote_load_vote(', 'RemoteLoadVote::unanimous','commit_checkpoint_native_load_vote(ticket)')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text()
order(scene,'persistent_.remote_acknowledged','checkpoint_native_load_vote_view(*own)','Choice::pending','answer_checkpoint_native_load_vote','vote_sent_=', 'void keyboard(','SDL_SCANCODE_F6||key==SDL_SCANCODE_F7','motion_accepted_','persistent_.motion_receipt()','load_vote_->ticket!=vote_sent_','load_vote_intent_=','COMMON LOAD: F6 agree / F7 refuse')
# Vote prompt must not be hidden by the later journal integration.
assert 'if(((load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))&&journal_.visible())' in scene
assert 'if(key==SDL_SCANCODE_J&&load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)return true;' in scene
assert 'if(load_vote_||sleep_vote_)journal_top=load_vote_&&sleep_vote_?200.f:180.f;' in scene
print('REMOTE_MANUAL_LOAD_VOTE_SOURCE_OK exact local prior stock/group pin, vote-only current native authority, original load inverse and verified reader/writer, separate automatic death rollback')

# Cross-map request must use the exact same local stock server/receiver, not
# stock QuickLoad or a fabricated new game, and retain only value custody.
order(header,'bool depart','server!=server_target_','transition_sealed_=true','bool retire','scene!=read_before_.scene','Phase::retired','bool birth','scene<=read_before_.scene','Phase::destination','party_disk::Pinned loading','actual.scene==new_scene_','actual.load==read_before_.load','target_.current()','bool input','std::memcmp','Phase::reader','bool read_complete','target_.matches(loaded)','Phase::returning','bool returned','scene!=new_scene_','Phase::loaded','bool writer_owner','owner.epoch>owner_.epoch','loaded.reader==read_complete_')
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
order(carry,'bank.discard_older(before.load)','if(!bank.receipt)return true','actual.reader.load!=before.load+1','bank.load!=before.load','same_checkpoint(bank.key,old)','dropin_local::valid(source)','dropin_local::valid(target)','source.campaign!=target.campaign','compatible_world(source.target,target.target)','actual.campaign!=target.campaign','same_checkpoint(actual.key,next)','dropin_local::marker(transfer)!=target.campaign','prior_approved=remote_member_auth::members','approved=remote_member_auth::members','*prior_approved!=*approved','load_closed_checkpoint(source.target','load_closed_checkpoint(target.target','prior.status!=personal::Status::restored','restored.status!=personal::Status::restored','select_member(prior.members,bank.receipt->binding())','select_member(restored.members,bank.receipt->binding())','first_row(original)','first_row(chosen)','original->expected_revision!=chosen->expected_revision','original->state==chosen->state','matches_unspent(old,*original)','forward_first(old,before.load,next,actual.reader.load,chosen)')
assert 'FirstEnrollment(' not in carry
order(rollback,'void loaded(', 'remote_manual&&remote_manual->pinned()', 'remote_manual->read_complete(slot,bytes,*actual,now())','Capture::carry_rollback_first(remote_manual->source(),remote_manual->target().package()', 'remote_manual->target().transfer(),remote_manual->prior_reader(),*actual','native::ordinary_load_verified()', 'remote_manual->fail();private_loaded.clear();r.managed_frozen=true')

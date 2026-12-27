#!/usr/bin/env python3
"""Local stock load is gated before any inverse, not controlled by remote path."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
header=(a/'remote_manual_load.hpp').read_text()
order(header,'class Target final','static std::optional<Target> select','selected.parent_path()!=stock_root','single_cache_file(selected)','checkpoint_size::valid_image','CacheUseLock lock(transfer,false)','directory_iterator','max_exports*4','owned_stem','m->base.level!=live.base.level','candidate->bytes!=*stock','load_closed_checkpoint','exact_group','out.current(true)')
order(header,'bool current(bool disk=false)','equal_bytes(stock_,image_->bytes)','remote_member_auth::members','load_closed_checkpoint','same_members(saved.members,group_)','class Run final','Phase::voting','deadline_(now+30000)','bool queue','target_.current(true)','Phase::queued','bool authorize','ticket!=ticket_','target_.current(true)','Phase::authorized','bool input','!pin','std::memcmp','Phase::reader','bool read_complete','image!=target_.image()','target_.matches(loaded)','loaded.reader.scene!=read_before_.scene','loaded.reader.load<=read_before_.load','Phase::loaded','prepare_writer','enter_writer')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'bool manual_remote_load_requested','manual_remote_load_server_blocked()','Target::select','remote_manual.emplace','begin_remote_load_vote','cancel_remote_manual','bool manual_remote_load_event','if(tagged(event))','remote_vote_event(event)','same_source','capture_remote_checkpoint(live)','authorize(local_slot,event,now())','consume_remote_load_vote','return true; // existing exact native inverse','bool manual_remote_load_native_allowed','observer_recovery.requires_pinned()','impl::r.authorized&&impl::r.ticket')
order(rollback,'void remote_manual_tick','remote_load_vote_progress','RemoteLoadVote::declined','RemoteLoadVote::cancelled','cancel_remote_manual','RemoteLoadVote::unanimous','remote_manual->queue(t)','Engine.Event.Defer','Phase::loaded','private_owner_retired()','prepare_writer','host_save_started()','oxrmp_checkpoint','Phase::entered','host_save_completed')
order(rollback,'party_disk::Pinned loading(','remote_manual&&remote_manual->pinned()','remote_manual->loading(slot)','observer_recovery.loading(slot)','bool recovery_image','remote_manual->input(slot,bytes,n,tagged)','private_route_native::load_input','void loaded(','remote_manual->read_complete','native::ordinary_load_verified()')
patch=(r/'tools/patch_checkpoints.py').read_text();life=(r/'tools/patch_native_guest_lifecycle.py').read_text()
order(patch,'manual_remote_load_requested(saved_game)','manual_cross_load_requested(saved_game)','net_packet.w_begin(M_LOAD_GAME)')
order(patch,'recovery_image(save_name,stream->begin()','manual_remote_load_input_ok()','unload();','reload(m_section)')
order(life,'manual_remote_load_event(reinterpret_cast<const char*>(P1),P2)','engine_before')
bridge=(a/'bridge.cpp').read_text()
order(bridge,'begin_remote_load_vote(', 'remote_checkpoint_listener_current','begin_checkpoint_native_load_vote(target,ticket,pin)', 'remote_load_vote_progress(', 'checkpoint_native_load_vote_state(ticket)', 'vote->target==target', 'vote->accepted==vote->required', 'consume_remote_load_vote(', 'RemoteLoadVote::unanimous','commit_checkpoint_native_load_vote(ticket)')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text()
order(scene,'persistent_.remote_acknowledged','checkpoint_native_load_vote_view(*own)','Choice::pending','answer_checkpoint_native_load_vote','vote_sent_=', 'void keyboard(','SDL_SCANCODE_F6||key==SDL_SCANCODE_F7','motion_accepted_','persistent_.motion_receipt()','load_vote_->ticket!=vote_sent_','load_vote_intent_=','COMMON LOAD: F6 agree / F7 refuse')
# Vote prompt must not be hidden by the later journal integration.
assert 'if(((load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))&&journal_.visible())' in scene
assert 'if(key==SDL_SCANCODE_J&&load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)return true;' in scene
assert 'if(load_vote_||sleep_vote_)journal_top=load_vote_&&sleep_vote_?200.f:180.f;' in scene
print('REMOTE_MANUAL_LOAD_VOTE_SOURCE_OK exact local prior stock/group pin, vote-only current native authority, original load inverse and verified reader/writer, separate automatic death rollback')

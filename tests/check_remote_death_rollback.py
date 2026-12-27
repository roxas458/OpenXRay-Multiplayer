#!/usr/bin/env python3
"""Actual native remote party death reuses one-use verified common stock recovery, no vote."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
g=(a/'host_only_rollback.hpp').read_text()
order(g,'struct Candidate','bool authenticated_remote=false', 'local_checkpoint(', 'c.authenticated_remote?','checkpoint_file::verify(file,h','if(c.authenticated_remote)', 'remote_member_auth::members', 'store.load_closed_checkpoint', 'exact_group(group,roster,true)', 'group.members.front()', 'std::move(group.members)')
order(g,'bool confirm_managed(', 'edge.spent_', 'edge.base_==armed_', 'enrolled(edge.campaign_', 'auto saved=std::move(*armed_)', 'local_checkpoint(saved.candidate,&party)', 'same_members(saved.party,party)', 'confirmed_=ConfirmedDeath')
order(g,'std::optional<Notice> observe(', 'if(!positive_)return', 'auto saved=std::move(armed_)', 'local_checkpoint(c,&party)', 'c.authenticated_remote||std::any_of', 'confirmed_=ConfirmedDeath')
recovery=(a/'host_only_recovery.hpp').read_text()
order(recovery,'struct Context', 'authenticated_remote=false', 'class Resume', 'authenticated_remote()', 'live.authenticated_remote!=source_.authenticated_remote','class Recovery', 'live.authenticated_remote==c.authenticated_remote','bool group_exact()', 'local_checkpoint(', 'bool exact_dead(', 'native_source(', 'group_exact()', 'std::optional<Command> prepare(', 'exact_dead(', 'checkpoint_file::publish', 'bool authorize(', 'exact_dead(', 'Phase::authorized', 'bool input(', 'std::memcmp', 'bool stock_loaded(', 'exact_stock(facts)', 'bool event_ended(', 'bool finish(', 'after_scope(', 'group_exact()', 'Resume(')
rb=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rb,'remote_death_source;', 'remote_arm_attempted', 'void fence_local(', 'remote_death_source.reset()', 'observer_owner(bool closed=false,bool authenticated_remote=false)', 'menu_host_package_requested()&&!dropin_local::opt_in()', 'observer_context(bool closed=false,bool authenticated_remote=false)', 'authenticated_remote?host_package_directory()', 'recovery_context(bool closed=false)', 'observer_recovery.authenticated_remote()', 'bool arm_remote_death()', 'dropin_local::same(*r.package,r.remote_death_source->package)', 'observer_owner(false,true)', 'remote_arm_attempted=true', 'r.observer_checkpoint.arm')
order(rb,'bool publish_local()', 'dropin_local::publish', 'r.package=*m', 'if(exact_native_witness&&remote_death_mode())', 'Candidate{*m,*r.proof,image,dir,true,true}', 'if(closed_group)(void)arm_remote_death()', 'void host_save_completed()', 'if(remote_death_mode()){r.incoming.reset();return;}', 'r.host.seal')
order(rb,'void managed_presence(', 'life.observed_positive()', 'link.alive()', 'arm_remote_death()', 'r.observer_checkpoint.present', 'void managed_death(', 'edge.belongs(', 'r.managed_revoke=r.managed_frozen=true', 'observer_context(false,remote_death_mode())','confirm_managed(', 'observer_recovery.offer(')
order(rb,'bool host_recovery_key()', 'recovery_context()', 'observer_recovery.prepare(', 'Engine.Event.Defer("Game:QuickLoad"', 'bool authorize(', 'recovery_context()', 'observer_recovery.authorize(', 'native::ordinary_load_begin()', 'bool recovery_image(', 'observer_recovery.input(', 'void loaded(', 'observer_recovery.stock_loaded(', 'native::ordinary_load_verified()')
tick=rb[rb.index('void tick(){'):]
order(tick,'if(r.managed_revoke)', 'if(r.managed_schedule)cancel_remote_manual()', 'fence_local()', 'observer_recovery.awaiting_live()', 'recovery_context(true)', 'private_owner_retired()&&observer_recovery.finish', 'take_resume()', 'native::ordinary_load_actor(true)', 'if(r.managed_schedule)', 'retire_for_recovery()', 'observer_recovery.automatic()', 'host_recovery_key()', 'observer_owner(false,remote_death_mode())', 'observer_checkpoint.observe', 'take_death()', 'cancel_remote_manual()', 'observer_recovery.offer', 'r.managed_frozen=r.managed_schedule=true')
manual=rb[rb.index('bool authorize_remote_manual_event('):rb.index('void manual_load_requested(')]
order(manual,'if(tagged(event))return !remote_vote_event(event)', 'native::consume_remote_load_vote', 'manual_remote_load_native_allowed()', 'observer_recovery.requires_pinned()')
assert 'consume_remote_load_vote' not in tick
order(rb,'void rejoin_export(', 'r.rejoin&&r.rejoin->authenticated_remote()', 'host_loaded_checkpoint()', 'private_owner_retired()', 'r.rejoin->prepare', 'host_save_started()', 'host_save_completed()')
native=(a/'native_guest_managed_frame.inc').read_text()
order(native,'bool sample_managed_life(', 'endpoint_.native_guest_role_current(lease)', 'auto confirmed=', 'r->actor->set_health(0.f)', 'party_rollback::managed_death(edge)', 'm.native_life.observe(', 'terminal_ack(before)')
print('REMOTE_DEATH_ROLLBACK_SOURCE_OK verified native positive/terminal edge, complete independent group, one pinned stock load and fresh common writer; no manual vote')

# No new trial or synthetic role after automatic death. The finished
# exact recovery provides the real same-key group; the existing once-issued
# proof can advance across only one actual load and must survive the full
# roster/readback check before the replacement owner is reopened.
order(recovery,'class Resume','friend class Recovery','Candidate source_', 'restored_package()const noexcept{return source_.package;}','restored_transfer()const noexcept{return source_.transfer;}','class Recovery','bool finish(', 'after_scope(live,life)','group_exact()', 'disk_exact()', 'Resume(death_->candidate_')
order(tick,'private_owner_retired()&&observer_recovery.finish','r.rejoin=observer_recovery.take_resume()', 'r.rejoin->authenticated_remote()&&!remote_live_group_save::first_bank().empty()', 'private_loaded.current(loaded_lineage,ctx->owner.world','r.rejoin->restored_package()', 'carry_rollback_first(exact,exact,','r.rejoin->restored_transfer(),{loaded->reader.scene,loaded->reader.load-1},*loaded)', 'r.rejoin.reset();private_loaded.clear();observer_actor_until=0;r.managed_frozen=true','native::ordinary_load_actor(true)')

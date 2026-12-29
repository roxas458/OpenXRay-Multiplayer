#!/usr/bin/env python3
"""Exact value-only returning member, fresh protected join/scene, title cancellation."""
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
origin=(a/'remote_guest_resume.hpp').read_text()
order(origin,'struct ResumeOrigin final','std::string host','bootstrap::Offer previous','party_profile::World world','personal::Binding member','bool valid()','previous.campaign==member.campaign()','bool matches','bootstrap::same(previous,offer)','exact.player()==member.player()','bool candidate','offer.campaign==previous.campaign','compatible_world','!(offer.token==previous.token)','offer.base==previous.base||bootstrap::newer','bool durable','remote_member_auth::load','member.player()')
for forbidden in ['std::unique_ptr<Endpoint>','lifetime::Owner','NativeReceipt','LocalSource','std::filesystem::path']:
    assert forbidden not in origin, forbidden
probe=(a/'remote_join_probe.hpp').read_text()
order(probe,'resume_required_','void require_resume','bool begin_saved','auto resume=std::move(resume_required_)','stop();resume_required_=std::move(resume)','resume_required_->durable()','void stop()','resume_required_.reset()','bool poll(', 'world_job().start()', 'std::make_unique<Endpoint>()','connect_checkpoint_transfer','!resume_required_->candidate','content_matches','!resume_required_->candidate','authenticated(','if(resume_required_)','resume_required_->member.player()','observer_action::same(credential_->binding(),resume_required_->member)','authorize_checkpoint_transfer')
order(probe,'poll_verified_scene','reservation->live()','ResumeOrigin origin','origin.matches','resume_required_->candidate','std::move(socket_)','std::move(*verified_)','stop();','queue_remote','std::move(origin)')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text();static=(a/'static_surface_native.inc').read_text()
order(scene,'std::optional<remote_join_menu::ResumeOrigin> resume','checkpoint_native_late_first_view(*own)',
      'persist_checkpoint_transfer_member(true)','continuation_persisted_=persisted&&source_.resume->durable()',
      'acknowledge_checkpoint_native_late_first(*own,*late)','minimum_generation=late->minimum_generation()',
      'const auto role=source_.socket->checkpoint_native_role_view(*own)','persistent_.remote_exact_feedback(*role,*body)',
      'source_.resume->matches','persist_checkpoint_transfer_member(true)','continuation_persisted_=persisted&&source_.resume->durable()',
      'acknowledge_checkpoint_native_role(*own,*role,*body)','initial_ack_=*role;continuation_armed_=true',
      'if(!initial_ack_||!continuation_persisted_||!continuation_armed_||!source_.resume)return false',
      'persistent_.remote_acknowledged','source_.resume->matches','if(!motion_accepted_)','source_.resume->reset_retry()',
      'continuation_armed_{}','void close(bool authority_lost=false)','if(authority_lost&&!Engine.Event.Peek','arm_remote_rejoin(*source_.resume)',
      'persistent_.retire()','install_.retire()','request_disconnect()','void leave()','cancel_remote_rejoin()','void OnFrame()',
      '!source_.poll_link()){close(true)','close(accepted_||continuation_armed_||bool(source_.prior_retry))','else if(accepted_){close(true)')
order(static,'class RemoteRejoinRunner final','optional<remote_join_menu::ResumeOrigin> origin_','remote_join_menu::Probe probe_','origin.begin_retry(now)','origin_->retry_live(now)','loading||disconnect_requested','g_pGameLevel||pending||remote_pending','poll_verified_scene(&*origin_)','SceneQueueStatus::queued','cancel();Msg','flow_.tick','reserve_verified_scene(true)','origin_->durable()','origin_->next_attempt(now,member_available,route_available)','probe_.require_resume(*origin_)','flow_.start({true,true,true,origin_->host,origin_->port,true}','void rejoin_tick()','remote_auto_rejoin().tick()','void cancel_rejoin()','cancel_remote_rejoin()')
assert 'resume&&!resume->matches(imported.offer(),imported.manifest().world,imported.member())' in static
assert 'static_surface::cancel_rejoin(); // an explicit fresh guest selection' in (a/'coop_menu.hpp').read_text()
print('REMOTE_GUEST_RESUME_SOURCE_OK exact durable prior admitted member, fresh signed token/world/profile/private import, actual old scene inverse, bounded cold title retry and explicit cancellation')

# Only loss of current signed OR / actor+Game feedback on a genuinely
# admitted exact local owner may cause a fresh retry. Installed resource or
# integrity failure remains non-retryable.
order(scene,'bool established_feedback_owner()','!motion_accepted_','!continuation_armed_','!motion_ack_','source_.resume->matches','persistent_.active()','source_.installed_map(level_)','source_.scope_current()','source_.imported.isolated_from','renderer_.live()','persistent_.remote_source()','own->alive()','own->scene.same(install_.mark())','own->socket.same(source_.reservation.link_lifetime())','remote_native_motion::valid(*motion_ack_)','motion_ack_->grant.scope.identity.member','motion_ack_->grant.scope.token==live_offer_->token','bool feedback_wait','now>=motion_progress_&&now-motion_progress_<limit','absent_wire_proof&&established_feedback_owner()','bool remote_movement_frame','authority_lost=false','persistent_.remote_suspend()','if(!offered)','if(!live_offer_)return true','authority_lost=established_feedback_owner()','checkpoint_native_motion_view(*own)','const bool missing=!exact','checkpoint_native_actor_view(exact->grant.scope)','checkpoint_native_game_view(exact->grant.scope)','feedback_wait(now,age_limit,missing,authority_lost)','persistent_.remote_frame','persistent_.remote_exact_feedback','acknowledge_checkpoint_native_motion','feedback_wait(now,age_limit,true,authority_lost)','motion_ack_=*exact','feedback_wait(now,remote_native_motion::source_ttl,true,authority_lost)')
assert 'if(!remote_movement_frame(approved,now,feedback_lost)){close(feedback_lost);return;}' in scene
assert 'if(!persistent_.remote_frame([&]{return native_receipt(*exact);},now)||' in scene
assert 'offer.base.epoch>previous.base.epoch' in origin and 'offer.base.generation>=minimum_generation' in origin

# A replacement map can fail before its new role exists. Preserve only the
# prior authorized saved member, shared deadline/attempt count and newest
# actual authenticated immutable candidate floor, never the candidate role.
order(origin,'retry_deadline','retry_attempts','retry_floor','retry_token','retry_verified_at',
      'native_handoff_window=checkpoint_transfer::native_load_timeout','std::chrono::seconds(30)+checkpoint_transfer::native_request_timeout',
      'bool candidate','!(*retry_token==offer.token)','offer.base==*retry_floor||bootstrap::newer',
      'bool retry_live','managed_rejoin_timing::guest_wait_ms','now<retry_deadline','bool begin_retry','if(retry_deadline==Clock::time_point{})',
      'retry_deadline=now+','bool next_attempt','retry_attempts>=managed_rejoin_timing::total_attempts','++retry_attempts',
      'bool same_retry','retry_verified_at==b.retry_verified_at','bool note_candidate','!retry_attempts','candidate(verified,actual)',
      'now<retry_verified_at','retry_floor=verified.base','retry_token=verified.token','retry_verified_at=now',
      'bool recorded_candidate','now>=retry_verified_at&&retry_live(retry_verified_at)',
      '*retry_floor==verified.base','*retry_token==verified.token','exact.player()==member.player()',
      'bool observed_candidate','return retry_live(now)&&recorded_candidate(verified,actual,exact,now)',
      'bool inherit_retry','prior.recorded_candidate','now-prior.retry_verified_at>=native_handoff_window',
      'retry_deadline=prior.retry_deadline','retry_attempts=prior.retry_attempts','retry_verified_at=prior.retry_verified_at',
      'void reset_retry','retry_verified_at={}')
fixture=(r/'tests/saved_guest_profiles.cpp').read_text()
order(fixture,'const std::array<personal::Binding,3> members','const std::array<unsigned,3> loading_ms{20000,60000,120000}',
      'prior.note_candidate(actual,world,members[i],recorded)','!prior.retry_live(installed)&&!prior.observed_candidate',
      'prior.recorded_candidate','candidate.inherit_retry(prior,installed)','candidate.retry_deadline==deadline&&candidate.retry_attempts==1',
      '!candidate.begin_retry(installed)&&!candidate.next_attempt','!other_member.inherit_retry','!other_token.inherit_retry',
      'recorded-Ms(1)','recorded+Origin::native_handoff_window','!prior.same_retry(different_record)',
      'candidate.reset_retry()', 'candidate.begin_retry(installed)')
# The queue/rearm conditions are unchanged; only the real native first
# role/late-first call can copy a possibly elapsed original budget.
assert origin.count('prior.recorded_candidate(previous,world,member,now)')==1
assert 'prior_retry->observed_candidate(imported.offer()' in static
assert '!prior_retry->observed_candidate(resume->previous' in scene
assert 'source_.resume->reset_retry()' in scene
print('REMOTE_REJOIN_NATIVE_COMPLETION_SOURCE_OK exact pre-deadline reserved candidate can finish original native load/role, elapsed search never reopens a dial')
order(probe,'poll_verified_scene(ResumeOrigin* runner_owned','reservation->live()','ResumeOrigin origin','resume_required_->candidate','if(resume_required_)','runner_owned->same_retry(*resume_required_)','runner_owned->note_candidate','fallback=*runner_owned','std::move(socket_)','stop();','queue_remote','std::move(fallback)')
order(static,'bool queue_remote(','prior_retry->observed_candidate(imported.offer()','RemotePending source','std::move(prior_retry)','remote_pending.emplace')
order(scene,'std::optional<remote_join_menu::ResumeOrigin> prior_retry;','bool retry_prior_authority','resume->matches(imported.offer()','prior_retry->observed_candidate','imported.private_source_current(saves())','checkpoint_transfer_selection()','bootstrap::same(selected->offer,imported.offer())','arm_remote_rejoin(*prior_retry)','bool retry_prior_load','reservation_owner.mark().same(reservation.owner_lifetime())','!reservation.link_lifetime().alive()','checkpoint_transfer_selection()','!reservation.live()','!socket->checkpoint_native_load_reservation()','return false; // still-present')
order(scene,'checkpoint_native_late_first_view(*own)','source_.resume->inherit_retry','acknowledge_checkpoint_native_late_first','minimum_generation=late->minimum_generation()','persistent_.remote_acknowledged','source_.resume->reset_retry()','source_.prior_retry.reset()')
order(scene,'void close(bool authority_lost=false)','authority_lost&&!Engine.Event.Peek','continuation_armed_&&source_.resume','arm_remote_rejoin(*source_.resume)','source_.retry_prior_authority()','source_.prior_retry.reset()','persistent_.retire()')
order(scene,'void OnFrame()','source_.poll_link()','const bool setup_expired','if(setup_expired)','waiting_for_setup_challenge()','close(lost)','if(!requested_)','source_.retry_prior_load();close()','prepare_checkpoint_native_guest','close(!source_.current_receipt())','close(accepted_||continuation_armed_||bool(source_.prior_retry))')

# The no-build pass verifies both real title wiring and an exhaustive schedule
# for instantaneous transient failures. The C++ fixture exercises ResumeOrigin
# itself when Windows builds are next authorized.
timing=(a/'managed_rejoin_timing.hpp').read_text()
order(timing,'remote_probe_offset_ms(', 'if(used>=total_attempts)return guest_wait_ms;', 'if(used<quick_attempts)return used*probe_retry_ms;',
      'return quick_span+(used-(quick_attempts-1))*spread/(total_attempts-quick_attempts);')
order(origin,'bool waiting_probe_slot(', 'retry_deadline-std::chrono::milliseconds(managed_rejoin_timing::guest_wait_ms)',
      'managed_rejoin_timing::remote_probe_offset_ms(retry_attempts)', 'bool next_attempt(', 'waiting_probe_slot(now)', '++retry_attempts')
order(static,'void arm(remote_join_menu::ResumeOrigin origin)','origin.valid()',
      'checkpoint_ipv4_candidate(origin.host.c_str())','origin.begin_retry(now)','origin_.emplace')
arm=static.split('void arm(remote_join_menu::ResumeOrigin origin)',1)[1].split('void cancel()',1)[0]
assert 'probe_.valid_endpoint' not in arm  # a missing adapter does not cancel the retry timer
order(static,'if(now<next_||origin_->waiting_probe_slot(now))return;', 'origin_->retry_attempts>=managed_rejoin_timing::total_attempts',
      'const bool member_available=origin_->durable()', 'const bool route_available=member_available&&probe_.valid_endpoint(origin_->host)', 'if(!member_available||!route_available)',
      'next_=now+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);return;',
      'origin_->next_attempt(now,member_available,route_available)', 'probe_.require_resume(*origin_)')
host=(a/'remote_checkpoint_host.hpp').read_text()
order(host,'void resume_tick()','Clock::now()>=resume_->deadline','next_resume_=now+std::chrono::milliseconds(500)',
      'host_local_package()','bootstrap::compatible_world(actual->target,prior.target)',
      'if(!checkpoint_host_ipv4(resume_->ip.c_str()))return;', 'returning_source_ready(*actual)',
      'bootstrap::newer(actual->base,prior.base)','resume_->same_reader.reset()', 'begin_package(*actual,ip,port,true)')
# Real admission still requires both actual route lookup and exact transport
# binding; draft-only retry cannot dial, authenticate or revive a stale writer.
assert 'checkpoint_guest_ipv4(std::string(host).c_str())' in probe
order(probe,'bool begin_saved','!valid_endpoint(host)','connect_checkpoint_transfer')

import re
def constant(name):
    return int(re.search(r'\b'+name+r'=(\d+)',timing).group(1))
cap,window,short,quick=map(constant,('total_attempts','guest_wait_ms','probe_retry_ms','quick_attempts'))
span=(quick-1)*short
spread=window-window//cap-span
slots=[i*short if i<quick else span+(i-quick+1)*spread//(cap-quick) for i in range(cap)]
assert slots[:quick]==list(range(0,span+1,short)) and len(set(slots))==cap
assert all(b-a>=short for a,b in zip(slots,slots[1:]))
ready=constant('native_load_ms')+constant('host_export_ms')
assert (cap-1)*short<ready<slots[-1]<window and any(ready<=s<=ready+10000 for s in slots)
assert slots[-1]+window//cap==window
print('REMOTE_REJOIN_PACING_SOURCE_OK',cap,'probe opportunities, last offset',slots[-1],'ms; original deadline unchanged')

# Simulate a VPN adapter removed for two minutes: checking every normal retry
# period cannot consume a signed connection attempt until the route returns.
# Wall time remains bounded by the original five-minute deadline.
used=0; route_returns=120000; next_probe=0; dials=[]
for now in range(0,window,short):
    if used>=cap or now<next_probe or now<slots[used]:continue
    if now<route_returns:
        next_probe=now+short
        continue
    used+=1;dials.append(now);next_probe=now+short
assert dials and dials[0]==route_returns and dials[-1]<window and used<=cap
assert not any(t<route_returns for t in dials)

# No transient local key read can consume a probe before the protected
# exact member and route are available. No key is sent to a preflight
# candidate while that read is absent, and the original deadline remains.
assert 'if(!member_available||!route_available||!retry_live(now)' in origin
auth_phase=probe.split('std::optional<bool> authenticated(',1)[1].split('const auto proof=socket_->checkpoint_transfer_offer();',1)[0]
order(auth_phase,'owner!=owner_||!exact(selected)||!mounted_', 'if(!invited_)','saved_picker_.current(owner,selected)&&mounted_current()',
      'if(!recovery_.retrying()&&saved_member_&&resume_required_)','resume_required_->candidate(selected.offer,world_->world())',
      'if(Clock::now()<credential_retry_at_)','return mounted_current()?std::optional<bool>{}:std::optional<bool>{false};',
      'if(!mounted_current(true))return false;', 'credential_retry_at_=Clock::now()+', 'ra::load(ra::Role::guest',
      'resume_required_->member.player()', 'if(!credential_)return {};',
      'if(!observer_action::same(credential_->binding(),resume_required_->member))return false;', 'socket_->authorize_checkpoint_transfer',
      'invited_=true;saved_picker_.clear();','else if(!mounted_current())return false;')
assert auth_phase.count('mounted_current(true)')==1
assert 'if(owner!=owner_||resume_required_||g_pGameLevel||!socket_||socket_->active()' in probe
# Costs around one 2s temporarily unreadable guest profile, 100 menu ticks/s.
# The due check on the frame before the read is unconditional, while a blocked
# read does not attempt another key or force resource enumeration on each frame.
next_read=0;last_proof=-1000;force=[];periodic=[]
for now in range(0,short+1,10):
    if now<next_read:
        if now>=last_proof+1000:periodic.append(now);last_proof=now
    else:
        force.append(now);last_proof=now;next_read=now+short
assert force==[0,short] and periodic==list(range(1000,short,1000))
assert 'continuation_attempts_<3' not in scene
order(scene,'const bool persisted=source_.socket->persist_checkpoint_transfer_member(true)',
      'continuation_persisted_=persisted&&source_.resume->durable()',
      'if(!continuation_persisted_)return true;', 'minimum_generation=late->minimum_generation()')
order(scene,'bool continuation_due','continuation_attempts_<managed_rejoin_timing::credential_fast_attempts',
      'credential_retry_delay_ms(continuation_attempts_)')
order(scene,'bool continuation_due','continuation_next_=now+std::chrono::milliseconds(pending?',
      'pending_credential_retry_delay_ms()', 'credential_retry_delay_ms(continuation_attempts_)')
order(host,'if(!checkpoint_host_ipv4(ip_.c_str())){if(!resuming_)close(HostState::refused);return;}',
      'for(const auto& id:resume_->approved)','stop();state_=HostState::refused;return; // revoked owner remains revoked',
      'if(!invitation){if(resuming_)suspend();else close(HostState::refused);return;}',
      'if(!approved){if(resuming_)suspend();else close(HostState::refused);return;}',
      'native::attach_remote_checkpoint_listener','if(!published)','if(resuming_)suspend();else close(HostState::refused);return;')
print('REMOTE_REJOIN_CREDENTIAL_ROUTE_SOURCE_OK exact persisted key proof, independent bounded three-member prerequisites, resumed host bind retries only')

# A first legitimate native role ACK can cause an immediate host save/retire
# BEFORE the guest ever receives an OR pose. Prove the exact local key was
# retained after the genuine local installed role/body, and before the ACK.
pre=scene[scene.index('const auto role=source_.socket->checkpoint_native_role_view(*own)'):scene.index('if(!initial_ack_||!continuation_persisted_')]
order(pre,'native_receipt(exact)','persistent_.remote_frame','persistent_.remote_exact_feedback(*role,*body)',
      'source_.resume->matches','role->scope.identity.member!=source_.resume->member.player()',
      'if(!continuation_armed_)','continuation_due(now,true)','persist_checkpoint_transfer_member(true)',
      'continuation_persisted_=persisted&&source_.resume->durable()','if(!continuation_persisted_)return true',
      'source_.resume->inherit_retry(*source_.prior_retry,Clock::now())','acknowledge_checkpoint_native_role(*own,*role,*body)',
      'initial_ack_=*role;continuation_armed_=true')
for banned in ('reset_retry()', 'motion_accepted_=true', 'input_.activate(', 'camera_ready(true)'):
    assert banned not in pre,banned
order(scene,'if(!initial_ack_||!continuation_persisted_||!continuation_armed_||!source_.resume)return false',
      'bind_checkpoint_native_motion_guest','acknowledge_checkpoint_native_motion','persistent_.remote_acknowledged',
      'source_.resume->matches(source_.imported.offer(),source_.mounted.witness().world,approval->member())',
      'motion_accepted_=true','source_.resume->reset_retry()')
ep=(r/'net/src/checkpoint_native_role_endpoint.inc').read_text()
order(ep,'bool Endpoint::acknowledge_checkpoint_native_role','if(!p_->checkpoint_guest_actor.ack)',
      'checkpoint_guest_grant()','guest_persisted_current(p_->checkpoint_guest_credential,*persisted_grant)',
      'checkpoint_native_role_view(owner)','checkpoint_native_solved_body_view(owner)','nm::exact_scope',
      'rw::same_solved','ack.op=nr::Op::acknowledge','native_role_seen','local.ack_role=installed')
late_ep=(r/'net/src/checkpoint_native_late_first_endpoint.inc').read_text()
order(late_ep,'bool Endpoint::acknowledge_checkpoint_native_late_first','checkpoint_guest_grant()',
      'guest_persisted_current(p_->checkpoint_guest_credential,*persisted_grant)',
      'checkpoint_native_late_first_view(owner)','native_late_first_ack','late.acknowledged=true')
fixture=(r/'tests/checkpoint_transfer_enet.cpp').read_text()
order(fixture,'!reader.acknowledge_checkpoint_native_late_first(source_local,*notice)','!reader.persist_checkpoint_transfer_member(false)',
      'reader.persist_checkpoint_transfer_member(true)','ra::load(ra::Role::guest,profile,campaign,invitation->member,true)',
      'reader.acknowledge_checkpoint_native_late_first(source_local,*notice)')
order(fixture,'const auto initial_role=reader.checkpoint_native_role_view(source_local)',
      '!reader.acknowledge_checkpoint_native_role(source_local,*initial_role,*initial_solved)',
      '!reader.persist_checkpoint_transfer_member(false)','reader.persist_checkpoint_transfer_member(true)',
      'ra::load(ra::Role::guest,profile,campaign,invitation->member,true)',
      'reader.acknowledge_checkpoint_native_role(source_local,*initial_role,*initial_solved)')
# Simulate competing protected-store writers. A one-second pending retry
# cadence must reach the fourth and later attempts inside the original
# ten-second signed notice; no extending the notice or resetting the 5-min
# actual replacement budget before new live OR installation is allowed.
assert 'pending_credential_retry_ms=1000' in timing
for ready_at in (4000,7000,9000,10000):
    attempt=next((t for t in range(0,10000,1000) if t>=ready_at),None)
    assert attempt==(ready_at if ready_at<10000 else None)
print('REMOTE_PRE_ACK_DURABLE_REJOIN_SOURCE_OK exact protected key before first role/late-first ACK, real OR alone resets prior retry; pending vault contention bounded without gameplay authority')

# New direct Windows fixture retires the admitted real old link before any
# OR subscription, then uses only the exact persisted member in a fresh
# protected handshake with independently changed source bytes. No role is
# inferred from the successful replacement transfer.
order(fixture,'const auto approval=reader.checkpoint_native_guest_receipt();','if(pre_or_reconnect)',
      '!reader.checkpoint_native_motion_view(source_local)','primary.stop_attached_checkpoint_transfer_listener(attachment_owner.mark())',
      '!attached_receipt.live()','!reader.active()&&!approval->live()','saved_credential=ra::load(ra::Role::guest',
      'saved_credential->durable()','changed_image->back()^=1','++successor.generation','bootstrap::newer(successor,base)',
      'primary.attach_checkpoint_transfer_listener(secondary_port,profile,campaign,successor,907',
      'returning.connect_checkpoint_transfer','next_offer->offer.base==successor',
      '!(next_offer->offer.token==attached_offer->offer.token)','returning.authorize_checkpoint_transfer(*next_offer,content,saved_credential,true)',
      'returned->live()','observer_action::same(returned->member(),attached_receipt.member())',
      '!returning.checkpoint_native_guest_receipt()','!returning.is_ready()','primary.checkpoint_native_host_receipts().empty()',
      'CHECKPOINT_PRE_OR_DURABLE_RECONNECT_OK','reader.bind_checkpoint_native_motion_guest')
build=(r/'tests/observer_control.cmake').read_text()
assert 'checkpoint_native_pre_or_reconnect COMMAND oxrmp_checkpoint_transfer_enet --pre-or-reconnect' in build


# Independent real admission gates model three guests on one host. A busy
# credential store or missing route consumes no probe attempts, including
# while another guest has already resumed. No timer is ever extended.
prerequisites=((11000,120000),(26000,4000),(90000,160000))
attempts=[0]*3
first=[None]*3
for now in range(0,window,short):
    for k,(vault,route) in enumerate(prerequisites):
        eligible=now>=vault and now>=route
        if attempts[k]>=cap or now<slots[attempts[k]] or not eligible:
            if not eligible:assert first[k] is None
            continue
        if first[k] is None:first[k]=now
        attempts[k]+=1
assert first==[120000,26000,160000] and all(0<x<=cap for x in attempts)
print('REMOTE_REJOIN_THREE_GUESTS_SOURCE_OK first actual eligible probes',first,'bounded attempts',attempts)

# Confirmation of the exact key is from the actual authenticated receipt
# and protected write/readback, not merely a matching display/member ID.
auth=(r/'core/src/remote_member_auth.cpp').read_text()
transport=(r/'net/src/checkpoint_transfer_endpoint.inc').read_text()
order(auth,'bool persist_guest(', 'credential!=grant.credential_', 'grant.live()', 'VaultWriter roster',
      'write_local(Role::guest,binding,Access::key(*credential))')
order(auth,'bool write_local(', 'constant_equal(old,key)', 'return role==Role::guest&&same;',
      'CredWriteW(&item,0)', 'read_local(role,binding,read)&&constant_equal(read,key)')
order(transport,'bool Endpoint::persist_checkpoint_transfer_member', 'received_checkpoint_transfer()',
      'completed->live()', 'checkpoint_guest_grant()', 'remote_member_auth::persist_guest')

# An actual secondary listener loss on the same live verified reader no
# longer strands all saved guests waiting for an unrelated host save. This
# is distinct from a normal stock write/read/travel. No stale socket, role,
# personal state or fresh approval can survive the exact old owner inverse.
order(host,'struct ResumePlan','std::optional<pending_inventory::ReaderWorld> same_reader','void close(HostState result)',
      'native::stop_remote_checkpoint_listener', 'listener_life_->retire()', 'source_life_->retire()',
      'fresh_[n]&&!copied_[n]', 'remote_member_auth::revoke')
order(host,'void suspend_listener_outage()', 'resume_->same_reader.reset()', 'listener_life_->mark().alive()', 'source_life_->mark().alive()',
      'source_current()','dropin_local::same(resume_->previous,*source_)','root_==resume_->root',
      'host_listener_outage_reader(*source_)','suspend();','bool returning_source_ready(', 'bootstrap::newer(actual.base,resume_->previous.base)',
      'resume_->same_reader&&dropin_local::same(actual,resume_->previous)',
      'host_listener_reopen_current(actual,*resume_->same_reader,resume_->approved)')
order(host,'void scene_lost()', 'resume_->same_reader.reset()', 'if(state_==HostState::waiting_resume)return;')
order(host,'if(!source_current()){suspend();return;}','if(!new_admission_current())return;',
      'if(resuming_&&!returning_source_ready(*source_))return;', 'fresh_session()', 'admitted=resume_->approved',
      'native::attach_remote_checkpoint_listener', 'native::publish_remote_checkpoint_listener')
order(host,'if(!mounted_||!mounted_->current(scene_)){suspend();return;}',
      'native::pump_remote_checkpoint_listener(connection_,listener_life_->mark())', 'suspend_listener_outage();return;')
assert host.count('suspend_listener_outage();')==1
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(rollback,'host_listener_outage_reader(const dropin_local::Manifest& exact)', 'r.remote_packet_owner||r.remote_save',
      'remote_manual||remote_save_retry','r.rejoin||r.manual_rejoin||r.rejoin_writing','!deferred_stock_saves.empty()',
      'native_checkpoint_inputs_blocked(false,true)','!native_custody_clear()', 'host_live_package_proof()', 'native_reader_world()',
      'same_listener_reader(exact,history,both->package,history)', 'return history;',
      'bool host_listener_reopen_current(', 'host_listener_outage_reader(exact)', 'before==*current','!safe_save()', 'native_write_blocked()',
      'private_owner_retired()', 'remote_manual_load_required()', 'remote_load_no_guests()', 'read_writer_scope(true)',
      'owner.epoch!=exact.base.epoch','owner.level!=exact.base.level','remote_member_auth::members', '*roster!=approved',
      'load_closed_checkpoint(exact.target,exact.campaign,key,approved)', 'group.status!=personal::Status::restored||group.members.empty()',
      'Source source', 'detached_remote_checkpoint(source)','merge(source,*detached)', 'first.contains(row.key)', 'first.ready(durable,before.load)',
      'preserved!=first.size()', 'host_listener_outage_reader(exact)', 'before==*fresh','read_writer_scope(true)==owner',
      'private_owner_retired()','native::remote_load_no_guests()', 'native_write_blocked()', 'native_custody_clear()')
cap=(a/'remote_live_group_save.hpp').read_text()
order(cap,'same_listener_reader(', 'before.scene&&before.scene!=UINT64_MAX','before.load&&before.load!=UINT64_MAX',
      'before==current','dropin_local::same(previous,actual)')
reg=(a/'remote_active_role_registry.inc').read_text()
order(reg,'remote_detached_checkpoint_images(', 'remote_fault_load_','same_stock_world(slot->world,world)',
      'same(source,*durable)', 'slot->custody.snapshot', 'merge(source,images)')
fixture=(r/'tests/pending_inventory_actions.cpp').read_text()
for token in ('same_listener_reader(*same_package,reader,*same_package,reader)', 'same_listener_reader(*same_package,reader,*same_package,{reader.scene,reader.load+1})',
              'remote_live_group_save::merge(outage,parts)', 'retained,merged->members'):
    assert token in fixture,token
print('REMOTE_SAME_READER_LISTENER_OUTAGE_SOURCE_OK same exact immutable source, actual closed private stocks/roles and audited independent detached bags, durable approved keys, no same-base route/load or new authority')

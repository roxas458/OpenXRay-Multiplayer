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
order(probe,'resume_required_','void require_resume','bool begin_saved','auto resume=std::move(resume_required_)','stop();resume_required_=std::move(resume)','resume_required_->durable()','world_job().start()','void stop()','resume_required_.reset()','bool poll(', 'std::make_unique<Endpoint>()','connect_checkpoint_transfer','!resume_required_->candidate','content_matches','!resume_required_->candidate','authenticated(','if(resume_required_)','resume_required_->member.player()','observer_action::same(credential_->binding(),resume_required_->member)','authorize_checkpoint_transfer')
order(probe,'poll_verified_scene','reservation->live()','ResumeOrigin origin','origin.matches','resume_required_->candidate','std::move(socket_)','std::move(*verified_)','stop();','queue_remote','std::move(origin)')
scene=(a/'remote_checkpoint_scene_owner.inc').read_text();static=(a/'static_surface_native.inc').read_text()
order(scene,'std::optional<remote_join_menu::ResumeOrigin> resume','persistent_.remote_acknowledged','source_.resume->matches','persist_checkpoint_transfer_member(true)','continuation_armed_=source_.resume->durable()','if(!motion_accepted_)','continuation_armed_{}','void close(bool authority_lost=false)','authority_lost&&continuation_armed_','arm_remote_rejoin(*source_.resume)','persistent_.retire()','install_.retire()','request_disconnect()','void leave()','cancel_remote_rejoin()','void OnFrame()','!source_.poll_link()){close(true)','close(accepted_||continuation_armed_)','else if(accepted_){close(true)')
order(static,'class RemoteRejoinRunner final','optional<remote_join_menu::ResumeOrigin> origin_','remote_join_menu::Probe probe_','guest_wait_ms','loading||disconnect_requested','g_pGameLevel||pending||remote_pending','poll_verified_scene()','SceneQueueStatus::queued','cancel();Msg','flow_.tick','reserve_verified_scene(true)','total_attempts','origin_->durable()','probe_.require_resume(*origin_)','flow_.start({true,true,true,origin_->host,origin_->port,true}','void rejoin_tick()','remote_auto_rejoin().tick()','void cancel_rejoin()','cancel_remote_rejoin()')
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

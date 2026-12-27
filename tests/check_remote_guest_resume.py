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

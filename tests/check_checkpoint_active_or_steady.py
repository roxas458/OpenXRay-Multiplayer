#!/usr/bin/env python3
"""Steady active signed OR is independent of redundant pre-role OT age."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(path):return (root/path).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
core=read('core/include/oxrmp/remote_native_motion.hpp')
wire=read('net/src/checkpoint_transfer_impl.inc')
ep=read('net/src/checkpoint_native_role_endpoint.inc')
ordered(core,'bool installed_role_fresh','ack_fresh(now,installed_at,received_at)','valid(setup)','valid(acknowledged)','valid(live)',
    'nr::follows(setup.grant.scope,acknowledged.grant.scope)','nr::follows(acknowledged.grant.scope,live.grant.scope)',
    'acknowledged.grant.solved.role==setup.grant.solved.role','acknowledged.grant.sequence>setup.grant.sequence',
    'acknowledged.grant.sequence==acknowledged.body.sequence','acknowledged.grant.scope.actor_sequence>setup.grant.scope.actor_sequence',
    'acknowledged.grant.solved.step>setup.grant.solved.step','live.grant.sequence>=acknowledged.grant.sequence',
    'same(acknowledged,live)')
assert 'source_ttl=std::chrono::milliseconds(750)' in core
guard=wire[wire.index('bool checkpoint_guest_actor_open('):wire.index('bool checkpoint_actor_row_open(')]
ordered(guard,'if(guest.context&&(!fresh(guest.context->at)','if(guest.local&&(!guest.local->alive()',
    'if(checkpoint_motion_guest&&checkpoint_motion_guest->acknowledged)','checkpoint_motion_guest_open(now)',
    'checkpoint_native.current(now)','checkpoint_live->live()','checkpoint_guest_link->confirmed',
    'c.owner.same(*guest.local)','guest.ack_role','guest.ack_body','bootstrap::same(c.admitted,checkpoint_guest_link->offer)',
    'rm::matched_offer','rm::installed_role_fresh','for(const auto& context:guest.contexts)if(context&&fresh(context->at))',
    'native_guest_motion::exact_scope(*scope,ack.grant.scope)','native_solved_body::matches','return true;',
    'return false;','if(guest.role&&(!fresh(guest.role->at)||!guest.role_body||!fresh(guest.role_body->at)))return false;')
assert 'at.store' not in guard
ordered(ep,'bool Endpoint::publish_checkpoint_native_role','checkpoint_motion_publish_verified','row->native.phase==Impl::CheckpointNativePhase::active',
    'p_->checkpoint_motion_host_open(*row,now)','lane.acknowledged&&rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)',
    'lane.role.same(proof.source_)','lane.body.same(*stage.solved_source)','nr::follows(lane.acknowledged->frame.scope,solved->scope)',
    'lane.acknowledged->frame.solved.role==actual->role','return true;',
    'if(stage.role_sent&&(now-stage.role_sent_at<rm::feedback_period','native_role_grant')
ordered(ep,'Endpoint::checkpoint_native_role_view','p_->checkpoint_motion_guest&&p_->checkpoint_motion_guest->acknowledged','return {};')
ordered(read('tests/native_guest_motion_input.cpp'),'installed_role_fresh(feedback,active,active','!rm::installed_role_fresh(feedback,feedback,active',
    '!rm::installed_role_fresh(feedback,active,active,at,at-rm::source_ttl','!rm::installed_role_fresh(feedback,active,active,at,installed_at,at-rm::source_ttl',
    '!rm::installed_role_fresh(feedback,other_role,other_role')
ordered(read('tests/checkpoint_transfer_enet.cpp'),'=="--or-steady"','std::chrono::seconds(2)','native_tick();reader.poll()',
    '!reader.checkpoint_native_role_view(source_local)','reader.acknowledge_checkpoint_native_motion(source_local,*next)',
    'reader.submit_checkpoint_native_motion(source_local,walk)','primary.take_native_guest_motion(*lease)')
print('CHECKPOINT_ACTIVE_OR_STEADY_SOURCE_OK exact fresh installed OR after OT setup expiry; no stale role renewal')

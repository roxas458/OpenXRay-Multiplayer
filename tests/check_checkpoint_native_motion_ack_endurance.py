#!/usr/bin/env python3
"""Bounded OR traffic and exact late ACK no-effect classification."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
core=read('core/include/oxrmp/remote_native_motion.hpp')
wire=read('net/src/checkpoint_transfer_impl.inc')
role=read('net/src/checkpoint_native_role_endpoint.inc')
require(core,'source_ttl=std::chrono::milliseconds(750)','active_feedback_period=std::chrono::milliseconds(100)',
        'active_feedback_receipts=10','descriptor_period(bool active_ack,bool requested)',
        'active_ack?active_feedback_period:(requested?std::chrono::milliseconds(50):feedback_period)',
        'now-issued<source_ttl&&now-arrived<source_ttl','ack.sequence<first||ack.sequence>last',
        'nr::follows(ack.scope,latest)','ack.solved.step>actual.step','ack.solved==original.frame.solved',
        'nm::exact_scope(ack.scope,original.frame.scope)','ack.sequence<=confirmed||now-original.at>=source_ttl?AckDisposition::stale',
        'ack.sequence<floor?AckDecision{AckDisposition::stale,0}')
require(wire,'first_issued_sequence=grant_frame.sequence','first_issued_sequence,lane.feedback_sequence,confirmed,lane.issued,now',
        'decision.kind==rm::AckDisposition::invalid','decision.kind==rm::AckDisposition::fresh',
        'rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)','transport.received_reliable=frame.serial')
branch=wire[wire.index('if(decision.kind==rm::AckDisposition::invalid'):wire.index('bool checkpoint_motion_guest_frame(')]
fresh=branch[branch.index('if(decision.kind==rm::AckDisposition::fresh)'):branch.index('// Stale genuine same-role ACK')]
assert 'lane.acknowledged=*issued;lane.ack_at=now' in fresh and 'lane.motion.confirm_ack' in fresh
assert branch.count('lane.ack_at=now')==1 and branch.count('lane.motion.confirm_ack')==1
require(role,'stage.actual=*actual;stage.clock=*clock;stage.verified_at=now','row->native.phase==Impl::CheckpointNativePhase::active',
        'row->control.lane->acknowledged&&p_->checkpoint_motion_host_open','rm::descriptor_period(active_ack,stage.requested.has_value())')
require(read('net/src/native_guest_role_endpoint.inc'),'remote_native_motion::ack_fresh(now,lane.acknowledged->at,lane.ack_at)','lane.motion.take')
require(read('tests/native_guest_motion_input.cpp'),'brief reliable HOL stalls','rm::AckDisposition::stale','rm::AckDisposition::fresh',
        'rm::AckDisposition::invalid','classify_ack(overwritten','!rm::ack_fresh(ack_receive,ack_epoch,ack_receive)')
print('CHECKPOINT_NATIVE_MOTION_ACK_ENDURANCE_SOURCE_OK exact fresh ACK only, stale ordered no-effect recovery, original issue age fence, live descriptor 10Hz')
# The independently signed application lanes must consume only genuine
# old owner proof, never treat an ordered retry as a successful role/ACK.
ordered=core.split('template<class Ring>AckDisposition ordered_ack',1)[1].split('constexpr auto wish_period',1)[0]
require(ordered,'classify_ack(wanted,latest,actual,first,last,confirmed,issued,now)',
        'classified.kind==AckDisposition::invalid','wanted.sequence==confirmed','nm::exact_scope(wanted.scope,current->scope)',
        'issued[classified.slot]','now-witness->at<source_ttl','classified.kind==AckDisposition::stale?AckDisposition::stale:AckDisposition::invalid')
inventory=read('net/src/checkpoint_native_inventory_impl.inc')
scope=inventory.split('AckDisposition checkpoint_ordered_ack',1)[1].split('bool checkpoint_inventory_stamp_current(',1)[0]
require(scope,'row.phase!=checkpoint_transfer::Phase::complete','row.load.held()','checkpoint_motion_host_open(row,now)',
        'checkpoint_pending_link_open(row,now)','checkpoint_actor_row_open(row,now)',
        'observer_action::same(grant->binding(),lane.member)','row.pending_link->armed->same_lifetime(lane.lease)',
        'wanted.scope.identity.member!=lane.member.player()','lane.first_issued_sequence,lane.feedback_sequence')
assert 'lane.ack_at=' not in scope and 'lane.acknowledged=' not in scope
require(read('tests/native_guest_motion_input.cpp'),'for(const int rtt : {180,200})for(unsigned guest=0;guest<3;++guest)',
        'admit(stale,{},0)==rm::AckDisposition::stale','admit(next,{},0)==rm::AckDisposition::invalid',
        'admit(next,next,next.sequence)==rm::AckDisposition::fresh','bad.scope.world+=2')
print('ORDERED_APPLICATION_ACK_ENDURANCE_SOURCE_OK three independent owner histories, loss-aged request discard, no new authority')

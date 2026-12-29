#!/usr/bin/env python3
"""Source regression: disposable OR movement may trail the next reliable ACK."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
core=read('core/include/oxrmp/remote_native_motion.hpp')
wire=read('net/src/checkpoint_transfer_impl.inc')
role=read('net/src/native_guest_role_endpoint.inc')
ordered(core,'struct ConfirmedAck','using ConfirmedAcks=std::array','active_feedback_receipts',
        'bool confirmed_wish(','wish.ack_sequence%confirmed.size()','nr::Op::acknowledge',
        'nm::exact_ack(wish,receipt->ack)','ack_fresh(now,receipt->issued,receipt->received)')
ordered(wire,'remote_native_motion::ConfirmedAcks confirmed_acks','checkpoint_motion_host_frame(',
        'frame.serial<=transport.received_wish','transport.received_wish=frame.serial',
        'nr::follows(input.scope,lane.scope)','input.solved.role!=lane.solved.role',
        'checkpoint_load_vote_blocks(row)','lane.motion.suspend_through(lane.feedback_sequence)',
        'rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)',
        'rm::confirmed_wish(lane.confirmed_acks,input,now)','lane.motion.push(input,received)',
        'if(input.ack_sequence<=floor)return true;','stage_before_ack(',
        'rm::classify_ack','rm::AckDisposition::fresh','lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]',
        'rm::ConfirmedAck{ack,issued->at,now}','lane.motion.confirm_ack')
assert wire.count('lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]=')==1
# Host endurance may READ the exact previously confirmed record only.
continuation=wire.split('bool checkpoint_native_host_continuation(',1)[1].split('bool checkpoint_motion_send(',1)[0]
assert 'const auto& confirmed=lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]' in continuation
assert 'lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]=' not in continuation and 'lane.ack_at=' not in continuation
ordered(role,'take_native_guest_motion','checkpoint_motion_host_open(row,now)','checkpoint_load_vote_blocks(row)',
        'remote_native_motion::ack_fresh','lane.motion.take',
        'remote_native_motion::confirmed_wish(lane.confirmed_acks,sample->frame,now)','return nm::AcceptedWish')
fixture=read('tests/native_guest_motion_input.cpp')
ordered(fixture,'rm::ConfirmedAcks retained_ack','rm::confirmed_wish(retained_ack,old_wish',
        '!rm::confirmed_wish(retained_ack,unconfirmed','!rm::confirmed_wish(retained_ack,old_wish',
        'nm::Buffer crossing_release','crossing_release.push(old_wish','crossing_release.take','crossing_release.suspend_through')
print('CHECKPOINT_CONFIRMED_WISH_CROSSING_SOURCE_OK old actual ACK crossing, expired/unconfirmed denied, monotonic input and suspension preserved')

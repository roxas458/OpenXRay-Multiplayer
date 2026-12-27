#!/usr/bin/env python3
"""Source regression: coalesced receipts keep latest continuous intent only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
s=read('core/include/oxrmp/native_guest_motion_input.hpp')
backend=read('adapters/openxray16/native_guest_motion.hpp')
wire=read('net/src/checkpoint_transfer_impl.inc')
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
push=s[s.index('bool push('):s.index('bool stage_before_ack')]
ordered(push,'retired_||!valid(f)','f.ack_sequence<=suspended_through_','native_guest_role::same_owner',
        'f.ordinal<=seen_','seen_=f.ordinal;seen_at_=now','const bool edge=f.wish.jump&&!held_;held_=f.wish.jump;',
        'if(accepted_&&now-accepted_at_<20){','if(sample_)','sample_=Sample{f,now,{}}','return false;',
        'if(jump_at_','if(edge)jump_at_=now','accepted_at_=now')
rate=push[push.index('if(accepted_&&now-accepted_at_<20){'):push.index('if(jump_at_')]
assert 'if(sample_)sample_=Sample{f,now,{}};' in rate
assert 'accepted_at_=' not in rate and 'jump_at_=' not in rate and 'return true' not in rate
ordered(s,'std::optional<Sample> take','auto out=*sample_;sample_.reset()','now-out.received_at>=companion_input::hold_ms','out.jump_at=jump_at_','jump_at_.reset();return out')
ordered(backend,'bool push_received','s.received_at','s.jump_at','sample_=s.frame.wish','if(s.jump_at','pulse_=true;','now-sample_at_>=companion_input::hold_ms','Intent out{*sample_,current_pulse}','result.jump=intent.jump')
assert 'rm::confirmed_wish(lane.confirmed_acks,input,now)' in wire
fixture=read('tests/native_guest_motion_input.cpp')
ordered(fixture,'nm::Buffer burst_release','burst_release.push(pressed,','!burst_release.push(neutral,',
        'burst_release.take','frame.ordinal==neutral.ordinal','!burst_release.take',
        'nm::Buffer burst_rejected_jump','!burst_rejected_jump.push','!got->jump_at')
print('NATIVE_WISH_BURST_SOURCE_OK latest real unconsumed axes only; rate slot and jump pulse admission untouched')

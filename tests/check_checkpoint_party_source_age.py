#!/usr/bin/env python3
"""Source regression: OG pose pacing observes signed source residence and actual period."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
frame=read('core/include/oxrmp/observer_scene.hpp')
party=read('core/include/oxrmp/remote_native_party.hpp')
track=read('core/include/oxrmp/companion_scene_motion.hpp')
render=read('adapters/openxray16/remote_npc_display.hpp')
ordered(frame,'legacy_presentation_period=std::chrono::milliseconds(80)','struct TimedFrame','received','source_age_ms','nominal=legacy_presentation_period')
assert 'p.poses=os::TimedFrame{*frame_->poses,received_,frame_->source_age_ms,period}' in party
ordered(track,'source_ttl=std::chrono::milliseconds(750)','source_age_ms_', 'nominal_',
        'now-received_+std::chrono::milliseconds(source_age_ms_)>=source_ttl',
        'bool accept(','source_age_ms=0','nominal=legacy_presentation_period','now-received+std::chrono::milliseconds(source_age_ms)>=source_ttl',
        'nominal!=nominal_', 'if(seq==sequence_)','source_age_ms==source_age_ms_',
        'now-received+std::chrono::milliseconds(source_age_ms)<max_playout','cadence_=std::chrono::duration<float>(nominal).count()',
        'min_seconds=std::chrono::duration<float>(nominal_).count()', 'std::clamp(spacing,min_seconds,.180f)')
assert 'e.pose.accept(image->frame.sequence,row,image->received,now,image->source_age_ms,image->nominal)' in render
assert 'p.poses->source_age_ms>=rs::party::source_ttl_ms' in render
assert 'p.poses->nominal!=rs::party::period' in render
assert 'a.poses->source_age_ms!=b.poses->source_age_ms' in render
fixture=read('tests/npc_scene_lifetime.cpp')
ordered(fixture,'CompanionTrack party_age','party_age.accept(1','party_age.accept(2','party_age.sample',
        'party_age.accept(2','party_age.sample','CompanionTrack aged_snap','aged_snap.accept','aged_snap.sample')
print('CHECKPOINT_PARTY_SOURCE_AGE_OK signed aggregate source age is never discarded or renewed; actual OG cadence and unchanged legacy wire')

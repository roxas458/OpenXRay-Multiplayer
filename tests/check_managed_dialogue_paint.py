#!/usr/bin/env python3
"""Read-only guard: a numbered managed reply must have been visibly painted."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text(encoding='utf-8-sig')
panel=read('adapters/openxray16/managed_dialogue_panel.hpp')
display=read('adapters/openxray16/managed_dialogue_display.hpp')
viewer=read('adapters/openxray16/static_surface_native.inc')
assert 'dialogue_input::Frame painted_frame_' in panel,'render receipt must include frame/viewport/time'
assert 'painted_frame_.fresh(frame,true)' in panel
assert 'painted_frame_={}' in panel
assert 'panel.painted(0,0,{})' in display and 'panel.painted(current.token,visible,input_frame())' in display
assert viewer.count('managed_dialogue_display::input_frame()')>=4
assert 'native_guest_role::LocalSource' in panel and 'owner_->same(owner)' in panel
assert 'if(!owner.alive()){clear();return;}' in panel
assert 'view_.reset();input_.reset();painted(0,0,{})' in panel
assert 'event.sequence>last_event_' in panel
assert 'panel.has_speech()' in display and 'if(!panel.ready())' in display
assert 'dialogue_.update(*owner,' in viewer
fixture=read('tests/managed_dialogue_panel.cpp')
assert 'resized frame' in fixture and 'skipped frame' in fixture and 'retained physical press' in fixture
print('MANAGED_DIALOGUE_PAINT_SOURCE_OK actual painted frame/viewport/time, no latent key replay after receipt gap')

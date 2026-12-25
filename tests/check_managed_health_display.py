#!/usr/bin/env python3
"""Read-only proof of current own native health presentation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
owner=(root/'adapters/openxray16/persistent_guest_owner.inc').read_text()
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
route=owner[owner.index('verified_health('):owner.index('neutral_observer_wish()')]
assert 'motion_receipt()' in route and 'native_solved_body::valid(*last_solved_)' in route
assert 'last_solved_->sample->body==last_host_->body' in route
assert 'now-solved_at_>=std::chrono::milliseconds(750)' in route
assert 'last_solved_->sample->body.health' in route and 'hp&&hp<=1000' in route
assert 'g_actor' not in route and 'SetfHealth' not in route
frame=viewer[viewer.index('void OnFrame()override'):viewer.index('void OnRender()override')]
assert frame.index('managed_health_.reset()')<frame.index('persistent_.managed_frame(')<frame.index('persistent_.verified_health(now)')
render=viewer[viewer.index('void OnRender()override'): ]
assert render.index('render_frame_!=Device.dwFrame')<render.index('if(managed_health_')
assert 'HP %u.%u%%' in render and 'font->SetColor(old)' in render
assert 'verified_health(now)' not in render
print('MANAGED_HEALTH_DISPLAY_SOURCE_OK fresh exact own solved health only; no local damage mutation')

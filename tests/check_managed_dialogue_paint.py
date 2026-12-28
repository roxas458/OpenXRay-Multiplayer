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
assert 'panel.painted(0,0,{})' in display and 'panel.painted(current.token,visible,input_frame(),first,intro_first,intro_visible,intro_total)' in display
assert viewer.count('managed_dialogue_display::input_frame()')>=4
assert 'native_guest_role::LocalSource' in panel and 'owner_->same(owner)' in panel
assert 'if(!owner.alive()){clear();return;}' in panel
assert 'view_.reset();input_.reset();painted(0,0,{})' in panel
assert 'event.sequence>last_event_' in panel
assert 'panel.has_speech()' in display and 'if(!panel.ready())' in display
assert 'dialogue_.update(*owner,' in viewer
fixture=read('tests/managed_dialogue_panel.cpp')
assert 'resized frame' in fixture and 'skipped frame' in fixture and 'retained physical press' in fixture
assert 'key>painted_first_&&key-painted_first_<=painted_rows_' in panel
assert 'if(first_!=prior)painted(0,0,{})' in panel and 'rows>view_->options.size()-first' in panel
assert 'dialogue_pages::layout(lower.rows(lower.top),current.options.size())' in display and 'const auto first=panel.first(layout.rows)' in display
assert 'i=first;i<current.options.size()&&visible<layout.rows' in display and '1,prefix))break' in display
skin=read('adapters/openxray16/dialogue_card_skin.hpp')
assert 'parts.front().size()<=required_prefix.size()' in skin and 'substr(required_prefix.size())=="..."' in skin
remote=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
assert 'if(reply_page&&!down)dialogue_.key(page_key,false' in remote and 'if(reply_page&&dialogue_.active()){dialogue_.key(page_key,down,frame);return;}' in remote
assert 'managed_dialogue_panel::Panel::previous_page_key' in viewer
assert 'later original answer' in fixture and 'old page is revoked' in fixture
assert 'if(opening_first_!=prior)painted(0,0,{})' in panel and 'painted_opening_rows_' in panel
assert 'intro_total>view_->npc_reply.size()' in panel and 'intro_rows>intro_total-intro_first' in panel
assert 'if(intro_scroll&&!down)dialogue_.key(intro_key,false' in remote and 'if(intro_scroll&&dialogue_.opening())' in remote
assert 'managed_dialogue_panel::Panel::previous_opening_key' in viewer
assert 'full opening scroll' in fixture and 'intro text scroll cannot send a reply' in fixture
print('MANAGED_DIALOGUE_PAINT_SOURCE_OK actual painted frame/viewport/time, no latent key replay after receipt gap')

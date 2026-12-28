#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
s=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'font->Out(20,115,' in s
assert 'const float top=std::max(145.f,journal_bottom+6.f);' in a and 'line(std::move(text),top);' in a, 'native inventory overlapped host NPC census at y=115'
assert 'y+font->CurrentHeight_()>float(Device.dwHeight)' in a
assert '115.f+' not in a
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
journal=(r/'adapters/openxray16/observer_journal_display.hpp').read_text(encoding='utf-8-sig')
legacy=(r/'adapters/openxray16/observer_action_display.hpp').read_text()
assert 'const auto journal_bottom=journal_.draw(' in viewer and 'managed_actions_,font,journal_bottom' in viewer
assert 'drawn>=compact_limit' in journal and 'font->SetColor(old);return y;' in journal
assert 'reserve_right(party_radar_)' in viewer and 'float(Device.dwWidth)-reserve_right-w-20.f' in legacy
target=s.split("void draw_npc_name(")[1].split("void draw_census_status(")[0]
assert 'pFontGraffiti19Russian' in target and 'font->GetHeight(),font->CurrentHeight_()' in target
assert 'font->Out(screen_width*.5f,y' in target and 'y+=line_height' in target
assert '.56f' not in target and 'dialogue_view::wrap(text,screen_width*.62f,1,width)' in target
assert 'font->SetAligment(alignment);font->SetColor(color)' in target
print('MANAGED_HUD_LAYOUT_OK separate native census, journal, inventory and radar/legacy panel space')

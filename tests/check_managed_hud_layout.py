#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=(r/'adapters/openxray16/managed_action_display.hpp').read_text()
s=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'font->Out(20,115,' in s
assert 'const float top=145.f;' in a and 'line(std::move(text),top);' in a, 'native inventory overlapped host NPC census at y=115'
assert 'y+font->CurrentHeight_()>float(Device.dwHeight)' in a
assert '115.f+' not in a
print('MANAGED_HUD_LAYOUT_OK independent inventory and canonical census lines')

#!/usr/bin/env python3
"""Read-only native CoP dialogue notification layout and fallback guard."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
hud=(a/'dialogue_hud.hpp').read_text(encoding='utf-8-sig')
style=(a/'dialogue_hud_style.hpp').read_text()
assert 'ui_inGame2_message_box' in hud
assert 'CUITextureMaster::ItemExist(frameId)' in hud
assert 'CUITextureMaster::InitTexture(frameId' in hud
assert 'GetBaseTextureResolution(textureSize)' in hud
assert 'render.StartPrimitive(54' in hud and 'for(unsigned j=0;j<3;++j)for(unsigned i=0;i<3;++i)' in hud
assert 'nativeSkin' in hud and '0xec10201c' not in hud
assert 'std::vector<Card> cards' in hud and 'commit(std::move(speech))' in hud
assert 'geometry.rows(nextTop)<2' in hud and 'speech.alpha=a' in hud
assert '0xffe8d0u' in hud and '0xffc97du' in hud
assert 'painted().note(data,input_frame(),page,shownRows)' in hud
assert hud.index('if(reveal){')<hud.index('data->speech.rbegin()')
assert 'replies?610.f:460.f' in style and 'right-width' in style and 'h*.83f' in style
assert 'static ui_shader' not in hud and 'static IUIShader' not in hud
assert 'dialogue_hud_style.hpp' in (r/'tools/patch_openxray.py').read_text()
fixture=(r/'tests/dialogue_view_test.cpp').read_text()
assert 'wide.left>1410.f' in fixture and 'm.rows(m.limit)==0' in fixture
print('DIALOGUE_HUD_STYLE_SOURCE_OK stock message-box nine-slice, compact fading individual cards, responsive bounds, unchanged painted reply gate')

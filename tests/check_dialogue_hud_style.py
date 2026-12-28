#!/usr/bin/env python3
"""Read-only native CoP dialogue notification layout and fallback guard."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
hud=(a/'dialogue_hud.hpp').read_text(encoding='utf-8-sig')
style=(a/'dialogue_hud_style.hpp').read_text()
skin=(a/'dialogue_card_skin.hpp').read_text()
managed=(a/'managed_dialogue_display.hpp').read_text()
watch=(a/'dialogue_watch_display.hpp').read_text()
assert 'ui_inGame2_message_box' in skin
assert 'CUITextureMaster::ItemExist(frameId)' in skin
assert 'CUITextureMaster::InitTexture(frameId' in skin
assert 'GetBaseTextureResolution(textureSize)' in skin
assert 'render.StartPrimitive(54' in skin and 'for(unsigned j=0;j<3;++j)for(unsigned i=0;i<3;++i)' in skin
assert 'nativeSkin' in skin and '0xec10201c' not in skin+hud
assert 'std::vector<Card> cards' in hud and 'commit(std::move(speech))' in hud
assert 'geometry.rows(nextTop)<2' in hud and 'speech.alpha=a' in hud
assert '0xffe8d0u' in hud and '0xffc97du' in hud
assert 'painted().note(data,input_frame(),page,shownRows)' in hud
assert hud.index('if(reveal){')<hud.index('data->speech.rbegin()')
assert 'replies?610.f:460.f' in style and 'right-width' in style and 'h*.83f' in style
assert 'static ui_shader' not in hud+skin and 'static IUIShader' not in hud+skin
assert 'shared_str("hud" DELIMITER "default")' in skin and 'localFlat_->create("hud" DELIMITER "crosshair")' in skin
assert 'dialogue_card_skin::Skin skin(&shader)' in hud and 'if(watching)geometry.limit' in hud
assert 'managed_regions(' in managed and 'managed_regions(' in watch
assert 'r.speech.limit=std::min(r.speech.limit,r.lower.top-r.speech.gap)' in style
assert 'it->received>=9500' in managed and 'card.headings()' in managed and 'card.add(*font,ru,e.selected' in managed
assert 'if(speech_only)return' in managed and 'if(!panel.ready())return' in managed
assert managed.index('menu.draw(skin,*font,lower,lower.top)')<managed.index('panel.painted(current.token,visible,input_frame(),first,intro_first,intro_visible,intro_total)')
assert 'reserved=v.options.empty()?0u:2u' in watch and 'budget(3)' in watch
assert 'font.SetAligment(CGameFont::alLeft)' in skin and 'font.SetAligment(align)' in skin
assert 'dialogue_card_skin.hpp' in (r/'tools/patch_openxray.py').read_text()
assert 'fits(prefix+tail)' in (a/'dialogue_view.hpp').read_text()
# Private NPC-first greeting retains the full original bounded UTF-8 text;
# scroll its actual measured fragments before laying out numbered choices.
view=(a/'dialogue_view.hpp').read_text()
assert 'opening_text_limit=768' in view and 'o.size()>final_limit' in view and 'limit=complete_opening?2048u*4u:final_limit' in view
full=view.split('std::vector<std::string> wrap_opening(')[1]
assert 'opening_wire(input)' in full and 'out.emplace_back(row)' in full and 'ellipsis' not in full and '"..."' not in full
opening=managed.split('const bool opening=')[1].split('std::size_t visible=0')[0]
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
ordered(opening,'current.status==native_guest_dialogue::Status::offered','current.selected.empty()',
    '!current.npc_reply.empty()','dialogue_view::wrap_opening(current.npc_reply','dialogue_pages::opening_window',
    'panel.opening_first(intro_total,speech.rows)','menu.add_opening_line(*font,ru,lines[i]',
    '" | Up/Down"','menu.heading()','dialogue_pages::after_opening(available-menu.size(),current.options.size())','panel.first(layout.rows)')
assert managed.index('if(speech_only)return')<managed.index('const bool opening=')
assert 'panel.painted(' not in opening and 'dialogue_feed::make' not in opening
assert 'opening_wire(text)!=text' in skin and 'measured>geometry.text_width()' in skin
pages=(a/'dialogue_pages.hpp').read_text()
assert 'space=available-reserve' in pages and 'free-std::size_t(pager)' in pages and 'available-std::size_t(pager)' in pages


assert 'dialogue_hud_style.hpp' in (r/'tools/patch_openxray.py').read_text()
fixture=(r/'tests/dialogue_view_test.cpp').read_text()
assert 'wide.left>1410.f' in fixture and 'm.rows(m.limit)==0' in fixture and 'managed_regions' in fixture and 'nonadditive' in fixture and 'opening_window(1,8,20)' in fixture and 'long_opening' in fixture
print('DIALOGUE_HUD_STYLE_SOURCE_OK stock message-box nine-slice, shared stock skin, separated guest feed/menu/watch, bounded full-string wrapping, exact painted reply gate')

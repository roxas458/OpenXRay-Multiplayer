#!/usr/bin/env python3
"""MSVC source-charset regression for the real stock Russian menu and notices."""
from pathlib import Path
import codecs
import re
import sys

ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
A=ROOT/'adapters/openxray16'

def read(path):return path.read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)

# Pinned MSBuild leaves upstream source encodings unchanged. Every adapter
# file with a readable Cyrillic string must explicitly mark its own UTF-8
# (otherwise MSVC may create incorrect U16/UTF8 values from the default ACP).
russian_literal=re.compile(r'"[^"\n]*[\u0400-\u04ff][^"\n]*"')
checked=0
for p in A.rglob('*'):
    if not p.is_file() or p.suffix not in {'.hpp','.inc','.h','.cpp'}:continue
    raw=p.read_bytes();s=raw.decode('utf-8-sig')
    if any(russian_literal.search(line) for line in s.splitlines() if not line.lstrip().startswith('//')):
        assert raw.startswith(codecs.BOM_UTF8),f'{p.name}: Cyrillic literal lacks explicit MSVC UTF-8 BOM'
        checked+=1
assert checked>=20

menu=read(A/'menu_text.hpp');remote=read(A/'remote_join_menu_text.hpp')
ordered(menu,'constexpr char russian_glyph','c>=0x410&&c<=0x44f','0x401','0x451','throw', 'constexpr std::array<char,N> russian','russian_glyph(s[i])')
# Actual U16 macro labels are the screenshot's failed paths; not just
# an unrelated converter exercise. Compare with exact stock CP1251 bytes.
vectors={
    'check_label':('Подключиться к хосту','cf ee e4 ea eb fe f7 e8 f2 fc f1 ff 20 ea 20 f5 ee f1 f2 f3'),
    'paste_label':('Вставить приглашение','c2 f1 f2 e0 e2 e8 f2 fc 20 ef f0 e8 e3 eb e0 f8 e5 ed e8 e5'),
    'host_label':('Открыть кооператив до 4 игроков','ce f2 ea f0 fb f2 fc 20 ea ee ee ef e5 f0 e0 f2 e8 e2 20 e4 ee 20 34 20 e8 e3 f0 ee ea ee e2'),
    'invite_valid':('Код принят локально.','ca ee e4 20 ef f0 e8 ed ff f2 20 eb ee ea e0 eb fc ed ee 2e'),
    'host_save_required':('Ожидаем общую точку. При необходимости сохрани игру.','ce e6 e8 e4 e0 e5 ec 20 ee e1 f9 f3 fe 20 f2 ee f7 ea f3 2e 20 cf f0 e8 20 ed e5 ee e1 f5 ee e4 e8 ec ee f1 f2 e8 20 f1 ee f5 f0 e0 ed e8 20 e8 e3 f0 f3 2e'),
}
for label,(literal,expected) in vectors.items():
    assert f'OXRMP_REMOTE_TEXT({label},"{literal}",' in remote
    assert literal.encode('cp1251')==bytes.fromhex(expected)
assert 'OXRMP_HOST_LINE(offering,"Приглашения готовы. Ожидаем подтверждение гостей."' in remote
assert remote.count('menu_text::russian(u##')==3
assert 'menu_text::russian(u##' in read(A/'dropin_menu_text.hpp')
assert 'menu_text::russian(u##' in read(A/'world_asset_native.hpp')
assert 'menu_text::russian(u##' in read(A/'remote_level_entry_native.hpp')

# Runtime notices are Unicode text until converted by the actual font path,
# in contrast to CP1251 native menu labels (no double conversion).
observer=read(A/'observer_action_panel.hpp')
assert 'u8"ЛИЧНЫЙ ИНВЕНТАРЬ (ПРОСМОТР)"' in observer
assert 'const auto* rus){return ru?reinterpret_cast<const char*>(rus):en;}' in observer
hud=read(A/'observer_action_display.hpp');ordered(hud,'panel.lines(ru,read_only)','font->IsMultibyte()','journal_view::font_bytes(part,multi,ru)','font->Out(x,y,"%s",bytes.c_str())')
source=read(A/'coop_menu.hpp')
ordered(source,'CUIStatic* label(','pFontLetterica18Russian','SetText(text)','CUI3tButton* button(','pFontLetterica18Russian','SetText(text)')
ordered(source,'void remote_status(const char* line)','status_->SetText(line)')
stock=read(ENGINE/'src/xrUICore/FontManager/FontManager.cpp')
assert 'InitializeFont(pFontLetterica18Russian, "ui_font_letterica18_russian")' in stock
stock=read(ENGINE/'src/xrUICore/Lines/UILines.cpp');ordered(stock,'void CUILines::SetText(const char* text)','m_text = text;')
stock=read(ENGINE/'src/xrEngine/GameFont.cpp');ordered(stock,'nNumChars = 0x100','if (ini->section_exist("mb_symbol_coords"))','uFlags |= fsMultibyte','GetCharTC((u16)(u8)s[j])')
stock=read(ENGINE/'src/Layers/xrRender/dxFontRender.cpp');assert 'owner.GetCharTC((u16)(u8)PS.string[j])' in stock
print(f'MENU_RUSSIAN_ENCODING_SOURCE_OK {checked} UTF-8 marked Russian source files; exact CP1251 menu glyph vectors and stock byte-font API')

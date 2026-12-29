"""Regression for C2110 on the managed action HUD's translated field composition."""
from pathlib import Path
import re
r = Path(__file__).resolve().parents[1]
a_raw = (r / 'adapters/openxray16/managed_action_display.hpp').read_bytes()
assert a_raw.startswith(b'\xef\xbb\xbf'), 'localized source must be decoded as UTF-8 by MSVC'
a = a_raw.decode('utf-8-sig')
j = (r / 'adapters/openxray16/journal_view.hpp').read_text(encoding='utf-8-sig')
assert 'inline const char* tr(bool ru,const char* en,const T* translated)' in j
# tr() deliberately returns a C string for engine compatibility. Appending
# to an existing std::string must never first add a literal and that pointer.
assert not re.search(r'\+=\s*"[^"\n]*"\s*\+\s*journal_view::tr\s*\(', a), "C2110: literal + raw translated pointer"
assert 'return text.append(" | ").append(value);' in a
for text in ('carried: ', 'selected mode: ', 'Z: drop', 'L: pick up nearby', 'O: use', 'Q: take from nearby box',
             '0: pick up supported nearby outfit', '9: drop carried outfit',
             ']: pick up nearby Echo', '[: drop carried Echo'):
    assert re.search(r'append_field\((?:weapon|extra|jacket|echo),journal_view::tr\(ru,"'+re.escape(text)+r'",u8"[^"]+"\)',a), text
assert 'std::string& append_field(std::string& text,const char* value)' in a
# Keep existing UTF-8 literals, formatting and conversion to multibyte/legacy
# glyph bytes on the rendering boundary, not in the field composition helper.
assert 'journal_view::font_bytes(value,multi,ru);font->Out(20,y,"%s",bytes.c_str())' in a
assert 'else out.push_back(dialogue_view::legacy(cp,russian));' in j
assert 'append_field(weapon,journal_view::tr(ru,"carried: ",u8"в рюкзаке: ")).append(std::to_string(view->weapon.owned))' in a
assert '.append(mode==1?journal_view::tr(ru,"single",u8"одиночный"):' in a
print('MANAGED_ACTION_STRING_SOURCE_OK: typed string append throughout localized inventory HUD; renderer encoding unchanged')

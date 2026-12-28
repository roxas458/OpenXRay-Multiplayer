#!/usr/bin/env python3
"""Exhaustively compare the two source-defined single-byte font maps without a build."""
from pathlib import Path
import re
r = Path(__file__).resolve().parents[1]
src = (r / "adapters/openxray16/dialogue_view.hpp").read_text(encoding="utf-8-sig")
def table(name):
    values = src.split("Rune " + name + "[] = {", 1)[1].split("};", 1)[0]
    return [int(s, 16) for s in re.findall("0x[0-9a-f]+", values)]
head1, head2 = table("cp1251_head"), table("cp1252_head")
assert len(head1) == 64 and len(head2) == 32
legacy = src.split("char legacy(Rune c,bool russian) {", 1)[1].split("\n}", 1)[0]
assert "russian&&c>=0x410&&c<=0x44f" in legacy and "char(192+c-0x410)" in legacy
assert "!russian&&c>=160&&c<=255" in legacy and "char(c)" in legacy
assert "i<(russian?192u:160u)" in legacy
for ru in (False, True):
    result = list(range(128)) + (head1 + list(range(0x410,0x450)) if ru else head2 + list(range(160,256)))
    # The old decoder/linear encoder selected the first occurrence of a
    # value (including the undefined slots); preserve this in both pages.
    reverse = {}
    for i, cp in enumerate(result):
        reverse.setdefault(cp, i)
    for cp in set(range(0x10000)) | {0x10000, 0x10ffff}:
        if cp < 128 or not ru and 160 <= cp <= 255:
            actual = cp
        elif ru and 0x410 <= cp <= 0x44f:
            actual = 192 + cp - 0x410
        else:
            actual = next((128+i for i,k in enumerate(head1 if ru else head2) if k == cp), ord('?'))
        assert actual == reverse.get(cp, ord('?')), (ru, hex(cp), actual)
print("DIALOGUE_FONT_PAGES_SOURCE_OK exhaustive BMP model, duplicate/unknown glyphs and page bounds")

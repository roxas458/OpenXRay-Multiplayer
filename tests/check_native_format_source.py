"""Source-only check for the stock Windows GameSpy snprintf macro."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
def read(n):
    return (root/n).read_text(encoding="utf-8-sig")
adapter=root/"adapters/openxray16"
for f in adapter.iterdir():
    if f.suffix not in (".hpp",".cpp",".inc"):
        continue
    s=f.read_text(encoding="utf-8-sig")
    assert not re.search(r'\b(?:std::)?snprintf\s*\(',s),f.name
    if "bounded_format(" in s and f.name!="bounded_format.hpp":
        assert '#include "bounded_format.hpp"' in s,f.name
helper=read("adapters/openxray16/bounded_format.hpp")
assert "char (&out)[N]" in helper and "static_assert(N>0)" in helper
assert "std::vsnprintf(out,N,format,args)" in helper
assert helper.index("va_start") < helper.index("std::vsnprintf") < helper.index("va_end")
assert "if(written<0)out[0]='\\0';" in helper and "out[N-1]='\\0';" in helper
# Do not hide/undo a stock macro for all unrelated native code.
assert "#undef" not in helper and "#define" not in helper
radar=read("adapters/openxray16/managed_party_radar_display.hpp")
journal=read("adapters/openxray16/observer_journal_display.hpp")
assert 'bounded_format(distance,"%.0f",row.point.distance_m)' in radar
assert 'bounded_format(coords," X %.1f / Z %.1f",double(marker->x_cm)/100.,double(marker->z_cm)/100.)' in journal
assert 'bounded_format(distance," | %.0f",g.metres)' in journal
patch=read("tools/patch_openxray.py")
assert "'bounded_format.hpp'" in patch
print("NATIVE_FORMAT_SOURCE_OK stock snprintf macro avoided in all adapter buffer formatters; exact HUD precision and bounds retained")

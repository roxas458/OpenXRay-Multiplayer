#!/usr/bin/env python3
"""Read-only actual stock WFX transition/source context audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(pin/'src/xrEngine/Environment.cpp').read_text()
header=(pin/'src/xrEngine/Environment.h').read_text()
host=(root/'adapters/openxray16/environment_native.hpp').read_text(encoding='utf-8-sig')
assets=(root/'adapters/openxray16/environment_assets.hpp').read_text()
render=(root/'adapters/openxray16/environment_render.hpp').read_text()
view=(root/'adapters/openxray16/environment_view.hpp').read_text()
core=(root/'core/include/oxrmp/environment.hpp').read_text()
assert 'C0->copy(*Current[0]);' in stock and 'C1->copy(*Current[1]);' in stock and 'CT->copy(*WFX_end_desc[0]);' in stock
assert '*this = src;' in header and 'exec_time = tm0;' in header and 'exec_time_loaded = tm1;' in header
assert 'if (bWFX && (wfx_time <= 0.f))' in stock and 'StopWFX();' in stock
assert 'environment_phase_edge(*cache.accepted,s)' in host and 'now-cache.last<200' in host and 'now-cache.last<400' in host
assert 'cache.accepted=s' in host and '(std::max)(0.f,e.wfx_time)' in host
assert 'frame_key!=b.frame_key' in core and 'remaining_ms>b.remaining_ms' in core
assert 'environment_visual_current' in view and 'environment_visual_current' in render
assert 'hint.name==effect' in render and 'effect!=series.first.c_str()' in render
assert 'if(!r.shadow[i]->m_pDescriptor)' in render and 'valid_number' in assets
# Original CoP script advances two actual host clocks; either may first be
# visible without a weather cycle, descriptor, WFX or shelter transition.
script=(pin/'src/xrGame/level_script.cpp').read_text()
assert 'Environment().ChangeGameTime(fValue);' in script and 'time_manager().change_game_time(value);' in script
assert '!environment_clock_jump(*cache.accepted,s,now-cache.last)' in host
assert 'changed(b.sky_ms,a.sky_ms,b.factor_milli)' in core and 'changed(b.clock_ms,a.clock_ms,b.clock_factor_milli)' in core
print('PINNED_WFX_PHASE_ASSET_SOURCE_OK (actual effect edges, local original descriptors, expired effect rejected)')

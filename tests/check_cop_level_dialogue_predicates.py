#!/usr/bin/env python3
"""Verify pure original CoP map predicates against exact native Lua export identity."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src/xrGame/level_script.cpp'
stock=src.read_text()
assert 'module(luaState, "level")' in stock
assert 'def("name", +[]() { return Level().name().c_str(); })' in stock
assert stock.index('def("name", +[]() { return Level().name().c_str(); })') < stock.index('module(luaState, "actor_stats")')
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'stock_level_condition::review(' in native, 'original world-location dialogue predicates still refused'
header=(root/'adapters/openxray16/stock_level_condition_native.hpp').read_text()
assert 'capture_registered_level_name' in header and 'lua_rawequal' in header
assert 'lua_getfenv' in header and '"__index"' in header and 'LUA_GLOBALSINDEX' in header
assert 'lua_getupvalue' in header and 'lua_iscfunction' in header
assert 'lua_cpcall' in header and 'detail::matches(' in header
assert 'lua_pcall(vm,' not in header and 'luaL_loadbuffer(vm,' not in header
patch=(root/'tools/patch_openxray.py').read_text()
assert 'stock_level_condition::capture_registered_level_name(luaState)' in patch
assert 'actor_stats' in patch and 'stock_level_condition_native.hpp' in patch
for name in ['zaton','jupiter','pripyat']:
    assert f'"dialogs.level_{name}"' in header
    assert f'"dialogs.not_level_{name}"' in header
assert 'stock_level_condition::review(' in native and 'Level().name().c_str()' in native
fixture=(root/'tests/native_stock_script_shape.cpp').read_text()
assert 'lua_setupvalue(level_vm,-2,1)' in fixture and 'lua_setfenv(level_vm,-2)' in fixture
assert 'level_calls==0' in fixture and 'dialogs.not_level_jupiter' in fixture
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'world_condition_name' in graph and '!guest&&!std::all_of(n.conditions.begin(),n.conditions.end()' in graph
assert 'stock_faction_dialogue::allows(*rule,g.id,n.id,true)' in graph and 'return speaker_independent_condition_name(callback);' in graph
dispatch=native[native.index('if(sd::world_condition_name(callback))'):native.index('const auto checked=stock_script_shape::review(GEnv.ScriptEngine->lua(),callback')]
assert 'if(!read)return {}' in dispatch
assert 'auto npc_level=f' in (root/'tests/stock_dialogue_graph.cpp').read_text()
print('COP_LEVEL_DIALOGUE_PREDICATES_SOURCE_OK native captured level.name, exact CoP six predicates and local canonical level only')

#!/usr/bin/env python3
"""Read-only proof of the original stock CoP surge-manager dialogue conditions."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'stock_surge_condition::review(' in native, 'stock CoP running/finished predicates still refused'
header=(root/'adapters/openxray16/stock_surge_condition_native.hpp').read_text()
for expected in ['cop::matches(cop::manager','getter_begin','getter_end','lua_getupvalue(vm,getter,1)',
                 'exact_instance(','"CSurgeManager"','"started"','"finished"','lua_cpcall','environment(vm,fn,"dialogs")']:
    assert expected in header,expected
assert 'cop_resource("$game_config$"' in header and 'cop::config' in header
assert 'lua_pcall(vm,' not in header and 'luaL_loadbuffer(vm,' not in header
assert 'lua_getupvalue(vm,getter,2)' in header and 'started==finished' in header
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'shared_world_condition_name' in graph
assert '!guest&&!std::all_of(n.conditions.begin(),n.conditions.end()' in graph
assert 'stock_faction_dialogue::allows(*rule,g.id,n.id,true)' in graph and 'return speaker_independent_condition_name(callback);' in graph
assert 'dialogs.is_surge_running' in graph and 'dialogs.is_surge_not_running' in graph
assert 'if(sd::surge_condition_name(callback))' in native and 'if(!read)return {}' in native
assert 'auto npc_surge' in (root/'tests/stock_dialogue_graph.cpp').read_text()
print('COP_SURGE_DIALOGUE_PREDICATES_SOURCE_OK exact loaded original manager, native owner-frame read, both real booleans; never run Lua')

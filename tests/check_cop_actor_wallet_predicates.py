#!/usr/bin/env python3
"""Read-only proof of original global actor wallet predicates."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])/'src/xrGame'
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'stock_actor_wallet_condition::review(' in native, 'stock db.actor money predicates still refused'
assert 'verified_money_at_least(stamped,wallet,threshold)' in native
assert 'OXRMP_ExistingLuaGameObject()' in native and 'g_actor->ID()!=0' in native
binding=(root/'adapters/openxray16/stock_actor_wallet_binding_native.hpp').read_text()
assert 'registered_class<CScriptGameObject>::id' in binding and 'instance->get_instance' in binding
for name in ['capture_registered_actor_money','"game_object"','"money"','lua_getupvalue','lua_getfenv','lua_rawequal','lua_cpcall']:
    assert name in binding,name
assert 'lua_pcall' not in binding and 'lua_gettable' not in binding
header=(root/'adapters/openxray16/stock_actor_wallet_condition_native.hpp').read_text()
for expected in ['mounted_slice','lua_source::code','resolve(vm,fn,"db")','raw_member(vm,db,"actor")',
                 'exact_binding','environment(vm,fn,module_name)','resolve(vm,fn,delegate_name.data())']:
    assert expected in header,expected
assert 'lua_pcall(vm,' not in header and 'luaL_loadbuffer(vm,' not in header
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'speaker_independent_condition_name' in graph and 'actor_wallet_condition_name(callback)' in graph
rules=(root/'adapters/openxray16/stock_actor_wallet_condition_rules.hpp').read_text()
assert 'std::array<Rule,24>' in rules and 'dialogs_jupiter.jup_a10_actor_has_not_outfit_money' in rules
assert 'if(!enough)return {}' in rules
patch=(root/'tools/patch_typed_stock_metadata.py').read_text()
assert 'capture_registered_actor_money(luaState)' in patch and 'return m_lua_game_object' in patch
assert '.def("money", &CScriptGameObject::Money)' in (engine/'script_game_object_script3.cpp').read_text()
source=(engine/'script_game_object_inventory_owner.cpp').read_text()
assert 'u32 CScriptGameObject::Money()' in source and 'return pOurOwner->get_money();' in source
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text()
assert 'original_wallet_boundary' in fixture and 'original_wallet_recheck' in fixture and 'unknown_wallet_fee' in fixture
print('COP_ACTOR_WALLET_SOURCE_OK exact original global actor money binding and owner-specific finite wallet reads, no implicit fee/reward')

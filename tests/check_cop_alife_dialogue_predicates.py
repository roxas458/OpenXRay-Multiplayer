#!/usr/bin/env python3
"""Source-only check for the original CoP shared A-Life dialogue predicates."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
stock=(Path(sys.argv[1])/'src/xrGame/alife_simulator_script.cpp').read_text()
assert 'bool has_info(const CALifeSimulator* self, const ALife::_OBJECT_ID& id, LPCSTR info_id)' in stock
assert 'self->registry(info_portions).object(id, true)' in stock
assert '.def("has_info", &has_info)' in stock
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert 'stock_alife_condition::review(' in native, 'original shared A-Life predicates not integrated'
assert 'sd::info_predicate(known,reads,flag,true)' in native
assert 'if(sd::alife_condition_name(callback))' in native
binding=(root/'adapters/openxray16/stock_alife_info_binding_native.hpp').read_text()
for expected in ['capture_registered_alife_info','registered_class<CALifeSimulator>::id','get_instance(vm,userdata)',
                 'metatable_ref()', 'lua_getfenv(vm,userdata)', 'lua_rawequal','lua_getupvalue','get_table(vm)',
                 'lua_cpcall','"has_info"','"alife_simulator"']:
    assert expected in binding,expected
assert 'lua_pcall' not in binding and 'lua_gettable' not in binding
header=(root/'adapters/openxray16/stock_alife_condition_native.hpp').read_text()
for expected in ['inputs[3]','getter_begin=4703','getter_end=4783','lua_getupvalue(vm,helper,1)','"aa"',
                 'environment(vm,helper,nullptr)','resolve(vm,fn,"has_alife_info")','ai().get_alife()',
                 'exact_binding','lua_cpcall','lua_source::code','crypto::xr_sha1::calculate']:
    assert expected in header,expected
assert 'lua_getupvalue(vm,helper,2)' in header
assert 'lua_pcall(vm,' not in header and 'luaL_loadbuffer(vm,' not in header
graph=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert '||alife_condition_name(callback)' in graph
rules=(root/'adapters/openxray16/stock_alife_condition_rules.hpp').read_text()
for expected in ['dialogs.quest_dialog_squad_precond','dialogs.quest_dialog_military_precond',
                 'dialogs.quest_dialog_toolkits_precond','dialogs_jupiter.jup_b47_actor_can_take_task',
                 'dialogs_zaton.zat_b106_soroka_gone','jup_b6_task_done','jup_b6_task_fail',
                 'for(unsigned i=0;i<rule.count;++i)']:
    assert expected in rules,expected
patch=(root/'tools/patch_typed_stock_metadata.py').read_text()
assert 'stock_alife_info_binding_native.hpp' in patch and 'capture_registered_alife_info(luaState)' in patch
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text()
assert 'original_products_condition' in fixture and 'original_products_recheck' in fixture
assert 'dialogs_jupiter.jup_b6_actor_can_start' in rules, 'original scientist scan availability missing'
assert 'dialogs_jupiter.jup_b6_actor_can_not_start' in rules
assert 'dialogs.quest_dialog_heli_precond' in rules
assert 'std::optional<Bytes> delegate' in header and 'delegate->delegate.empty()' in header
assert 'resolve(vm,fn,delegate_name.data())' in header and 'lua_rawequal(vm,target,-1)' in header
assert 'original_scientist_scan_gate' in fixture and 'original_scientist_masked_recheck' in fixture
assert 'original_heli_gate' in fixture

print('COP_ALIFE_DIALOGUE_PREDICATES_SOURCE_OK exact original callbacks plus actual actor-zero A-Life binding and shared visit reads')

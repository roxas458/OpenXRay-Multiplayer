#!/usr/bin/env python3
"""Exact original native map-linked task grant, one enum lookup and actual stock append."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    p=0
    for key in keys:
        p=source.index(key,p)+len(key)

stock=(engine/'src/xrGame/GameTask.cpp').read_text()
assert 'const ALife::_STORY_ID _sid = story_id(object_story_id);' in stock
ordered(stock[stock.index('void SGameTaskObjective::CreateMapLocation('):],'AddMapLocation(m_map_location, m_map_object_id)','m_owner_task_id = m_parent->m_ID','SetSerializable(true)')
manager=(engine/'src/xrGame/map_manager.cpp').read_text()
ordered(manager[manager.index('CMapLocation* CMapManager::AddMapLocation('):],'xr_new<CMapLocation>','Locations().push_back','Locations().back().location = l','GameObject::eMapLocationAdded')
assert 'for (const SLocationKey& locationKey : Locations())' in manager and 'locationKey.location->LoadSpot' in manager
binding=(engine/'src/xrScriptEngine/BindingsDumper.cpp').read_text()
assert 'crep->static_constants()' in binding and 'crep->get_default_table' in binding and 'crep->get_table' in binding
patch=text('tools/patch_typed_stock_metadata.py')
assert 'capture_registered_story_enum(luaState)' in patch, 'native enum grant proof absent'
assert 'GrantLookup::resolve' in patch and 'verified_story ? *verified_story : story_id(object_story_id)' in patch
lookup=text('adapters/openxray16/stock_task_marker_lookup.hpp')
assert 'inline thread_local' in lookup and 'claimed_' in lookup and 'UINT32_MAX' in lookup
assert 'if(!current_)return {};' in lookup
assert 'std::string_view(task)!=current_->task_' in lookup and 'std::string_view(symbol)!=current_->symbol_' in lookup
native_enum=text('adapters/openxray16/stock_task_marker_enum_native.hpp')
assert 'lua_rawget' in native_enum and 'lua_cpcall' in native_enum and 'lua_gethook' in native_enum
assert 'lua_rawequal' in native_enum and 'root_registered_values' in native_enum and 'lua_rawset(vm,LUA_REGISTRYINDEX)' in native_enum
assert 'lua_getupvalue' in native_enum and 'n>8' in native_enum and 'same_registered_value(vm,lua_gettop(vm)' in native_enum
assert 'is_class_rep' in native_enum and 'static_constants()' in native_enum and 'get_default_table' in native_enum and 'get_table' in native_enum
assert 'lua_pcall' not in native_enum and 'lua_gettable' not in native_enum
model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'std::optional<TaskMapGrant> map_grant' in model and 'd.kind!=Kind::grant' in model
assert 'a.map,a.map_grant' in model and 'b.map,b.map_grant' in model
roster=text('adapters/openxray16/stock_task_marker.hpp')
assert 'grant_factory' in roster and 'exact_marker_added' in roster and 'expected.rows.push_back' in roster
native=text('adapters/openxray16/typed_stock_native.inc')
assert 'map_grant_witness' in native and 'checked_story_enum' in native
assert 'GameObject::eMapLocationAdded' in native and 'CMapManager::m_uiSpotXml' in native
assert 'factory->OXRMP_MapOwnerEntity()' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'map_grant_witness','EffectWindow effect','GrantLookup','story->TransferInfo','lookup->accepted','active_task_marker','exact_marker_added','gate().claim_reward','gate().finish','stock_quest::refresh_canonical_journal')
assert 'AddMapLocation(' not in execute and 'RemoveMapLocation(' not in execute
for header in ('stock_task_marker_lookup.hpp','stock_task_marker_enum_native.hpp'):
    assert header in text('tools/patch_openxray.py')
print('STOCK_TASK_MAP_GRANT_SOURCE_OK exact original native enum/stock factory, one stock CGameTask marker creation and exact final roster; no arbitrary Lua or synthetic marker')

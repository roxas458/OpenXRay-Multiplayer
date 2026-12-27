#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(name):return (root/name).read_text(encoding="utf-8-sig")
api=read("adapters/openxray16/stock_actor_info_callback_native.hpp")
binding=read("adapters/openxray16/stock_actor_info_binding_native.hpp")
patch=read("tools/patch_typed_stock_metadata.py")
native=read("adapters/openxray16/typed_stock_native.inc")
model=read("adapters/openxray16/typed_stock_quest.hpp")
metadata=read("adapters/openxray16/typed_stock_metadata.hpp")
assert 'binder_pin{"bind_stalker.script",19492,UINT64_C(0xb0750cee449de13d)' in api
assert 'binder_begin=5102,binder_end=5201,printf_begin=2255,printf_end=2826' in api
assert 'mounted_slice(binder_pin,binder_begin,binder_end)' in api and 'mounted_slice(original::inputs[3],printf_begin,printf_end,768)' in api
assert 'return function(fmt,...) end' in api and '(*b==*empty)' in api
assert 'lua_pcall(scratch.vm' in api and 'lua_pcall(vm,' not in api and 'luaL_loadbuffer(vm,' not in api
assert 'environment(vm,fn,"bind_stalker")' in api and 'luabind::get_back_reference(vm,out->binder)' in api and 'lua_rawequal(vm,receiver,-1)' in api
assert 'member(vm,receiver,"info_callback")' in api and 'binder->m_object!=actor' in api
assert 'binding::exact_binding(vm,lua_gettop(vm),out->actor)' in api and 'raw(vm,members,"name")' in binding
assert 'capture_registered_actor_name(luaState)' in patch and 'm_callbacks->find(GameObject::eInventoryInfo)' in native
assert 'story.OXRMP_StockInfoCallback()' in native and 'story_callbacks_readable(story)&&story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange)' in native
assert 'const auto tasks=metadata::info(portion)' in native and 'bool passive=!story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange)' in native
assert 'if(grant||!story_callbacks_readable(story)||!stock_story_queue_idle(story))return {};' in native
assert 'd.story_info=*info;d.passive_roots=*roots' in native and 'passive_task_roots(view)==d.passive_roots' in native
assert 'if(!story||!d.siblings.empty()||(d.reward&&!story_money_helper(d))||d.item_payment' in model
assert 'original_money_helper(*d.reward)' in model and '!d.info_action&&!d.item_payment&&!d.close_member_first&&!d.replacement' in model
assert 'a.passive_roots==b.passive_roots' in model and 'native->second!=found->task' in model
assert 'OXRMP_PassiveFunctorStorage' in metadata and 'OXRMP_PassiveScriptNames' in metadata
assert 'UpdateState()' not in metadata[metadata.index('inline std::optional<PassiveRoot> passive_task('):metadata.index('// Metadata of the actual existing')]
assert 'obj.m_icon_rect' not in metadata[metadata.index('inline std::optional<PassiveRoot> passive_task('):metadata.index('// Metadata of the actual existing')]
commit=native[native.index('Status execute(Inspection*'):native.index('bool journal_unchanged(')]
assert 'story_only(d.kind)?story_callbacks_readable(*story):callbacks_clear(*story)' in commit
assert 'if((d.passive_roots||story_money_helper(d))&&d.kind==Kind::story)' in commit and 'story->OnReceiveInfo(d.give_info.c_str());' in commit
assert 'metadata::exact_info_append(*before_passive_info,*now_info' in commit
assert 'if(d.kind!=Kind::grant&&!story_only(d.kind))' in commit and 'Level().GameTaskManager().SetTaskState' in commit
assert 'gate().confirm_progress(receipt,fresh,*after' in commit and 'stock_quest::refresh_canonical_journal()' in commit
print('NATIVE_STOCK_ACTOR_INFO_CALLBACK_SOURCE_OK exact original log binding, actual pure InfoPortion, passive original scripted tasks, no early reward or arbitrary Lua')

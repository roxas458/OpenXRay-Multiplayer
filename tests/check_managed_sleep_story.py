#!/usr/bin/env python3
"""Read-only proof of original sleep flag lifecycle and typed story interlock."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
script=(e/'res/gamedata/scripts/ui_sleep_dialog.script').read_text()
sleep=script[script.index('function sleep_dialog:OnButtonSleep()'):script.index('function sleep_dialog:OnButtonCancel()')]
ordered(sleep,'self:HideDialog()','xr_effects.disable_ui','level.add_cam_effector','give_info_portion("actor_is_sleeping")')
for a,b in [('OnButtonCancel','OnMessageBoxOk'),('OnMessageBoxOk','OnKeyboard')]:
    section=script[script.index('function sleep_dialog:'+a+'()'):script.index('function sleep_dialog:'+b+'(')]
    ordered(section,'give_info_portion("tutorial_sleep")','disable_info("sleep_active")')
keyboard=script[script.index('function sleep_dialog:OnKeyboard('):script.index('function dream_callback()')]
ordered(keyboard,'key_bindings.kQUIT','give_info_portion("tutorial_sleep")','disable_info("sleep_active")')
dream=script[script.index('function dream_callback()'):script.index('function dream_callback2()')]
ordered(dream,'level.change_game_time','forced_weather_change','time_forwarded = true')
wake=script[script.index('function dream_callback2()'):script.index('function sleep()')]
ordered(wake,'xr_effects.enable_ui','give_info_portion("tutorial_sleep")','disable_info("actor_is_sleeping")','disable_info("sleep_active")')
model=read('adapters/openxray16/managed_sleep_story.hpp')
assert 'return !active&&!sleeping;' in model
assert 'canonical!=installed' in model and 'std::adjacent_find' in model
assert 'flag=="sleep_active"||flag=="actor_is_sleeping"||flag=="tutorial_sleep"' in model
native=read('adapters/openxray16/managed_sleep_story_native.hpp')
assert 'native::is_host()' in native and 'native::shared_campaign()' in native
assert 'g_actor->ID()!=0' in native and 'sim->graph().actor()' in native
assert 'host->ID_to_entity(entity->ID)!=entity' in native and 'sim->objects().object(entity->ID,true)!=entity' in native
assert 'entity->owner!=local' in native and 'story->m_known_info_registry->registry().objects_ptr()' in native
assert 'stock_quest::owner_rows(registry)' in native and 'managed_sleep_story::read(canonical,installed)' in native
assert 'campaign_actions_blocked(' not in native and 'CurrentGameUI(' not in native
assert 'OXRMP_StockReceiveIdle()' in native and 'game_events->queue.empty()' in native
for effect in ('->TransferInfo(', '->OnReceiveInfo(', '->OnDisableInfo('):assert effect not in native
quest=read('adapters/openxray16/typed_stock_quest.hpp')
for target in ('d.give_info','d.replacement->flag','addition.flag','signal'):
    assert 'managed_sleep_story::reserved('+target+')' in quest
owner=read('adapters/openxray16/typed_stock_native.inc')
callbacks=owner[owner.index('bool story_callbacks_readable('):owner.index('bool stock_story_queue_idle(')]
assert 'managed_sleep_story::flags()' in callbacks and 'sleep->idle()' in callbacks
assert 'story_callbacks_readable(story)&&story.OXRMP_NoBoundCallback(GameObject::eTaskStateChange)' in callbacks
execute=owner[owner.index('Status execute('):owner.index('bool journal_unchanged(')]
ordered(execute,'managed_sleep_story::flags()','!sleep->idle()','gate().deny_unstarted(receipt)','EffectWindow effect','story->TransferInfo(d.give_info.c_str(),true)')
fixture=read('tests/typed_stock_quest.cpp')
assert 'sleep_story_receipt' in fixture and 'sleep_flags' in fixture
print('MANAGED_SLEEP_STORY_SOURCE_OK exact canonical stock flag observation; reserved typed mutations denied; no synthetic sleep or stale echo admission')

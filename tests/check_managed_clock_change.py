#!/usr/bin/env python3
"""Read-only source verification: real stock script clock gap, never a sleep simulation."""
from pathlib import Path
import subprocess,sys,re
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
def read(p):return (r/p).read_text()
def stock(p):return (engine/'src/xrGame'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:
        i=s.index(token,i)+len(token)
# The pinned native source contains a generic Lua time setter, not the actual
# original sleep manager/health/hooks. Its empty native sleep TU is not proof
# that setting the game clock reproduces the original scripted sleep sequence.
assert stock('Actor_Sleep.cpp').strip()=='#include "StdAfx.h"'
assert re.search(r"//\s*UpdateSleep\s*\(\);",stock("Actor.cpp"))
ls=stock('level_script.cpp')
body=ls[ls.index('void change_game_time('):ls.index('float high_cover_in_direction(')]
ordered(body,'if (tpGame && ai().get_alife())','u32 value = days * 86400 + hours * 3600 + mins * 60;',
        'value *= 1000; // msec','Environment().ChangeGameTime(fValue);','time_manager().change_game_time(value);')
assert 'def("change_game_time", change_game_time)' in ls
assert 'm_game_time += value;' in stock('alife_time_manager_inline.h')
patch=read('tools/patch_openxray.py')
assert 'lua_source.count(stock_clock)!=1' in patch
ordered(patch,'lua_source=lua_source.replace(stock_clock','oxrmp_clock_scene = static_cast<const void*>(&Level())',
        'oxrmp_clock_server = static_cast<const void*>(Level().Server)','oxrmp_clock_before = tpGame->alife().time_manager().game_time()',
        'u32 value = days * 86400 + hours * 3600 + mins * 60;','oxrmp_environment_seconds = value;',
        'value *= 1000; // msec','Environment().ChangeGameTime(fValue);','time_manager().change_game_time(value);',
        'oxrmp_clock_after = tpGame->alife().time_manager().game_time()',
        'managed_clock_change::record_stock_change(oxrmp_clock_scene, oxrmp_clock_server, oxrmp_environment_seconds, value, oxrmp_clock_before, oxrmp_clock_after)')
header=read('adapters/openxray16/managed_clock_change_native.hpp')
ordered(header,'class Fence final','lifetime::Mark role','std::array<Watch,8>','std::atomic<bool> blocked_',
        'bool watch(','!role.alive()||blocked()','row.role.same(role)','!row.role.alive()','bool stock_changed(',
        '(!environment_seconds&&!stock_ms)||blocked()','environment_seconds<=5','stock_ms==environment_seconds*1000u',
        'after>=before&&after-before>=stock_ms&&after-before<=5000','row.role.alive()&&row.scene==scene&&row.server==server',
        'blocked_.store(true','void reset()','watches_={};blocked_.store(false')
assert 'step==consumed_step&&game>=consumed_game&&game-consumed_game<=5000' in header
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'bool begin_managed(', 'const auto actual=native_observation(*r)', 'if(!guest_story::valid(scope))return false;',
        'r->managed=std::make_unique<ManagedState>(scope)','managed_clock_change::watch(scope_.scene,scope_.server,role)',
        'guest_story::native::claim_managed','activate_body(role)')
for entry in ('profile_wounds(Row& r)','profile_metabolism(Row& r)','observe_wound_step(Row& r'):
    assert 'managed_clock_change::checkpoint_blocked()||' in frame[frame.index(entry):frame.index(entry)+320]
assert 'reset_stock_world()' not in frame # disconnect/retirement cannot clear it
native=read('adapters/openxray16/managed_wound_native.inc')
ordered(native,'HostParticipant::wound_clock_current','managed_clock_change::checkpoint_blocked()','thread_!=std::this_thread::get_id()',
        'dynamic_cast<CLevel*>(g_pGameLevel)','level==scope_.scene&&level->Server==scope_.server&&level->game',
        'managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,level->GetGameTime())',
        'HostParticipant::advance_wound_clock','managed_clock_change::checkpoint_blocked()',
        'if(step<wound_clock_step_||game_time<wound_clock_game_)return false;',
        'if(step==wound_clock_step_)','managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,game_time)',
        'elapsed>5000||!prepare_damage_difficulty()')
fixture=read('tests/managed_clock_change.cpp')
assert all(x in fixture for x in ('other_scene','role.retire();Owner newer;','CHECK(fence.blocked()&&!fence.watch',
        '536870912,0,100,100','1,1000,5000,4000','current_step(7,10000,7,15001)'))
assert 'add_test(NAME managed_clock_change COMMAND oxrmp_managed_clock_change)' in read('CMakeLists.txt')
print('MANAGED_NATIVE_CLOCK_DISCONTINUITY_SOURCE_OK unchanged stock time call, exact native owner fence, bounded same-step condition clock; no shared sleep simulation')

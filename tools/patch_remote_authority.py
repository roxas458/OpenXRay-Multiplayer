"""Narrow stock guards for a future remote-only SP client; does not enable its admission."""
from patch_remote_stalker_tick import patch_stalker

def edit(data, old, new):
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    old=old.replace(b'\n', nl); new=new.replace(b'\n',nl)
    if data.count(old)!=1: raise SystemExit('Unexpected remote-authority source context: '+repr(old[:100]))
    return data.replace(old,new,1)

def level_guard(data):
    data=edit(data,b'#include "runtime_api.hpp"',b'#include "runtime_api.hpp"\n#include "remote_authority_policy.hpp"')
    data=edit(data,b'if (IsGameTypeSingle() && Device.dwPrecacheFrame == 0)',b'if (oxrmp::native_authority::single_task_update(IsGameTypeSingle(), Server != nullptr) && Device.dwPrecacheFrame == 0)')
    data=edit(data,b'if (!GEnv.isDedicatedServer && bReady && GameID() == eGameIDSingle)\n        oxrmp::runtime::frame',b'if (!GEnv.isDedicatedServer && bReady && oxrmp::native_authority::legacy_overlay(GameID() == eGameIDSingle, Server != nullptr))\n        oxrmp::runtime::frame')
    data=edit(data,b'if (!GEnv.isDedicatedServer)\n        GEnv.ScriptEngine->script_process(ScriptProcessor::Level)->update();\n    m_ph_commander->update();\n    m_ph_commander_scripts->update();',b'const bool owns_world_logic = oxrmp::native_authority::world_scripts(IsGameTypeSingle(), Server != nullptr);\n    if (!GEnv.isDedicatedServer && owns_world_logic)\n        GEnv.ScriptEngine->script_process(ScriptProcessor::Level)->update();\n    m_ph_commander->update();\n    if (owns_world_logic)\n        m_ph_commander_scripts->update();')
    return data

def load_guard(data):
    data=edit(data,b'#include "GamePersistent.h"',b'#include "GamePersistent.h"\n#include "remote_authority_policy.hpp"')
    old=b'''        shared_str scripts;
        if (pLevel->section_exist("level_scripts") && pLevel->line_exist("level_scripts", "script"))
            scripts = pLevel->r_string("level_scripts", "script");
        else
            scripts = "";
        scriptEngine.add_script_process(ScriptProcessor::Level, scriptEngine.CreateScriptProcess("level", scripts));'''
    new=b'''        // A future remote SP client may load render/AI geometry, but only the host owns level scripts.
        if (oxrmp::native_authority::world_scripts(IsGameTypeSingle(), Server != nullptr))
        {
            shared_str scripts;
            if (pLevel->section_exist("level_scripts") && pLevel->line_exist("level_scripts", "script"))
                scripts = pLevel->r_string("level_scripts", "script");
            else
                scripts = "";
            scriptEngine.add_script_process(ScriptProcessor::Level, scriptEngine.CreateScriptProcess("level", scripts));
        }'''
    return edit(data,old,new)

def clock_guard(data):
    data=edit(data,b'#include "game_cl_single.h"',b'#include "game_cl_single.h"\n#include "remote_authority_policy.hpp"')
    for sig in (b'void game_cl_Single::SetGameTimeFactor(const float fTimeFactor)',
                b'void game_cl_Single::SetEnvironmentGameTimeFactor(const float fTimeFactor)',
                b'void game_cl_Single::SetEnvironmentGameTimeFactor(ALife::_TIME_ID GameTime, const float fTimeFactor)'):
        data=edit(data,sig+b'\n{',sig+b'\n{\n    if (!oxrmp::native_authority::single_clock_write(Level().Server != nullptr)) return;')
    return data

def source_edits(engine):
    base=engine/'src/xrGame'; load=base/'Level_load.cpp'; clock=base/'game_cl_single.cpp'
    stalker=base/'ai/stalker/ai_stalker.cpp'
    return {load:load_guard(load.read_bytes()),clock:clock_guard(clock.read_bytes()),stalker:patch_stalker(stalker.read_bytes())}

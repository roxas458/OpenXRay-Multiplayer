"""Fence only local decisions for a witnessed, scoped future remote SP NPC."""
def patch_stalker(raw):
    nl=b'\r\n' if b'\r\n' in raw else b'\n'
    s=raw.replace(nl,b'\n')
    def one(text,a,b):
        if text.count(a)!=1:raise SystemExit('Unexpected pinned stalker tick context: '+repr(a[:100]))
        return text.replace(a,b,1)
    s=one(s,b'#include "ai_stalker.h"', b'#include "ai_stalker.h"\n#include "remote_stalker_tick.hpp"')
    a=s.index(b'void CAI_Stalker::UpdateCL()'); b=s.index(b'void CAI_Stalker::PHHit',a)
    frame=s[a:b]
    frame=one(frame,b'    if (g_Alive())\n    {\n        if (g_mt_config.test(mtObjectHandler)',
        b'    const bool oxrmp_replica = oxrmp::remote_tick::suppress(*this);\n    if (g_Alive())\n    {\n        if (!oxrmp_replica && g_mt_config.test(mtObjectHandler)')
    frame=one(frame,b'        else\n        {\n            START_PROFILE("stalker/client_update/object_handler")',
        b'        else if (!oxrmp_replica)\n        {\n            START_PROFILE("stalker/client_update/object_handler")')
    s=s[:a]+frame+s[b:]
    a=s.index(b'void CAI_Stalker::shedule_Update(u32 DT)'); sh=s[a:]
    sh=one(sh,b'    if (!CObjectHandler::planner().initialized())',
        b'    const bool oxrmp_replica = oxrmp::remote_tick::suppress(*this);\n    if (!oxrmp_replica && !CObjectHandler::planner().initialized())')
    sh=one(sh,b'        animation().play_delayed_callbacks();\n\n#ifndef USE_SCHEDULER_IN_AGENT_MANAGER',
        b'        animation().play_delayed_callbacks();\n\n        if (!oxrmp_replica)\n        {\n#ifndef USE_SCHEDULER_IN_AGENT_MANAGER')
    sh=one(sh,b'        memory().update(dt);\n        STOP_PROFILE\n\n        STOP_PROFILE\n    }',
        b'        memory().update(dt);\n        STOP_PROFILE\n\n        STOP_PROFILE\n        }\n    }')
    return (s[:a]+sh).replace(b'\n',nl)

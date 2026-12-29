"""Read-only host task journal hints in exact pinned stock manager paths.

No task state, script callback, actor ownership or game logic is replaced.
Only after the original grant/state-change function completes its stock work
is the exact manager address marked dirty for the next owner frame.
"""
def task_observation_edits(engine):
    root=engine/'src/xrGame'
    files={}
    def change(path, old, new):
        p=root/path;data=files.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=old.encode().replace(b'\n',nl);repl=new.encode().replace(b'\n',nl)
        if data.count(find)!=1:
            raise SystemExit('Unexpected stock task observer source context: '+path+' '+repr(find[:70]))
        files[p]=data.replace(find,repl,1)
    change('GametaskManager.h','    vGameTasks& GetGameTasks();','''    vGameTasks& GetGameTasks();
    // Existing cache identity only: do not call the allocating stock accessor
    // when observing a canonical actor-0 registry or its absence.
    const vGameTasks* OXRMP_TaskRows() const noexcept { return m_gametasks; }''')
    change('GametaskManager.cpp','#include "GametaskManager.h"',
           '#include "GametaskManager.h"\n#include "stock_quest_events.hpp"\n#include "stock_task_party_scope.hpp"\n#include "stock_task_grant.hpp"')
    change('GametaskManager.cpp','CGameTaskManager::~CGameTaskManager()\n{',
           'CGameTaskManager::~CGameTaskManager()\n{\n    oxrmp::stock_quest::events::owner().forget(this);')
    change('GametaskManager.cpp','    t->CommitScriptHelperContents();','''    auto oxrmp_grant=oxrmp::stock_task_grant::begin(this,t,timeToComplete,bCheckExisting,timer_ttl);
    t->CommitScriptHelperContents();''')
    change('GametaskManager.cpp','    t->ChangeStateCallback();\n\n    return t;',
           '    t->ChangeStateCallback();\n\n    oxrmp::stock_task_grant::finish(oxrmp_grant,this,t);\n    oxrmp::stock_quest::events::owner().mark(this);\n    return t;')
    change('GametaskManager.cpp','''    if (CurrentGameUI())
        CurrentGameUI()->UpdatePda();
}

void CGameTaskManager::SetTaskState(const TASK_ID&''','''    if (CurrentGameUI())
        CurrentGameUI()->UpdatePda();
    oxrmp::stock_quest::events::owner().mark(this);
}

void CGameTaskManager::SetTaskState(const TASK_ID&''')
    change('GametaskManager.cpp','''        task->m_read = true;
    }
}

void CGameTaskManager::SetActiveTask(CGameTask* task)''','''        task->m_read = true;
        oxrmp::stock_quest::events::owner().mark(this);
    }
}

void CGameTaskManager::SetActiveTask(CGameTask* task)''')
    # The same exact stock root update runs normally. A read-only native
    # party predicate can only be borrowed while this actual root is being
    # evaluated, never during the subsequent SetTaskState/reward callback.
    change('GametaskManager.cpp','                ETaskState const state = obj.UpdateState();',
           '''                const auto oxrmp_completion=oxrmp::stock_task_grant::completion_begin(this,t,i);
                ETaskState const state = [&]() {
                    const oxrmp::stock_task_party::Scope oxrmp_stock_task(this,t,i);
                    return obj.UpdateState();
                }();''')
    change('GametaskManager.cpp','''                if ((state == eTaskStateFail) || (state == eTaskStateCompleted))
                    SetTaskState(t, state, i);''','''                if ((state == eTaskStateFail) || (state == eTaskStateCompleted))
                {
                    SetTaskState(t, state, i);
                    oxrmp::stock_task_grant::completion_finish(oxrmp_completion,this,state==eTaskStateCompleted);
                }''')
    return files

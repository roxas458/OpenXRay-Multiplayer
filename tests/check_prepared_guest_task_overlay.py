"""Exact pinned source audit of the optional inert task-manager role.
The ordinary patch must retain the stock actor-0 manager. `pinned` checks the
composed overlay from clean Git blobs without writing the engine checkout.
"""
from pathlib import Path
import argparse
import re
import subprocess
import sys
import tempfile

PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
PROJECT=Path(__file__).resolve().parents[1]

def compact(s): return re.sub(r"\s+", "", s)
def body(text, signature):
    start=text.index("{",text.index(signature)+len(signature))
    depth=1
    for end in range(start+1,len(text)):
        depth+=(text[end]=="{")-(text[end]=="}")
        if depth==0: return text[start+1:end]
    raise AssertionError(f"unterminated {signature}")
def strip_comments(s):
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", s, flags=re.S)

def ordinary(h,cpp,level):
    assert all("m_oxrmp_guest_frontend" not in t and "PreparedFrontendTag" not in t for t in (h,cpp,level))
    assert "prepared_guest_task_role.inc" not in level
    constructor=body(cpp,"CGameTaskManager::CGameTaskManager()")
    assert "m_gameTaskXml.Load(" in constructor and "registry().init(0)" in constructor and "g_active_task_id" in constructor
    assert "m_game_task_manager = xr_new<CGameTaskManager>();" in level

def fixture(h,cpp,level):
    assert "const bool m_oxrmp_guest_frontend = false;" in h and "const vGameTasks m_oxrmp_guest_rows{};" in h
    assert "return m_oxrmp_guest_frontend ? &m_oxrmp_guest_rows : m_gametasks;" in h
    assert "if (!m_oxrmp_guest_frontend) m_flags.set(eMultipleTasks, allow);" in h
    assert "if (!m_oxrmp_guest_frontend) m_gametasks = NULL;" in h
    assert compact(strip_comments(body(h,"void CleanupTasks() const"))).startswith("if(m_oxrmp_guest_frontend)return;")
    name="CGameTaskManager::CGameTaskManager(oxrmp::guest_task::PreparedFrontendTag) noexcept"
    initializer=cpp[cpp.index(name):cpp.index("{",cpp.index(name))]
    for value in ("m_gametasks_wrapper(nullptr)","m_gametasks(nullptr)","m_actual_frame(0)","m_oxrmp_guest_frontend(true)"):
        assert value in initializer
    assert compact(strip_comments(body(cpp,name)))=="m_flags.zero();"
    # Every mutable or native task lookup path is guarded before the first
    # stock statement, including the borrowed pointer overloads and map UI.
    methods={
        "CGameTaskManager::~CGameTaskManager()":"return;",
        "vGameTasks& CGameTaskManager::GetGameTasks()":"std::abort();",
        "CGameTaskManager::HasGameTask(const TASK_ID&":"returnnullptr;",
        "CGameTaskManager::GiveGameTaskToActor(const TASK_ID&":"returnnullptr;",
        "CGameTaskManager::GiveGameTaskToActor(CGameTask*":"returnnullptr;",
        "CGameTaskManager::SetTaskState(CGameTask*":"return;",
        "CGameTaskManager::SetTaskState(const TASK_ID&":"return;",
        "CGameTaskManager::UpdateTasks()":"return;",
        "CGameTaskManager::UpdateActiveTask()":"return;",
        "CGameTaskManager::ActiveTask(ETaskType":"returnnullptr;",
        "CGameTaskManager::SetActiveTask(CGameTask* task,":"return;",
        "CGameTaskManager::SetActiveTask(CGameTask* task)":"return;",
        "CGameTaskManager::MapLocationRelcase(":"return;",
        "CGameTaskManager::HasGameTask(const CMapLocation*":"returnnullptr;",
        "CGameTaskManager::IterateGet(":"returnnullptr;",
        "CGameTaskManager::GetTaskIndex(":"return0;",
        "CGameTaskManager::GetTaskCount(":"return0;",
        "CGameTaskManager::DumpTasks()":"return;",
    }
    for signature,result in methods.items():
        assert compact(strip_comments(body(cpp,signature))).startswith("if(m_oxrmp_guest_frontend)"+result),signature
    assert cpp.count("stock_quest::events::owner().mark(this)")==3 # grant, state and selection hints retained
    constructor=body(level,"CLevel::CLevel()")
    assert constructor.index("guest_task::detail::Scope::consume()")<constructor.index("g_bDebugEvents =")<constructor.index("m_game_task_manager =")
    assert "guest_task::Decision::refused" in constructor and "g_pGameLevel!=this || g_actor" in constructor
    assert "xr_new<CGameTaskManager>(oxrmp::guest_task::PreparedFrontendTag{})" in constructor
    assert "else\n            m_game_task_manager = xr_new<CGameTaskManager>();" in constructor
    assert "prepared_guest_task_role.inc" in level
    native=(PROJECT/"adapters/openxray16/prepared_guest_task_role.inc").read_text(encoding='utf-8-sig')
    assert "!GEnv.isDedicatedServer&&!g_pGameLevel&&!g_actor&&prepared.matches(seed)" in compact(native)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture","pinned"),required=True)
    a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    names=("GametaskManager.h","GametaskManager.cpp","Level.cpp")
    def texts(root):return tuple((root/"src/xrGame"/n).read_text(encoding="utf-8-sig") for n in names)
    if a.mode=="default":ordinary(*texts(a.engine))
    elif a.mode=="fixture":fixture(*texts(a.engine))
    else:
        sys.path.insert(0,str(PROJECT/"tools"))
        from patch_task_observation import task_observation_edits
        import patch_prepared_guest_tasks as role
        with tempfile.TemporaryDirectory() as t:
            temp=Path(t);root=temp/"src/xrGame";root.mkdir(parents=True)
            for name in names:
                (root/name).write_bytes(subprocess.check_output(["git","-C",str(a.engine),"show",PIN+":src/xrGame/"+name]))
            images=task_observation_edits(temp)
            for path,data in images.items():path.write_bytes(data)
            # Same Level include anchor as the standard patch, then only the
            # optional role helper. No original checkout file is changed.
            level=(root/"Level.cpp").read_bytes();nl=b'\r\n' if b'\r\n' in level else b'\n'
            level=level.replace(b'#include "Actor.h"',b'#include "Actor.h"'+nl+b'#include "runtime_impl.hpp"',1)
            (root/"Level.cpp").write_bytes(level)
            default=texts(temp);ordinary(*default)
            for path,data in role.manager_edits(temp,images).items():path.write_bytes(data)
            (root/"Level.cpp").write_bytes(role.level(level))
            changed=texts(temp);fixture(*changed)
            assert body(default[1],"CGameTaskManager::CGameTaskManager()") == body(changed[1],"CGameTaskManager::CGameTaskManager()")
    print("PREPARED_GUEST_TASK_OVERLAY_OK",a.mode,"no stock story/task/UI mutation in prepared role")

if __name__=="__main__": main()

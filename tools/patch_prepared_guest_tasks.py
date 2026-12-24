"""Optional matched full-kit task-manager role for an unadmitted guest Level.
The ordinary stock path is unchanged. No task, UI, actor or Game is installed.
"""
def change(data, old, new, label):
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    old=old.encode().replace(b'\n',nl);new=new.encode().replace(b'\n',nl)
    if data.count(old)!=1:
        raise SystemExit('Unexpected prepared task role context: '+label)
    return data.replace(old,new,1)

def manager_edits(engine, prior):
    """Compose ONLY with the already validated stock observation edits."""
    root=engine/'src/xrGame';header=root/'GametaskManager.h';source=root/'GametaskManager.cpp'
    if header not in prior or source not in prior:
        raise SystemExit('Prepared task role requires stock task observer patch images')
    h=prior[header];s=prior[source]
    h=change(h,'#include "Common/object_interfaces.h"', '#include "Common/object_interfaces.h"\n#include "prepared_guest_task_role.hpp"','explicit role type')
    h=change(h,'    u32 m_actual_frame;', '''    u32 m_actual_frame;
    // Immutable prepared-only role. No native task is ever constructed in
    // this instance. Even the empty query vector is private and const.
    const bool m_oxrmp_guest_frontend = false;
    const vGameTasks m_oxrmp_guest_rows{};''','per-instance immutable role')
    h=change(h,'    CGameTaskManager();','''    CGameTaskManager();
    explicit CGameTaskManager(oxrmp::guest_task::PreparedFrontendTag) noexcept;
    bool OXRMP_IsGuestFrontend() const noexcept { return m_oxrmp_guest_frontend; }''','optional inert manager constructor')
    h=change(h,'    void AllowMultipleTask(bool allow) { m_flags.set(eMultipleTasks, allow); }','    void AllowMultipleTask(bool allow) { if (!m_oxrmp_guest_frontend) m_flags.set(eMultipleTasks, allow); }','legacy task option guard')
    h=change(h,'    void CleanupTasks() const\n    {','    void CleanupTasks() const\n    {\n        if (m_oxrmp_guest_frontend) return;','global active ID cleanup guard')
    h=change(h,'    const vGameTasks* OXRMP_TaskRows() const noexcept { return m_gametasks; }','    const vGameTasks* OXRMP_TaskRows() const noexcept { return m_oxrmp_guest_frontend ? &m_oxrmp_guest_rows : m_gametasks; }','const empty rows distinct from stock cache')
    h=change(h,'    void ResetStorage() { m_gametasks = NULL; };','    void ResetStorage() { if (!m_oxrmp_guest_frontend) m_gametasks = NULL; };','storage reset guard')
    s=change(s,'#include "stock_quest_events.hpp"','#include "stock_quest_events.hpp"\n#include <cstdlib>','mutable rows fail closed')
    s=change(s,'CGameTaskManager::~CGameTaskManager()\n{', '''CGameTaskManager::CGameTaskManager(oxrmp::guest_task::PreparedFrontendTag) noexcept
    : m_gametasks_wrapper(nullptr), m_gametasks(nullptr), m_actual_frame(0), m_oxrmp_guest_frontend(true)
{
    // No story registry wrapper, XML load or stale global active task IDs.
    m_flags.zero();
}

CGameTaskManager::~CGameTaskManager()
{
    if (m_oxrmp_guest_frontend) return;''','inert ctor/dtor do not access singleton story data')
    def guard(signature,result):
        nonlocal s
        old=signature+'\n{'
        stmt='    if (m_oxrmp_guest_frontend) '+result
        s=change(s,old,old+'\n'+stmt,signature.split('\n')[0])
    # The stock accessor returns a MUTABLE reference. No stable empty mutable
    # vector may escape the guest; read-only rows use OXRMP_TaskRows instead.
    guard('vGameTasks& CGameTaskManager::GetGameTasks()','std::abort();')
    guard('CGameTask* CGameTaskManager::HasGameTask(const TASK_ID& id, bool only_inprocess)','return nullptr;')
    guard('''CGameTask* CGameTaskManager::GiveGameTaskToActor(const TASK_ID& id,
    u32 timeToComplete, bool bCheckExisting /*= true*/, u32 timer_ttl /*= 0*/)''','return nullptr;')
    guard('CGameTask* CGameTaskManager::GiveGameTaskToActor(CGameTask* t, u32 timeToComplete, bool bCheckExisting, u32 timer_ttl)','return nullptr;')
    guard('void CGameTaskManager::SetTaskState(CGameTask* task, ETaskState state, TASK_OBJECTIVE_ID objective_id /*= ROOT_TASK_OBJECTIVE*/)','return;')
    guard('void CGameTaskManager::SetTaskState(const TASK_ID& id, ETaskState state, TASK_OBJECTIVE_ID objective_id /*= ROOT_TASK_OBJECTIVE*/)','return;')
    guard('void CGameTaskManager::UpdateTasks()','return;')
    guard('void CGameTaskManager::UpdateActiveTask()','return;')
    guard('CGameTask* CGameTaskManager::ActiveTask(ETaskType type)','return nullptr;')
    guard('void CGameTaskManager::SetActiveTask(CGameTask* task, TASK_OBJECTIVE_ID objective_id)','return;')
    guard('void CGameTaskManager::SetActiveTask(CGameTask* task)','return;')
    guard('void CGameTaskManager::MapLocationRelcase(CMapLocation* ml)','return;')
    guard('CGameTask* CGameTaskManager::HasGameTask(const CMapLocation* ml, bool only_inprocess)','return nullptr;')
    guard('CGameTask* CGameTaskManager::IterateGet(CGameTask* t, ETaskState state, ETaskType type, bool bForward)','return nullptr;')
    guard('u32 CGameTaskManager::GetTaskIndex(CGameTask* t, ETaskState state, ETaskType type)','return 0;')
    guard('u32 CGameTaskManager::GetTaskCount(ETaskState state, ETaskType type)','return 0;')
    guard('void CGameTaskManager::DumpTasks()','return;')
    return {header:h,source:s}

def level(data):
    # Already composed with standard Level patch/authority guards. The role
    # token MUST have been armed in the empty native context before the Level
    # factory and IGame_Level base ctor. Never infer from Server or g_actor.
    data=change(data,'#include "runtime_impl.hpp"','#include "runtime_impl.hpp"\n#include "prepared_guest_task_role.inc"','native pre-Level token definition')
    data=change(data,'    g_bDebugEvents = strstr(Core.Params, "-debug_ge") != nullptr;', '''    const auto oxrmp_task_role=oxrmp::guest_task::detail::Scope::consume();
    if (oxrmp_task_role==oxrmp::guest_task::Decision::refused ||
        (oxrmp_task_role==oxrmp::guest_task::Decision::prepared_frontend &&
            (GEnv.isDedicatedServer || g_pGameLevel!=this || g_actor))) std::abort();
    g_bDebugEvents = strstr(Core.Params, "-debug_ge") != nullptr;''','consume token at Level construction entry')
    data=change(data,'        m_game_task_manager = xr_new<CGameTaskManager>();', '''        if (oxrmp_task_role==oxrmp::guest_task::Decision::prepared_frontend)
            m_game_task_manager = xr_new<CGameTaskManager>(oxrmp::guest_task::PreparedFrontendTag{});
        else
            m_game_task_manager = xr_new<CGameTaskManager>();''','inert vs unchanged ordinary task manager construction')
    return data

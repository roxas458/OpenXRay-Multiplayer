// Optional matched full-kit fixture: actual pinned native CGameTaskManager
// objects, no Level/Game/HUD/ALife, Lua, actor or quest allocation. The scope
// gate itself is tested portably before any real Level is constructed.
#include "StdAfx.h"
#include "GameTask.h"
#include "Actor.h"
#include "ai_space.h"
#include "GametaskManager.h"
#include "prepared_guest_task_role.hpp"
#include <cstdio>
#include <cstring>
#ifndef OXRMP_PREPARED_GUEST_GAME_CONTEXT
#error This fixture requires the matched prepared guest Game context build
#endif
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native inert manager %d: %s\n",__LINE__,#x);return 1;}}while(false)
using oxrmp::guest_task::PreparedFrontendTag;
namespace {
int run(){
    // Same exact owner-scope decision used by the optional Level constructor;
    // no Level is created in this fixture. A failed prepared request cannot
    // select the stock manager, even when actor0 selection is already stale.
    const oxrmp::guest_game::ClockSample clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.f,12.f,821,-1,1,1,3,false};
    const oxrmp::guest_game::Seed guest{17,800,clock};
    using Scope=oxrmp::guest_task::detail::Scope;using Decision=oxrmp::guest_task::Decision;
    {
        Scope invalid(guest,false);CHECK(!invalid.ready()&&Scope::consume()==Decision::refused);
    }
    {
        auto story=guest;story.actor=0;Scope wrong(story,true);CHECK(!wrong.ready()&&Scope::consume()==Decision::refused);
    }
    {
        Scope exact(guest,true);CHECK(exact.ready()&&Scope::consume()==Decision::prepared_frontend&&exact.consumed());
        CHECK(Scope::consume()==Decision::refused);
    }
    CHECK(Scope::consume()==Decision::stock);
    // Deliberate stale stock selection in this isolated test only. Prepared
    // construction and destruction cannot access/erase it, even with no ALife
    // or settings/XML loaded. Queries expose no stock CGameTask pointer.
    for(auto& id:g_active_task_id)id="fixture_old_story_selection";
    {
        CGameTaskManager a(PreparedFrontendTag{}),b(PreparedFrontendTag{});
        CHECK(a.OXRMP_IsGuestFrontend()&&b.OXRMP_IsGuestFrontend());
        const auto* first=a.OXRMP_TaskRows();const auto* second=b.OXRMP_TaskRows();
        CHECK(first&&second&&first!=second&&first->empty()&&second->empty());
        CHECK(a.ActualFrame()==0&&!a.ActiveTask()&&!a.ActiveTask(eTaskTypeAdditional));
        CHECK(!a.HasGameTask("fixture_old_story_selection",false)&&!a.HasGameTask(static_cast<CMapLocation*>(nullptr),true));
        CHECK(!a.GiveGameTaskToActor("must_not_load_game_tasks_xml",1000)&&!a.GiveGameTaskToActor(static_cast<CGameTask*>(nullptr),0,false,0));
        a.SetTaskState("fixture_old_story_selection",eTaskStateCompleted);
        a.SetTaskState(static_cast<CGameTask*>(nullptr),eTaskStateCompleted,ROOT_TASK_OBJECTIVE);
        a.SetActiveTask(nullptr);a.SetActiveTask(nullptr,ROOT_TASK_OBJECTIVE);
        a.AllowMultipleTask(true);a.CleanupTasks();a.ResetStorage();a.UpdateTasks();a.MapLocationRelcase(nullptr);a.DumpTasks();
        CHECK(!a.IterateGet(nullptr,eTaskStateInProgress,eTaskTypeStoryline,true));
        CHECK(!a.GetTaskIndex(nullptr,eTaskStateInProgress)&&!a.GetTaskCount(eTaskStateInProgress));
        CHECK(a.OXRMP_TaskRows()==first&&b.OXRMP_TaskRows()==second&&first->empty()&&second->empty()&&!a.ActualFrame());
        for(const auto& id:g_active_task_id)CHECK(id.size()&&!std::strcmp(id.c_str(),"fixture_old_story_selection"));
        CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space);
        // Never call mutable GetGameTasks on an inert manager: it is fail-closed
        // by construction. The source guard checks the abort precedes fallback.
    }
    for(auto& id:g_active_task_id){CHECK(id.size()&&!std::strcmp(id.c_str(),"fixture_old_story_selection"));id=nullptr;}
    return 0;
}
}
int main(){
    Memory._initialize();const auto rc=run();Memory._destroy();
    if(!rc)std::puts("NATIVE_PREPARED_GUEST_TASK_MANAGER_OK actual inert stock managers, no task store, global story selection intact");
    return rc;
}

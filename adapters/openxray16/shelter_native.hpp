#pragma once
#include "shelter_capture.hpp"
#include <algorithm>
#include "GameTask.h"
#include "GametaskManager.h"
#include "Level.h"
#include "map_location.h"
#include "map_manager.h"
#include "space_restrictor.h"
namespace oxrmp::environment_native {
struct ResolvedShelter {ShelterGuide guide;CSpaceRestrictor* target{};};
// Only callers on the actual owner-frame stack may use target. No retained
// map/quest/CSE pointer is allowed between native samples.
inline ResolvedShelter read_shelter_target() {
    CSpaceRestrictor* target=nullptr;
    // All pointers stay on the main thread and die at the end of this call.
    auto& tasks=Level().GameTaskManager().GetGameTasks();
    const auto guide=capture_shelter(tasks,[](const SGameTaskKey& row){
        auto* task=row.game_task;
        if(!task || !row.task_id.c_str() || row.task_id!=task->m_ID ||
           task->GetTaskState()!=eTaskStateInProgress || task->ActiveObjectiveIdx()>task->GetObjectivesCount(true))return false;
        const auto& objective=task->Objective(task->ActiveObjectiveIdx());
        if(objective.GetTaskState()!=eTaskStateInProgress)return false;
        const auto* spot=objective.m_map_location.c_str();
        return named_shelter(row.task_id.c_str(),spot?spot:"");
    },[&](const SGameTaskKey& row)->std::optional<std::array<std::int32_t,3>>{
        const auto* task=row.game_task;
        const auto& objective=task->Objective(task->ActiveObjectiveIdx());
        auto* spot=objective.m_linked_map_location;
        if(!spot || !objective.m_map_location.size() || objective.m_map_object_id==u16(-1))return {};
        xr_vector<CMapLocation*> registered;
        Level().MapManager().GetMapLocations(objective.m_map_location,objective.m_map_object_id,registered);
        if(std::find(registered.begin(),registered.end(),spot)==registered.end() || !spot->SpotEnabled() ||
           spot->IsUserDefined() || spot->m_owner_task_id!=task->m_ID || spot->ObjectID()!=objective.m_map_object_id)return {};
        // Resolve in this host level. A missing/offline/destroyed target still gives the
        // warning, but never a guessed coordinate or the host actor's fallback position.
        auto* object=smart_cast<CGameObject*>(Level().Objects.net_Find(objective.m_map_object_id));
        if(!object || !object->getReady() || object->getDestroy() || object->H_Parent() || !object->cast_restrictor())return {};
        const auto& p=object->Position();
        if(!g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(p))return {};
        auto point=shelter_position(p.x,p.y,p.z);
        if(point)target=object->cast_restrictor();
        return point;
    });
    // Ambiguous objective rows cannot authorize any particular restrictor.
    return {guide,guide.phase==ShelterPhase::target?target:nullptr};
}
inline ShelterGuide read_shelter(){return read_shelter_target().guide;}
}

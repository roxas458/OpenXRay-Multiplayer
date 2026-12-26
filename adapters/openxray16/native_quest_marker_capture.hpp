#pragma once
#include "oxrmp/native_quest_markers.hpp"
#include "journal_capture.hpp"
#include "map_manager.h"
#include "map_location.h"
#include <cmath>
#include <map>
#include <set>

namespace oxrmp::stock_quest {
// Level's owner-frame runtime runs in FrameMove/seqFrame, before the stock
// seqParallel map update is launched. The previous parallel task is joined
// before the next FrameMove. Never dereference a task's possibly retired
// linked marker until the exact initialized MapManager roster proves it.
inline std::optional<native_quest_markers::Source> capture_quest_markers(const vGameTasks& tasks,const JournalBook& book){
    namespace qm=native_quest_markers;
    if(GEnv.isDedicatedServer||book.omitted||!valid_journal(book)||tasks.size()>journal_rows_max)return {};
    const auto& manager=Level().MapManager();const auto* roster=manager.OXRMP_MapLocationRows();
    if(!roster||roster->size()>8192||manager.OXRMP_MapDeferredDestroy().size()>8192)return {};
    std::map<const CMapLocation*,const SLocationKey*> locations;
    for(const auto& row:*roster)if(!row.location||!locations.emplace(row.location,&row).second)return {};
    std::set<const CMapLocation*> deferred;
    for(const auto* spot:manager.OXRMP_MapDeferredDestroy())if(!spot||!deferred.insert(spot).second)return {};
    std::map<std::pair<std::uint64_t,std::uint64_t>,std::uint16_t> ordinals;
    std::map<std::pair<JournalKey,std::uint16_t>,const SGameTaskObjective*> objectives;
    std::map<const CMapLocation*,unsigned> refs;
    std::set<const CGameTask*> roots;
    std::map<JournalKey,const CGameTask*> keyed;
    for(const auto& entry:tasks){
        const auto* t=entry.game_task;
        if(!t||!entry.task_id.c_str()||entry.task_id!=t->m_ID||!roots.insert(t).second)return {};
        JournalKey key{journal_capture::content(t->m_ID.c_str()),t->m_ReceiveTime,0};if(!key.task)return {};
        key.occurrence=ordinals[{key.task,key.received}]++;
        if(!keyed.emplace(key,t).second)return {};
        const auto count=std::size_t(t->GetObjectivesCount(true))+1;
        if(count>journal_rows_max-objectives.size())return {};
        for(std::size_t i=0;i<count;++i){
            const auto idx=static_cast<TASK_OBJECTIVE_ID>(i);
            const auto& objective=t->Objective(idx);
            if(!objectives.emplace(std::make_pair(key,std::uint16_t(i)),&objective).second)return {};
            if(objective.m_linked_map_location)++refs[objective.m_linked_map_location];
        }
    }
    if(objectives.size()!=book.rows.size())return {};
    const auto* graph=ai().get_game_graph();if(!graph)return {};
    const auto& levels=graph->header().levels();
    qm::Source source;std::vector<std::pair<bool,qm::Row>> verified;
    for(const auto& row:book.rows){
        const auto found=objectives.find({row.key,row.objective});const auto root=keyed.find(row.key);
        if(found==objectives.end()||root==keyed.end())return {};
        const auto& objective=*found->second;const auto* task=root->second;
        QuestPhase phase;if(!campaign_native::task_phase(objective.GetTaskState(),phase)||phase!=row.phase)return {};
        if(row.phase!=QuestPhase::active||task->GetTaskState()!=eTaskStateInProgress)continue;
        auto* spot=objective.m_linked_map_location;
        const auto registered=locations.find(spot);
        if(!spot||registered==locations.end()||refs[spot]!=1||deferred.count(spot))continue;
        const auto& native=*registered->second;
        if(!native.actual||native.object_id!=objective.m_map_object_id||native.spot_type!=objective.m_map_location||
           !objective.m_map_location.size()||spot->ObjectID()!=native.object_id||spot->m_owner_task_id!=task->m_ID||
           typeid(*spot)!=typeid(CMapLocation)||!spot->Serializable()||!spot->OXRMP_MapProjectionCurrent(Device.dwFrame,Device.dwTimeGlobal)||
           !spot->LevelMapSpot())continue;
        const auto* entity=ai().alife().objects().object(native.object_id,true);
        const auto* owner=spot->OXRMP_MapOwnerEntity();
        if(!owner||entity!=owner||owner->ID!=native.object_id||!owner->m_flags.test(CSE_ALifeObject::flVisibleForMap)||
           (spot->OXRMP_MapHideOffline()&&!owner->m_bOnline)||!graph->valid_vertex_id(owner->m_tGraphID))continue;
        const auto level=levels.find(graph->vertex(owner->m_tGraphID)->level_id());
        if(level==levels.end()||level->second.name()!=Level().name()||spot->GetLevelName()!=Level().name())continue;
        const auto* server=Level().Server->ID_to_entity(native.object_id);
        if((owner->m_bOnline&&!server)||(server&&server!=static_cast<const CSE_Abstract*>(owner)))continue;
        if(owner->m_bOnline){
            auto* object=smart_cast<CGameObject*>(Level().Objects.net_Find(native.object_id));
            if(!object||!object->getReady()||object->getDestroy())continue;
        }else if(Level().Objects.net_Find(native.object_id))continue;
        const auto pos=spot->GetLastPosition();
        const auto map=spot->GetPosition();
        if(!std::isfinite(pos.x)||!std::isfinite(pos.y)||!std::isfinite(pos.z)||map.x!=pos.x||map.y!=pos.z||
           !Level().ObjectSpace.GetBoundingVolume().contains(pos)||std::abs(pos.x)>1000000.f||std::abs(pos.z)>1000000.f)continue;
        verified.push_back({row.selected,{row.key,row.objective,
            std::int32_t(std::llround(double(pos.x)*100)),std::int32_t(std::llround(double(pos.z)*100))}});
    }
    std::stable_partition(verified.begin(),verified.end(),[](const auto& r){return r.first;});
    for(const auto& r:verified){if(source.rows.size()==qm::max_rows){++source.omitted;continue;}source.rows.push_back(r.second);}
    std::sort(source.rows.begin(),source.rows.end(),[](const auto& a,const auto& b){return a.identity()<b.identity();});
    return qm::matches(book,source)?std::optional<qm::Source>(std::move(source)):std::nullopt;
}
}

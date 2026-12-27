#pragma once
#include "stock_task_party_scope.hpp"
#include "stock_task_party_script.hpp"
#include "runtime_api.hpp"
#include "GameTask.h"
#include "GametaskManager.h"
#include "script_game_object.h"
#include "stock_quest_witness.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_shelter_native.hpp"
#include "managed_sleep_zone.hpp"
#include "xrPhysics/IPHWorld.h"
#include "alife_graph_registry.h"
#include "alife_registry_wrappers.h"
#endif

namespace oxrmp::stock_task_party {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace detail {
inline bool exact_original_callsite()noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        string_path objects{},manager{};
        if(!FS.update_path(objects,"$game_scripts$","task_objects.script",false)||!FS.update_path(manager,"$game_scripts$","task_manager.script",false))return false;
        const std::string object_source=std::string("@")+objects,manager_source=std::string("@")+manager;
        bool inner=false;
        for(int depth=0;depth<16;++depth){
            lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
            if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;
            if(!std::strcmp(frame.what,"C"))continue;
            if(!inner){
                if(object_source!=frame.source||frame.currentline!=party_query_line||frame.linedefined!=159)return false;
                inner=true;continue;
            }
            // Genuine original CRandomTask task_complete/task_fail -> check_task,
            // never a reused caller from a scripted NPC or frontend.
            return manager_source==frame.source&&((frame.linedefined==54&&frame.currentline==59)||(frame.linedefined==69&&frame.currentline==74));
        }
        return false;
    }catch(...){return false;}
}
inline bool owner_ready()noexcept{
    return managed_shelter_native::original_surge_host_ready()&&!party_rollback::recovery_required();
}
inline bool root_current(const Scope& scope,const Rule& rule,const CGameTask* root){
    if(!root||root!=scope.task||scope.manager!=&Level().GameTaskManager()||!g_ai_space||!ai().get_alife()||
       !root->m_ID.c_str()||rule.task!=root->m_ID.c_str()||rule.level!=Level().name().c_str()||
       root->GetTaskState()!=eTaskStateInProgress||root->GetTaskType()!=eTaskTypeAdditional||root->GetObjectivesCount()!=1||
       root->m_ReceiveTime!=root->m_TimeToComplete||!root->OXRMP_TypedCompleteInfos().empty()||!root->OXRMP_TypedFailInfos().empty()||
       !root->OXRMP_TypedCompleteEffects().empty()||!root->OXRMP_TypedFailEffects().empty())return false;
    for(unsigned n=0;n<4;++n){
        const auto& names=root->OXRMP_PassiveScriptNames(n);
        if(n<2){
            if(names.size()!=1||root->OXRMP_PassiveFunctorCount(n)!=1||!names[0].c_str()||
               std::string_view(names[0].c_str())!=(n==0?"task_manager.task_complete":"task_manager.task_fail"))return false;
        }else if(!names.empty()||root->OXRMP_PassiveFunctorCount(n))return false;
    }
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    if(!rows||rows!=scope.manager->OXRMP_TaskRows()||rows->size()>journal_rows_max)return false;
    unsigned found=0;
    for(const auto& row:*rows){if(!row.game_task)return false;
        if(row.game_task==root)++found;
        else if(row.game_task->GetTaskState()==eTaskStateInProgress&&row.game_task->m_ID==root->m_ID)return false;}
    return found==1;
}
inline bool zone_current(CSpaceRestrictor& zone,const Rule& rule){
    if(!zone.cName().c_str()||rule.zone!=zone.cName().c_str()||!managed_shelter_native::owned(zone))return false;
    const auto* cse=dynamic_cast<const CSE_ALifeSpaceRestrictor*>(Level().Server->ID_to_entity(zone.ID()));
    if(!cse||!cse->name_replace()||rule.zone!=cse->name_replace()||Level().Objects.o_count()>8192)return false;
    unsigned count=0;
    for(u32 n=0;n<Level().Objects.o_count();++n){
        const auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));
        if(obj&&obj->cName().c_str()&&rule.zone==obj->cName().c_str()){if(obj!=&zone)return false;++count;}}
    return count==1;
}
}
#endif
inline bool party_zone(CGameTask* task,const char* id,const CScriptGameObject* script_zone)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!task||!id||!script_zone||!detail::owner_ready()||!detail::exact_original_callsite())return false;
        const auto* current=Scope::current();if(!current||current->task!=task)return false;
        const auto* selected=rule(id);if(!selected||!detail::root_current(*current,*selected,task))return false;
        auto* target=dynamic_cast<CSpaceRestrictor*>(&script_zone->object());
        if(!target||target->OXRMP_ExistingLuaGameObject()!=script_zone||!detail::zone_current(*target,*selected))return false;
        const auto native_id=target->ID();const auto born=target->spawn_time();const auto* entity=Level().Server->ID_to_entity(native_id);
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto epoch=native::connection_epoch();
        const auto world=native::ground_generation();const auto host_position=story->Position();
        if(!_valid(host_position)||!entity||!scene||!world||!epoch)return false;
        const auto still=[&]{return detail::owner_ready()&&Scope::current()==current&&detail::root_current(*current,*selected,task)&&
            g_pGameLevel==scene&&g_actor==story&&native::connection_epoch()==epoch&&native::ground_generation()==world&&
            managed_sleep_zone::detail::same_position(story->Position(),host_position)&&Level().Objects.net_Find(native_id)==target&&
            Level().Server->ID_to_entity(native_id)==entity&&target->spawn_time()==born&&detail::zone_current(*target,*selected);};
        if(!still()||!physics_world())return false;
        const auto step=physics_world()->StepsNum();bool any=false,malformed=false;unsigned visited=0;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
               !native_guest_actor::valid(pose)||pose.world!=world||guest.ID()!=pose.id||cse.ID!=pose.id||&guest==story||guest.spatial.node_ptr||
               guest.getDestroy()||!guest.g_Alive()||!cse.g_Alive()||!solved.step||solved.step!=step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||
               !managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
            // Exact stock CScriptGameObject::inside(position) sphere, not
            // a peer position, distance threshold, or arbitrary zone ID.
            any=managed_sleep_zone::detail::inside(*target,guest.Position())||any;
        };
        bool complete=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(native_guest_host_runtime::remote_manual_load_required()){
            if(!native_guest_host_runtime::runtime().idle())return false;
            complete=native_guest_host_runtime::remote_pending::native_owner().visit_zone_party(
                [&](native_guest::Registry&,const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){inspect(guest,cse,lease,pose,solved,true);});
        }else
#endif
        complete=native_guest_host_runtime::visit_managed_sensory_party(inspect);
        return complete&&!malformed&&visited&&any&&still()&&physics_world()->StepsNum()==step;
    }catch(...){return false;}
#else
    (void)task;(void)id;(void)script_zone;return false;
#endif
}
}

// Original CoP path: mounted LTX scheduler -> xr_effects.give_task ->
// CRandomTask.give_task -> CGeneralTask.give_task -> stock native manager.
// Strict local observation only; do not invoke the Lua task manager.
#include "stock_task_grant.hpp"
#include "stock_task_grant_index.hpp"
#include "stock_task_grant_row.hpp"
#include "stock_task_completion_source.hpp"
#include "stock_task_completion_predicates_native.hpp"
#include "stock_task_shared_effect_native.hpp"
#include "stock_task_party_script_native.hpp"
#include "cop_world_supply_script.hpp"
#include "private_route_hooks.hpp"
#include "GameTask.h"
#include "GametaskManager.h"
#include "alife_registry_wrappers.h"
#include <lua.hpp>
namespace oxrmp::stock_task_grant {
namespace {
// Owner-supplied original source fingerprint only; no retail script text.
inline constexpr stock_task_party::Pin effect_pin{92841,
    {{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}},UINT64_C(0x67fd981c414a29b0)};
bool sources_current(){
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
       !original_surge_task::cop_resource("$game_scripts$","task_objects.script",stock_task_party::objects_pin))return false;
    for(const auto& dependency:stock_task_party::dependencies)
        if(!original_surge_task::cop_resource(dependency.alias,dependency.path,dependency.pin))return false;
    return original_surge_task::cop_resource("$game_scripts$","xr_effects.script",effect_pin);
}
bool stack_text(lua_State* vm,int at,std::string_view expected){
    std::size_t n{};
    const auto* value=lua_type(vm,at)==LUA_TSTRING?lua_tolstring(vm,at,&n):nullptr;
    return value&&std::string_view(value,n)==expected;
}
bool local_string(lua_State* vm,lua_Debug& frame,const char* name,std::string_view expected){
    unsigned matches{};
    for(int i=1;i<48;++i){
        const auto* key=lua_getlocal(vm,&frame,i);
        if(!key)return matches==1;
        const bool same=std::strcmp(key,name)==0;
        const bool valid=!same||stack_text(vm,-1,expected);
        lua_pop(vm,1);if(!valid)return false;if(same)++matches;
    }
    return false;
}
bool effect_local(lua_State* vm,lua_Debug& frame,std::string_view expected){
    unsigned matches{};
    for(int i=1;i<48;++i){
        const auto* key=lua_getlocal(vm,&frame,i);
        if(!key)return matches==1;
        if(std::strcmp(key,"p")==0){
            ++matches;
            if(!lua_istable(vm,-1)){lua_pop(vm,1);return false;}
            lua_rawgeti(vm,-1,1);const bool valid=stack_text(vm,-1,expected);
            lua_pop(vm,1);if(!valid){lua_pop(vm,1);return false;}
        }
        lua_pop(vm,1);
    }
    return false;
}
bool callsite(std::string_view id){
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS)return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,8))return false;
    string_path objects{},manager{},effects{};
    if(!FS.update_path(objects,"$game_scripts$","task_objects.script",false)||
       !FS.update_path(manager,"$game_scripts$","task_manager.script",false)||
       !FS.update_path(effects,"$game_scripts$","xr_effects.script",false))return false;
    const std::string a=std::string("@")+objects,b=std::string("@")+manager,c=std::string("@")+effects;
    unsigned depth_seen=0;
    for(int depth=0;depth<16;++depth){
        lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;
        if(!std::strcmp(frame.what,"C"))continue;
        if(depth_seen==0){
            if(!(a==frame.source&&frame.linedefined==120&&frame.currentline==155&&frame.lastlinedefined==157))return false;
        }else if(depth_seen==1){
            if(!(b==frame.source&&frame.linedefined==43&&frame.currentline==51&&frame.lastlinedefined==52&&local_string(vm,frame,"task_id",id)))return false;
        }else return c==frame.source&&frame.linedefined==1608&&frame.currentline==1612&&frame.lastlinedefined==1613&&effect_local(vm,frame,id);
        ++depth_seen;
    }
    return false;
}
std::optional<Scope> current_scope(CGameTaskManager* manager){
    const auto c=stock_quest::canonical_context();
    if(!c||!manager||manager!=&Level().GameTaskManager())return {};
    const auto history=party_rollback::impl::native_reader_world();
    Scope s{*c,manager,history.scene,history.load};
    return s.valid()?std::optional<Scope>(s):std::nullopt;
}
std::optional<Snapshot> snapshot(CGameTaskManager* manager){
    const auto scope=current_scope(manager);if(!scope)return {};
    const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    const auto* rows=stock_quest::owner_rows(registry);
    if(&registry!=scope->story.registry||rows!=manager->OXRMP_TaskRows()||(rows&&rows->size()>65535))return {};
    Snapshot out{*scope,{}};
    if(rows){
        out.roots.reserve(rows->size());
        for(const auto& row:*rows){
            const auto* t=row.game_task;
            if(!t||row.task_id!=t->m_ID||!t->m_ID.c_str())return {};
            QuestPhase phase{};
            switch(t->GetTaskState()){
                case eTaskStateInProgress:phase=QuestPhase::active;break;
                case eTaskStateCompleted:phase=QuestPhase::completed;break;
                case eTaskStateFail:phase=QuestPhase::failed;break;
                default:return {};
            }
            out.roots.push_back({t->m_ID.c_str(),t,t->m_ReceiveTime,phase});
        }
    }
    return out.valid()?std::optional<Snapshot>(std::move(out)):std::nullopt;
}
bool exact_script_root(const CGameTask& task){
    if(task.GetObjectivesCount(false)!=1||(task.GetTaskType()!=eTaskTypeStoryline&&task.GetTaskType()!=eTaskTypeAdditional)||
       !task.OXRMP_TypedCompleteInfos().empty()||!task.OXRMP_TypedFailInfos().empty()||
       !task.OXRMP_TypedCompleteEffects().empty()||!task.OXRMP_TypedFailEffects().empty())return false;
    for(unsigned n=0;n<4;++n){
        const auto& names=task.OXRMP_PassiveScriptNames(n);
        if(n<2){if(names.size()!=1||task.OXRMP_PassiveFunctorCount(n)!=1||!names[0].c_str()||
           std::string_view(names[0].c_str())!=(n==0?"task_manager.task_complete":"task_manager.task_fail"))return false;}
        else if(!names.empty()||task.OXRMP_PassiveFunctorCount(n))return false;
    }
    return true;
}
// The stock Lua grant assigns self.t AFTER the native GiveGameTaskToActor
// call returns. Therefore native commit alone proves the root exists, but
// a receipt may be consumed only after the actual manager row owns it.
// Inspect the existing original task manager upvalue and raw members;
// never invoke its allocating getter, a task condition or a scripted action.
namespace orig=ground_native::cop_supply;
#include "stock_task_completion_shape.inc"
struct BoundRoot{const Root* root{};bool valid{};const stock_task_completion::Recipe* completion{};};
int inspect_bound(lua_State* vm){
    auto* out=static_cast<BoundRoot*>(lua_touserdata(vm,1));
    if(!out||!out->root||!lua_checkstack(vm,180)||!orig::module(vm,"task_manager"))return 0;
    const auto& wanted=*out->root;
    const int module=lua_gettop(vm);
    if(!orig::raw_member(vm,module,"get_task_manager")||!lua_isfunction(vm,-1)||lua_iscfunction(vm,-1))return 0;
    const int getter=lua_gettop(vm);
    const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"random_task"))return 0;
    const int active=lua_gettop(vm);if(lua_getupvalue(vm,getter,2))return 0;
    const auto* manager_class=orig::klass(vm,"task_manager","CRandomTask");
    if(!orig::exact_instance(vm,active,manager_class,"CRandomTask")||
       !orig::member(vm,active,"task_info")||!lua_istable(vm,-1))return 0;
    const int info=lua_gettop(vm);
    lua_pushlstring(vm,wanted.id.data(),wanted.id.size());lua_rawget(vm,info);
    const int task=lua_gettop(vm);
    const auto* task_class=orig::klass(vm,"task_objects","CGeneralTask");
    if(!orig::exact_instance(vm,task,task_class,"CGeneralTask")||!orig::member(vm,task,"id")||
       !stack_text(vm,-1,wanted.id)||!orig::member(vm,task,"status")||!stack_text(vm,-1,"selected")||
       !orig::member(vm,task,"t"))return 0;
    const int instance_index=lua_gettop(vm);
    if(lua_type(vm,instance_index)!=LUA_TUSERDATA||lua_objlen(vm,instance_index)!=sizeof(luabind::detail::object_rep))return 0;
    const auto* instance=luabind::detail::get_instance(vm,instance_index);
    if(instance&&instance->get_instance(luabind::detail::registered_class<CGameTask>::id).first==wanted.native)
        {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(out->completion&&!exact_completion_shape(vm,active,task,*out->completion))return 0;
#endif
        out->valid=true;
    }
    return 0;
}
bool manager_bound_with_completion(const Root& root,const stock_task_completion::Recipe* recipe)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!sources_current())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);BoundRoot out{&root,false,recipe};
        const auto rc=lua_cpcall(vm,inspect_bound,&out);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&out.valid;
    }catch(...){return false;}
}
bool manager_bound(const Root& root)noexcept{return manager_bound_with_completion(root,nullptr);}
Ledger& ledger(){static thread_local Ledger receipts;return receipts;}
#include "stock_task_grant_guest.inc"
#include "stock_task_completion_native.inc"
}
std::optional<Pass> begin(CGameTaskManager* manager,CGameTask* task,std::uint32_t time,bool check,std::uint32_t timer)noexcept{
    try{
        if(!task||!task->m_ID.c_str()||!key_ok(task->m_ID.c_str())||check||
           std::uint64_t(timer)*10!=time||!current_scope(manager)||!exact_script_root(*task)||
           !sources_current()||!callsite(task->m_ID.c_str()))return {};
        auto before=snapshot(manager);if(!before)return {};
        Pass pass(std::move(*before),task,task->m_ID.c_str());if(!pass.valid())return {};
        return std::optional<Pass>(std::move(pass));
    }catch(...){return {};}
}
void finish(std::optional<Pass>& pass,CGameTaskManager* manager,CGameTask* task)noexcept{
    try{
        if(!pass||task!=pass->target()||!task||!callsite(pass->id())||!sources_current())return;
        auto after=snapshot(manager);if(!after)return;
        auto actual=pass->finish(*after);
        // Only dereference the actual returned root if the canonical native
        // registry still contains that exact new instance after callbacks.
        if(actual&&exact_script_root(*task)&&ledger().publish(*actual,Clock::now())){
            stock_quest::events::owner().mark(manager); // ordinary canonical owner frame publishes the actual journal
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            observe(*actual);
#endif
        }
    }catch(...){}
}
std::optional<Cursor> current_cursor()noexcept{
    try{if(!g_pGameLevel)return {};const auto scope=current_scope(&Level().GameTaskManager());
        return scope?std::optional<Cursor>(ledger().cursor(*scope,Clock::now())):std::nullopt;}
    catch(...){return {};}
}
std::optional<Proof> consume(const Cursor& cursor,std::string_view expected)noexcept{
    try{if(!g_pGameLevel)return {};const auto actual=snapshot(&Level().GameTaskManager());
        return actual?ledger().consume(cursor,*actual,expected,Clock::now(),manager_bound):std::nullopt;}
    catch(...){return {};}
}
void arm_guest_flag(GuestClaim guest,std::string_view flag,std::uint64_t received)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        if(!guest.live()||!key_ok(flag)||!zone::owner_ready())return;
        try{arm_completion(guest,flag,received);}catch(...){} // completion diagnostics never suppress grant observation
        const auto key=original_surge_task::fingerprint(flag);
        bool supported=false;for(const auto& r:index::rules)if(r.trigger==key){supported=true;break;}
        if(!supported)return;
        const auto cursor=current_cursor();if(!cursor||!(cursor->scope.story==guest.story))return;
        const auto now=Clock::now();auto& rows=waiting();
        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const auto& q){return q.observed.empty()?!current(q,cursor->scope,now):!owner_current(q,cursor->scope,now);}),rows.end());
        for(const auto& q:rows)if(q.flag==flag&&q.received==received)return; // exact native flag edition has only one accepted writer
        if(rows.size()>=32)return;
        Waiting entry{std::move(guest),std::string(flag),received,*cursor,now,{}};
        if(current(entry,cursor->scope,now))rows.push_back(std::move(entry));
    }catch(...){}
#else
    (void)guest;(void)flag;(void)received;
#endif
}
void arm_guest_removal(GuestClaim guest,std::string_view flag,std::uint64_t received)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        if(!guest.live()||!key_ok(flag)||!zone::owner_ready())return;
        arm_completion(guest,flag,received,false);
    }catch(...){}
#else
    (void)guest;(void)flag;(void)received;
#endif
}
void guest_receipts_tick()noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        auto& rows=waiting();if(rows.empty()&&completion_pending().empty())return;
        const auto scope=g_pGameLevel?current_scope(&Level().GameTaskManager()):std::nullopt;
        prune_completion(scope);
        if(!scope||!zone::owner_ready()){rows.clear();return;}
        const auto now=Clock::now();
        for(auto it=rows.begin();it!=rows.end();){
            if(!owner_current(*it,*scope,now)){it=rows.erase(it);continue;}
            // CGeneralTask binds each self.t only after the actual native
            // GiveGameTaskToActor returns. One original effect list may
            // produce several exact roots. Consume each independently.
            for(auto root=it->observed.begin();root!=it->observed.end();){
                const auto actual=snapshot(&Level().GameTaskManager());
                const auto proof=actual?ledger().consume_exact(it->cursor,*actual,*root,now,manager_bound):std::nullopt;
                if(!proof){++root;continue;}
                stock_quest::events::owner().mark(scope->manager);
                Msg("OXRMP: stock task %s accepted for the party by peer %llu",proof->root.id.c_str(),
                    static_cast<unsigned long long>(it->guest.peer));
                root=it->observed.erase(root);
            }
            // A later original sibling effect may legitimately clear this
            // trigger. Keep already observed root receipts until settled;
            // otherwise retire stale flag editions without a fabricated task.
            if(it->observed.empty()&&!current(*it,*scope,now))it=rows.erase(it);else ++it;
        }
    }catch(...){}
#endif
}

std::uint64_t completion_begin(CGameTaskManager* manager,CGameTask* task,std::uint32_t objective)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        if(objective!=0||!task||completion_pending().empty()||!zone::owner_ready())return 0;
        const auto matched=std::find_if(completion_pending().begin(),completion_pending().end(),
            [&](const auto& p){return p.active.native==task;});
        if(matched==completion_pending().end())return 0;
        const auto actual=snapshot(manager);if(!actual||std::count(actual->roots.begin(),actual->roots.end(),matched->active)!=1||
           !completion_live(*matched,actual->scope,Clock::now())||!conditions_live(*matched)||
           (!matched->positive&&completion_info()!=matched->removed_snapshot)||
           !stock_task_shared_effect::callbacks(matched->source.completion_effects,matched->source.world_effects)||!exact_script_root(*task)||
           !manager_bound_with_completion(matched->active,&matched->source))return 0;
        return matched->serial;
    }catch(...){return 0;}
#else
    (void)manager;(void)task;(void)objective;return 0;
#endif
}
void completion_finish(std::uint64_t serial,CGameTaskManager* manager,bool completed)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    try{
        if(!serial)return;
        auto& pending=completion_pending();const auto one=std::find_if(pending.begin(),pending.end(),
            [&](const auto& p){return p.serial==serial;});
        if(one==pending.end())return;
        auto p=std::move(*one);pending.erase(one); // a root edition cannot publish twice
        if(!completed)return;
        const auto actual=snapshot(manager);if(!actual||!completion_owner_live(p,actual->scope,Clock::now()))return;
        Root finished=p.active;finished.phase=QuestPhase::completed;
        if(std::count(actual->roots.begin(),actual->roots.end(),finished)!=1)return;
        stock_quest::events::owner().mark(manager); // canonical journal, not a synthetic local task
        Msg("OXRMP: stock task %s completed for the party by peer %llu",finished.id.c_str(),
            static_cast<unsigned long long>(p.guest.peer));
    }catch(...){}
#else
    (void)serial;(void)manager;(void)completed;
#endif
}

}

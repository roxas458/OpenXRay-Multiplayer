#pragma once
#include "stock_task_party_native.hpp"
#include "stock_task_party_script_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "typed_stock_quest.hpp"
#include "guest_story_scope.hpp"
#include "party_rollback_hooks.hpp"
namespace oxrmp::stock_dynamic_reward {
using Rule=stock_task_party::RewardRule;
using Context=stock_quest::Context;
using Owner=guest_story::Scope;
namespace tq=typed_stock_quest;
namespace detail {
namespace orig=ground_native::cop_supply;
using orig::Bytes;
inline std::optional<std::string> mounted_current(const char* alias,const char* name,const stock_task_party::Pin& pin){
    if(!xr_FS||!FS.path_exist(alias)||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    string_path file{};if(!FS.update_path(file,alias,name,false))return {};
    struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.size||!in.p->pointer())return {};
    const auto* bytes=static_cast<const u8*>(in.p->pointer());const std::string_view text(reinterpret_cast<const char*>(bytes),pin.size);
    if(!stock_task_party::matches(pin,text,crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.size))))return {};
    return std::string(text);
}
inline bool plain(lua_State* vm,int table,unsigned size){
    if(!lua_istable(vm,table))return false;if(lua_getmetatable(vm,table)){lua_pop(vm,1);return false;}
    unsigned seen=0;lua_pushnil(vm);while(lua_next(vm,table)){lua_pop(vm,1);if(++seen>size){lua_pop(vm,1);return false;}}return seen==size;
}
inline bool text(lua_State* vm,int at,std::string_view value){
    std::size_t size=0;if(lua_type(vm,at)!=LUA_TSTRING)return false;const auto* actual=lua_tolstring(vm,at,&size);return actual&&value==std::string_view(actual,size);
}
inline bool field_text(lua_State* vm,int table,const char* name,std::string_view value){
    if(!orig::raw_member(vm,table,name))return false;const bool ok=text(vm,lua_gettop(vm),value);lua_pop(vm,1);return ok;
}
} // read-only source utilities are also used by the prepared guest dialogue overlay
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace detail {
struct Expected{Bytes reward,manager,helper;};
inline std::optional<Expected> expected()noexcept{
    try{
        auto source=mounted_current("$game_scripts$","task_objects.script",stock_task_party::objects_pin);
        if(!source)return {};
        for(const auto& dep:stock_task_party::dependencies)if(!original_surge_task::cop_resource(dep.alias,dep.path,dep.pin))return {};
        const auto manager=mounted_current("$game_scripts$","task_manager.script",stock_task_party::dependencies[0].pin);
        const auto dialogs=mounted_current("$game_scripts$","dialogs.script",stock_task_party::dependencies[3].pin);
        if(!manager||!dialogs)return {};
        // Compile only the mounted private body plus our independently
        // authored guard. Only the scratch closure constructor is executed.
        constexpr auto body=stock_task_party::reward_body;
        std::string reward=source->substr(body,stock_task_party::reward_body_end-body);
        reward.insert(stock_task_party::reward_end-body,stock_task_party::reward_suffix);
        reward.insert(stock_task_party::reward_begin-body,stock_task_party::reward_prefix);
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        const auto compile=[&](const std::string& code)->std::optional<Bytes>{
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_original_dynamic_reward")||lua_pcall(scratch.vm,0,1,0))return {};
            return orig::code(scratch.vm,1,0);
        };
        const auto r=compile("return function(self)"+reward);
        const auto m=compile("return function(self,p1)"+manager->substr(1544,1809-1544));
        const auto h=compile("return function(victim,num,type)"+dialogs->substr(4828,5202-4828));
        if(!r||!m||!h)return {};return Expected{*r,*m,*h};
    }catch(...){return {};}
}
inline bool row_at(lua_State* vm,int list,unsigned total,unsigned index,std::string_view section,unsigned checks,unsigned sets){
    if(!plain(vm,list,total)||!index||index>total)return false;lua_rawgeti(vm,list,int(index));const int row=lua_gettop(vm);
    if(!plain(vm,row,3)||!field_text(vm,row,"section",section)||!orig::raw_member(vm,row,"infop_check")||!plain(vm,lua_gettop(vm),checks)||
       !orig::raw_member(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),sets))return false;
    lua_pop(vm,2);return true; // leaves exact row for further read
}
inline bool exact_row(lua_State* vm,int list,std::string_view section,unsigned checks,unsigned sets){return row_at(vm,list,1,1,section,checks,sets);}
inline bool flag_shape(lua_State* vm,int row,const char* list,unsigned n,std::string_view flag,bool required){
    if(!orig::raw_member(vm,row,list))return false;lua_rawgeti(vm,lua_gettop(vm),int(n));const int check=lua_gettop(vm);
    if(!plain(vm,check,2)||!field_text(vm,check,"name",flag)||!orig::raw_member(vm,check,"required")||!lua_isboolean(vm,-1)||(lua_toboolean(vm,-1)!=0)!=required)return false;
    lua_pop(vm,3);return true;
}
inline bool positive(lua_State* vm,int row,const char* list,unsigned n,std::string_view flag){return flag_shape(vm,row,list,n,flag,true);}
inline bool reward_shape(lua_State* vm,int list,const Rule& rule){
    if(rule.absent_flag.empty())return exact_row(vm,list,rule.money_text,0,0);
    // Exact original conditional currency recipe, not an arbitrary
    // condlist or an amount chosen by the peer. Keep every other rule closed.
    return rule.absent_money&&rule.absent_money<rule.money&&
        row_at(vm,list,2,1,rule.absent_text,1,0)&&flag_shape(vm,lua_gettop(vm),"infop_check",1,rule.absent_flag,false)&&
        row_at(vm,list,2,2,rule.money_text,0,0);
}
inline bool code_is(lua_State* vm,int fn,const Bytes& actual,const char* module){
    const auto observed=orig::code(vm,fn,0);return observed&&*observed==actual&&orig::environment(vm,fn,module);
}
struct Review{const Rule* rule{};const CGameTask* root{};const CScriptGameObject* story{};const Expected* shapes{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Review*>(lua_touserdata(vm,1));if(!out||!out->rule||!out->root||!out->story||!out->shapes||!lua_checkstack(vm,180))return 0;
    const auto& rule=*out->rule;const auto& shape=*out->shapes;
    // Existing actual task_manager.random_task object. Do not invoke getter
    // (which would construct or load a task manager merely to inspect it).
    if(!orig::module(vm,"task_manager"))return 0;const int manager_module=lua_gettop(vm);
    if(!orig::raw_member(vm,manager_module,"get_task_manager")||!lua_isfunction(vm,-1)||lua_iscfunction(vm,-1))return 0;
    const int getter=lua_gettop(vm);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"random_task"))return 0;const int active=lua_gettop(vm);
    if(lua_getupvalue(vm,getter,2))return 0;
    const auto* manager_class=orig::klass(vm,"task_manager","CRandomTask");
    if(!orig::exact_instance(vm,active,manager_class,"CRandomTask")||!orig::member(vm,active,"task_complete")||
       !code_is(vm,lua_gettop(vm),shape.manager,"task_manager")||!orig::member(vm,active,"task_info")||!lua_istable(vm,-1))return 0;
    const int task_info=lua_gettop(vm);lua_pushlstring(vm,rule.task.data(),rule.task.size());lua_rawget(vm,task_info);const int task=lua_gettop(vm);
    const auto* task_class=orig::klass(vm,"task_objects","CGeneralTask");
    if(!orig::exact_instance(vm,task,task_class,"CGeneralTask")||!orig::member(vm,task,"id")||!text(vm,lua_gettop(vm),rule.task)||
       !orig::member(vm,task,"status")||!text(vm,lua_gettop(vm),"selected")||!orig::member(vm,task,"t"))return 0;
    const int task_instance=lua_gettop(vm);
    if(lua_type(vm,task_instance)!=LUA_TUSERDATA||lua_objlen(vm,task_instance)!=sizeof(luabind::detail::object_rep))return 0;
    const auto* instance=luabind::detail::get_instance(vm,task_instance);
    if(!instance||instance->get_instance(luabind::detail::registered_class<CGameTask>::id).first!=out->root)return 0;
    if(!orig::member(vm,task,"give_reward")||!code_is(vm,lua_gettop(vm),shape.reward,"task_objects"))return 0;
    if(!orig::member(vm,task,"reward_money")||!reward_shape(vm,lua_gettop(vm),rule)||
       !orig::member(vm,task,"reward_item")||!plain(vm,lua_gettop(vm),0)||!orig::member(vm,task,"condlist")||!lua_istable(vm,-1))return 0;
    lua_rawgeti(vm,lua_gettop(vm),int(rule.completion_list));
    if(!exact_row(vm,lua_gettop(vm),"complete",1,rule.completion_flag.empty()?0:1)||!positive(vm,lua_gettop(vm),"infop_check",1,rule.flag)||
       (!rule.completion_flag.empty()&&!positive(vm,lua_gettop(vm),"infop_set",1,rule.completion_flag))||!orig::member(vm,task,"on_complete"))return 0;
    // Actual stock B5 sets its canonical info through the completion row;
    // B14 sets its exact original on_complete flags, and B6/B106 have none.
    // None is rerun or fabricated by the guest payout provider.
    if(rule.on_complete==stock_task_party::RewardWorld::none){
        if(!plain(vm,lua_gettop(vm),0))return 0;
    }else{
        const unsigned count=rule.on_complete==stock_task_party::RewardWorld::b14_one?1:2;
        if(!exact_row(vm,lua_gettop(vm),"",0,count)||!positive(vm,lua_gettop(vm),"infop_set",1,"zat_b14_smart_terrain_open")||
           (count==2&&!positive(vm,lua_gettop(vm),"infop_set",2,rule.flag)))return 0;
    }
    if(!orig::module(vm,"dialogs")||!orig::raw_member(vm,lua_gettop(vm),"relocate_money")||!code_is(vm,lua_gettop(vm),shape.helper,"dialogs"))return 0;
    if(!orig::module(vm,"db")||!orig::raw_member(vm,lua_gettop(vm),"actor")||
       !stock_actor_wallet_condition::binding::exact_binding(vm,lua_gettop(vm),out->story))return 0;
    out->ok=true;return 0;
}
inline bool review(const Rule& rule,const CGameTask* root)noexcept{
    try{
        if(!root||!g_actor||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto shapes=expected();if(!shapes)return false;
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);Review out{&rule,root,g_actor->OXRMP_ExistingLuaGameObject(),&*shapes};
        const auto rc=lua_cpcall(vm,inspect,&out);lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&out.ok;
    }catch(...){return false;}
}
inline bool callsite()noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        string_path objects{},manager{};if(!FS.update_path(objects,"$game_scripts$","task_objects.script",false)||!FS.update_path(manager,"$game_scripts$","task_manager.script",false))return false;
        const std::string a=std::string("@")+objects,b=std::string("@")+manager;bool inner=false;
        for(int depth=0;depth<16;++depth){lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
            if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;if(!std::strcmp(frame.what,"C"))continue;
            if(!inner){
                if(a!=frame.source||frame.currentline!=stock_task_party::reward_query_line||frame.linedefined!=stock_task_party::reward_method_begin_line||
                   frame.lastlinedefined!=stock_task_party::reward_method_end_line)return false;
                inner=true;continue;
            }
            // Actual CRandomTask.task_complete already observed completion.
            return b==frame.source&&frame.linedefined==54&&frame.currentline==61;
        }
        return false;
    }catch(...){return false;}
}
inline bool context_current(const Context& c)noexcept{
    return c.valid()&&g_pGameLevel&&g_actor&&g_actor==c.actor&&g_actor->ID()==0&&Level().Objects.net_Find(0)==g_actor&&
        Level().Server&&g_ai_space&&ai().get_alife()&&native::is_host()&&native::shared_campaign()&&native::session_ready()&&
        native::connection_epoch()==c.epoch&&native::campaign_level()==c.level&&native::ground_generation()==c.generation;
}
inline bool exact_root(const CGameTask& root,const Rule& rule,std::uint64_t received){
    if(!root.m_ID.c_str()||rule.task!=root.m_ID.c_str()||root.m_ReceiveTime!=received||root.GetObjectivesCount()!=1||
       root.GetTaskType()!=eTaskTypeAdditional||root.m_ReceiveTime!=root.m_TimeToComplete||!root.OXRMP_TypedCompleteInfos().empty()||
       !root.OXRMP_TypedFailInfos().empty()||!root.OXRMP_TypedCompleteEffects().empty()||!root.OXRMP_TypedFailEffects().empty())return false;
    for(unsigned n=0;n<4;++n){const auto& names=root.OXRMP_PassiveScriptNames(n);
        if(n<2){if(names.size()!=1||root.OXRMP_PassiveFunctorCount(n)!=1||!names[0].c_str()||
           std::string_view(names[0].c_str())!=(n==0?"task_manager.task_complete":"task_manager.task_fail"))return false;}
        else if(!names.empty()||root.OXRMP_PassiveFunctorCount(n))return false;}
    return true;
}
inline const vGameTasks* rows(const Context& c){
    if(!context_current(c))return nullptr;const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
    if(&registry!=c.registry)return nullptr;const auto* actual=stock_quest::owner_rows(registry);
    return actual&&actual==Level().GameTaskManager().OXRMP_TaskRows()&&actual->size()<=journal_rows_max?actual:nullptr;
}
}
struct Plan{const Rule* rule{};Context context;JournalKey key;CGameTask* root{};Owner owner;tq::Scope contact;std::uint64_t load{};
    std::uint32_t earned_money{}; // actual stock chosen amount, never an early guest estimate
};
enum class Phase{waiting,earned,faulted};
struct Claim{Plan plan;Phase phase=Phase::waiting;std::uint32_t frames{},last_frame{};};
inline std::optional<Claim>& claim(){static std::optional<Claim> value;return value;}
inline bool pending()noexcept{return claim().has_value();}
inline bool faulted()noexcept{return claim()&&claim()->phase==Phase::faulted;}
inline std::optional<ETaskState> phase(const Plan& p){
    if(!p.rule||!p.root||!p.load||managed_scripted_emission::native_load_serial()!=p.load||!detail::context_current(p.context)||
       p.rule->level!=Level().name().c_str())return {};
    const auto* rows=detail::rows(p.context);if(!rows)return {};const CGameTask* exact=nullptr;
    for(const auto& row:*rows){if(!row.game_task)return {};
        if(row.game_task==p.root){if(exact||row.task_id!=row.game_task->m_ID)return {};exact=row.game_task;}}
    if(!exact||!detail::exact_root(*exact,*p.rule,p.key.received))return {};return exact->GetTaskState();
}
struct Selection{bool relevant{},ambiguous{};const Rule* rule{};JournalKey key{};CGameTask* root{};};
inline Selection select(std::string_view flag,const stock_quest::View& view){
    Selection selected;if(!stock_task_party::reward_flag(flag))return selected;selected.relevant=true;
    const auto* rows=detail::rows(view.context);if(!rows){selected.ambiguous=true;return selected;}
    for(const auto& row:*rows){
        if(!row.game_task||!row.game_task->m_ID.c_str()){selected.ambiguous=true;return selected;}
        if(row.game_task->GetTaskState()!=eTaskStateInProgress)continue;
        for(const auto& rule:stock_task_party::rewards){
            if(rule.flag!=flag||rule.task!=row.game_task->m_ID.c_str())continue;
            const JournalKey key{journal_capture::content(rule.task),row.game_task->m_ReceiveTime,0};const auto prior=view.roots.find(key);
            if(selected.rule||rule.level!=Level().name().c_str()||row.task_id!=row.game_task->m_ID||
               prior==view.roots.end()||prior->second!=row.game_task||!detail::exact_root(*row.game_task,rule,key.received)){
                selected.ambiguous=true;return selected;}
            selected.rule=&rule;selected.key=key;selected.root=row.game_task;
        }
    }
    return selected;
}
inline std::optional<Plan> prepare(const Selection& selected,const stock_quest::View& view,const Owner& owner,const tq::Scope& contact){
    if(pending()||selected.ambiguous||!selected.rule||!selected.root||!guest_story::live(owner)||!owner.managed||
       owner.role!=guest_story::Role::managed_host_participant||!tq::valid(contact)||!(contact.context==view.context)||
       owner.actor!=contact.actor_object||owner.session!=view.context.epoch||owner.generation!=view.context.generation||
       owner.member.player()!=contact.member||!owner.lease_life.same(contact.lease)||!g_actor||g_actor->HasInfo(selected.rule->flag.data()))return {};
    Plan plan{selected.rule,view.context,selected.key,selected.root,owner,contact,managed_scripted_emission::native_load_serial()};
    if(phase(plan)!=eTaskStateInProgress||!detail::review(*plan.rule,plan.root))return {};return plan;
}
inline void fault()noexcept{
    if(!claim())return;claim()->phase=Phase::faulted;const auto& p=claim()->plan;
    party_rollback::managed_condition_fault(p.context.epoch,p.context.level,p.context.generation,p.owner.member.campaign(),p.context.world);
}
inline bool arm(Plan p,const stock_quest::View& after,const Owner& owner){
    if(pending()||!p.rule||!(after.context==p.context)||!guest_story::same_owner_scope(owner,p.owner)||
       !guest_story::live(owner)||phase(p)!=eTaskStateInProgress||!g_actor||!g_actor->HasInfo(p.rule->flag.data()))return false;
    const auto exact=after.roots.find(p.key);if(exact==after.roots.end()||exact->second!=p.root)return false;
    claim().emplace(Claim{std::move(p)});return true;
}
// 0 -> original unclaimed host payout; 1 -> exact guest entitlement earned;
// -1 -> matching uncertain receipt, suppress fallback host credit and recover.
inline int observe(CGameTask* root,const char* id,double amount,bool no_items)noexcept{
    try{
        if(!claim())return 0;auto& current=*claim();const auto& p=current.plan;
        if(root!=p.root&&(!id||p.rule->task!=id))return 0;
        const auto* stock=stock_task_party::Scope::current();
        const auto due=p.rule->absent_flag.empty()||!g_actor||g_actor->HasInfo(p.rule->absent_flag.data())?p.rule->money:p.rule->absent_money;
        if(current.phase!=Phase::waiting||!stock||stock->task!=p.root||!g_pGameLevel||stock->manager!=&Level().GameTaskManager()||root!=p.root||
           !id||p.rule->task!=id||!no_items||!std::isfinite(amount)||!due||amount!=due||!guest_story::live(p.owner)||
           phase(p)!=eTaskStateInProgress||!g_actor||!g_actor->HasInfo(p.rule->flag.data())||!detail::callsite()||!detail::review(*p.rule,root)){
            fault();return -1;}
        current.plan.earned_money=due;current.phase=Phase::earned;return 1;
    }catch(...){fault();return -1;}
}
inline void tick()noexcept{
    try{
        if(!claim()||faulted()||Device.Paused())return;auto& current=*claim();const auto& p=current.plan;const auto state=phase(p);
        if(current.phase==Phase::waiting&&state==eTaskStateFail){claim().reset();return;}
        if(!state||!guest_story::live(p.owner)||(current.phase==Phase::waiting&&*state!=eTaskStateInProgress)||
           (current.phase==Phase::earned&&*state==eTaskStateFail)){fault();return;}
        if(current.last_frame!=Device.dwFrame){current.last_frame=Device.dwFrame;if(++current.frames>1800){fault();return;}}
    }catch(...){fault();}
}
inline const Plan* earned(const Owner& owner)noexcept{
    try{return claim()&&claim()->phase==Phase::earned&&guest_story::same_owner_scope(claim()->plan.owner,owner)&&
        guest_story::live(owner)&&claim()->plan.earned_money&&phase(claim()->plan)==eTaskStateCompleted?&claim()->plan:nullptr;}catch(...){return nullptr;}
}
inline bool finish(const Plan& expected,const Owner& owner)noexcept{
    try{const auto* live=earned(owner);
        if(!live||live->rule!=expected.rule||live->root!=expected.root||!(live->context==expected.context)||
           !(live->key==expected.key)||live->load!=expected.load||live->earned_money!=expected.earned_money){fault();return false;}claim().reset();return true;
    }catch(...){fault();return false;}
}
inline void verified_load(personal::Guid campaign,const party_profile::World& world,std::uint64_t load)noexcept{
    // An unsettled claim could not be saved. Only actual verified same-world
    // stock reader of the subsequent load can discard this prior entitlement.
    if(claim()&&load>claim()->plan.load&&campaign==claim()->plan.owner.member.campaign()&&world==claim()->plan.context.world)claim().reset();
}
inline void new_game()noexcept{claim().reset();}
#endif
}

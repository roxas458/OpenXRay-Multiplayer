#pragma once
#include "stock_task_party_native.hpp"
#include "stock_task_reward_source.hpp"
#include "stock_story_zone_native.hpp"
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
inline bool source_callbacks(const source::Recipe& recipe){
    using P=original_surge_task::cop::Pin;
    const P effects_pin{92841,{{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}},UINT64_C(0x67fd981c414a29b0)};
    const P relations_pin{10777,{{0x7f,0x2f,0x91,0xc5,0xeb,0xb8,0x56,0x94,0xe3,0x41,0x59,0x7a,0x8f,0x85,0x82,0xa8,0xd9,0xe3,0xb3,0xc6}},UINT64_C(0x790b0601e4524dff)};
    const P treasure_pin{9216,{{0xc3,0x33,0x0d,0x34,0xf6,0xfc,0x9e,0x4d,0x15,0xb1,0x07,0xc8,0xba,0x00,0xd4,0x36,0xaa,0xe8,0x4d,0x4c}},UINT64_C(0xbe6768282aacf28d)};
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    if(!cop_resource("$game_scripts$","xr_effects.script",effects_pin)||
       !cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678))return false;
    const auto current=[&](const source::Effect& effect){
        if(effect.flag)return true;
        if(effect.name=="inc_faction_goodwill_to_actor")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",1737,1745)&&
            cop_resource("$game_scripts$","game_relations.script",relations_pin)&&cop_cover_callback("game_relations","change_factions_community_num","game_relations.script",38,44);
        if(effect.name=="inc_counter")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",780,789);
        if(effect.name=="give_treasure")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",1784,1791)&&
            cop_resource("$game_scripts$","treasure_manager.script",treasure_pin);
        if(effect.name=="set_squad_goodwill")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",1725,1729)&&
            cop_resource("$game_scripts$","game_relations.script",relations_pin)&&cop_cover_callback("game_relations","set_squad_goodwill","game_relations.script",108,124);
        return false;
    };
    return std::all_of(recipe.done_effects.begin(),recipe.done_effects.end(),current)&&std::all_of(recipe.world_effects.begin(),recipe.world_effects.end(),current);
}
inline std::optional<source::Recipe> current_recipe(const Rule& rule){
    if(rule.on_complete!=stock_task_party::RewardWorld::source_shared||rule.source_dependency<6||rule.source_dependency>8)return {};
    const auto& dep=stock_task_party::dependencies[rule.source_dependency];
    const auto mounted=mounted_current(dep.alias,dep.path,dep.pin);if(!mounted)return {};
    auto parsed=source::recipe(*mounted,rule);return parsed&&source_callbacks(*parsed)?parsed:std::nullopt;
}
inline bool effect_shape(lua_State* vm,int row,const std::vector<source::Effect>& expected){
    const auto top=lua_gettop(vm);bool ok=false;
    const auto check=[&]{
        if(!orig::raw_member(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),unsigned(expected.size())))return false;
        const int list=lua_gettop(vm);
        for(unsigned n=0;n<expected.size();++n){
            const auto& e=expected[n];lua_rawgeti(vm,list,int(n+1));const int at=lua_gettop(vm);
            if(e.flag){
                if(!plain(vm,at,2)||!field_text(vm,at,"name",e.name)||!orig::raw_member(vm,at,"required")||
                   !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
            }else{
                if(!plain(vm,at,3)||!field_text(vm,at,"func",e.name)||!orig::raw_member(vm,at,"expected")||
                   !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||!orig::raw_member(vm,at,"params")||
                   !plain(vm,lua_gettop(vm),unsigned(e.params.size())))return false;
                const int args=lua_gettop(vm);
                for(unsigned j=0;j<e.params.size();++j){
                    lua_rawgeti(vm,args,int(j+1));const auto numeric=source::number(e.params[j]);
                    if(numeric?(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=*numeric):!text(vm,-1,e.params[j]))return false;
                    lua_pop(vm,1);
                }
            }
            lua_settop(vm,list);
        }
        return true;
    };
    ok=check();lua_settop(vm,top);return ok;
}
inline bool sole_completion(lua_State* vm,int condlist,unsigned slot){
    // Inspect every loaded sibling row. A different original/modified
    // complete-producing predicate must never steal the current guest's
    // entitlement merely because the same game task ID became complete.
    if(!lua_istable(vm,condlist))return false;
    if(lua_getmetatable(vm,condlist)){lua_pop(vm,1);return false;}
    const int top=lua_gettop(vm);unsigned count=0,matching=0;bool valid=true;
    lua_pushnil(vm);
    while(lua_next(vm,condlist)){
        const int rows=lua_gettop(vm);if(++count>64||lua_type(vm,rows-1)!=LUA_TNUMBER||!lua_istable(vm,rows)){valid=false;break;}
        const auto key=lua_tonumber(vm,rows-1);
        if(!(key>=0&&key<64)||unsigned(key)!=key){valid=false;break;}
        const auto n=lua_objlen(vm,rows);if(n==0||n>32||!plain(vm,rows,unsigned(n))){valid=false;break;}
        for(unsigned j=1;j<=n;++j){
            lua_rawgeti(vm,rows,int(j));const int row=lua_gettop(vm);
            if(!plain(vm,row,3)||!orig::raw_member(vm,row,"section")||lua_type(vm,-1)!=LUA_TSTRING){valid=false;break;}
            if(text(vm,-1,"complete")){if(unsigned(key)!=slot||j!=1||n!=1||++matching!=1){valid=false;break;}}
            lua_settop(vm,rows);
        }
        if(!valid)break;lua_pop(vm,1); // value, retain next key
    }
    lua_settop(vm,top);return valid&&matching==1;
}
inline bool actual_task_ini(lua_State* vm,int manager,int task,const Rule& rule,const source::Recipe& recipe){
    if(!orig::member(vm,manager,"task_ini"))return false;const int at=lua_gettop(vm);
    if(!orig::member(vm,task,"task_ini")||!lua_rawequal(vm,at,-1)||lua_type(vm,at)!=LUA_TUSERDATA||
       lua_objlen(vm,at)!=sizeof(luabind::detail::object_rep))return false;
    using namespace luabind::detail;
    const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    const auto* ini=static_cast<const CScriptIniFile*>(obj->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path path{};if(!ini||!ini->fname()||!FS.update_path(path,"$game_config$","misc\\task_manager.ltx",false)||
        stock_story_zone::detail::path_key(path)!=stock_story_zone::detail::path_key(ini->fname())||!ini->section_exist(rule.task.data()))return false;
    const auto same_value=[&](const char* key,const std::string& expected){
        if(!ini->line_exist(rule.task.data(),key))return expected.empty();const char* actual=ini->r_string(rule.task.data(),key);
        return actual&&source::compact(actual)==expected;
    };
    const auto key="condlist_"+std::to_string(rule.completion_list);
    return same_value(key.c_str(),recipe.done)&&same_value("on_complete",recipe.on_complete)&&same_value("reward_money",recipe.money)&&
        !ini->line_exist(rule.task.data(),"reward_item")&&same_value("storyline","false");
}
struct Review{const Rule* rule{};const CGameTask* root{};const CScriptGameObject* story{};const Expected* shapes{};const source::Recipe* recipe{};bool ok{};};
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
    if(out->recipe&&!sole_completion(vm,lua_gettop(vm),rule.completion_list))return 0;
    lua_rawgeti(vm,lua_gettop(vm),int(rule.completion_list));
    if(out->recipe){
        const auto& recipe=*out->recipe;
        if(!exact_row(vm,lua_gettop(vm),"complete",1,unsigned(recipe.done_effects.size()))||
           !positive(vm,lua_gettop(vm),"infop_check",1,rule.flag)||!effect_shape(vm,lua_gettop(vm),recipe.done_effects)||
           !orig::member(vm,task,"on_complete"))return 0;
        if(recipe.world_effects.empty()){if(!plain(vm,lua_gettop(vm),0))return 0;}
        else if(!exact_row(vm,lua_gettop(vm),"",0,unsigned(recipe.world_effects.size()))||!effect_shape(vm,lua_gettop(vm),recipe.world_effects))return 0;
        if(!actual_task_ini(vm,active,task,rule,recipe))return 0;
    }else{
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
    } // legacy pinned single-flag reward lanes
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
        const auto recipe=rule.on_complete==stock_task_party::RewardWorld::source_shared?current_recipe(rule):std::nullopt;
        if(rule.on_complete==stock_task_party::RewardWorld::source_shared&&!recipe)return false;
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);Review out{&rule,root,g_actor->OXRMP_ExistingLuaGameObject(),&*shapes,recipe?&*recipe:nullptr};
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
    std::uint32_t story_money{}; // exact host wallet before guest-induced canonical flag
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
    Plan plan{selected.rule,view.context,selected.key,selected.root,owner,contact,managed_scripted_emission::native_load_serial(),0,g_actor->get_money()};
    if(phase(plan)!=eTaskStateInProgress||!detail::review(*plan.rule,plan.root))return {};return plan;
}
inline void fault()noexcept{
    if(!claim())return;claim()->phase=Phase::faulted;const auto& p=claim()->plan;
    party_rollback::managed_condition_fault(p.context.epoch,p.context.level,p.context.generation,p.owner.member.campaign(),p.context.world);
}
inline bool arm(Plan p,const stock_quest::View& after,const Owner& owner){
    if(pending()||!p.rule||!(after.context==p.context)||!guest_story::same_owner_scope(owner,p.owner)||
       !guest_story::live(owner)||phase(p)!=eTaskStateInProgress||!g_actor||g_actor->get_money()!=p.story_money||!g_actor->HasInfo(p.rule->flag.data()))return false;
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
           phase(p)!=eTaskStateInProgress||!g_actor||g_actor->get_money()!=p.story_money||!g_actor->HasInfo(p.rule->flag.data())||!detail::callsite()||!detail::review(*p.rule,root)){
            fault();return -1;}
        current.plan.earned_money=due;current.phase=Phase::earned;return 1;
    }catch(...){fault();return -1;}
}
inline void tick()noexcept{
    try{
        if(!claim()||faulted()||Device.Paused())return;auto& current=*claim();const auto& p=current.plan;const auto state=phase(p);
        if(current.phase==Phase::waiting&&state==eTaskStateFail){claim().reset();return;}
        if(!state||!guest_story::live(p.owner)||!g_actor||g_actor->get_money()!=p.story_money||(current.phase==Phase::waiting&&*state!=eTaskStateInProgress)||
           (current.phase==Phase::earned&&*state==eTaskStateFail)){fault();return;}
        if(current.last_frame!=Device.dwFrame){current.last_frame=Device.dwFrame;if(++current.frames>1800){fault();return;}}
    }catch(...){fault();}
}
inline const Plan* earned(const Owner& owner)noexcept{
    try{return claim()&&claim()->phase==Phase::earned&&guest_story::same_owner_scope(claim()->plan.owner,owner)&&
        guest_story::live(owner)&&g_actor&&g_actor->get_money()==claim()->plan.story_money&&claim()->plan.earned_money&&phase(claim()->plan)==eTaskStateCompleted?&claim()->plan:nullptr;}catch(...){return nullptr;}
}
inline bool finish(const Plan& expected,const Owner& owner)noexcept{
    try{const auto* live=earned(owner);
        if(!live||live->rule!=expected.rule||live->root!=expected.root||!(live->context==expected.context)||
           !(live->key==expected.key)||live->load!=expected.load||live->earned_money!=expected.earned_money||live->story_money!=expected.story_money){fault();return false;}claim().reset();return true;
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

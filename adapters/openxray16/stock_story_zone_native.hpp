#pragma once
#include "stock_story_zone_script.hpp"
#include "stock_task_party_native.hpp"
#include "party_rollback_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "xrServerEntities/script_ini_file.h"
#include <luabind/detail/class_rep.hpp>
#include <luabind/detail/object_rep.hpp>
#include <lua.hpp>
#endif
namespace oxrmp::stock_story_zone {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace detail {
inline bool owner_ready()noexcept{return stock_task_party::detail::owner_ready()&&!party_rollback::native_travel_preflight_blocked();}
inline bool raw(lua_State* vm,int table,const char* key){if(!lua_istable(vm,table))return false;lua_pushstring(vm,key);lua_rawget(vm,table);return true;}
inline bool text(lua_State* vm,int at,std::string_view expected){std::size_t n=0;if(lua_type(vm,at)!=LUA_TSTRING)return false;const auto* p=lua_tolstring(vm,at,&n);return p&&std::string_view(p,n)==expected;}
inline bool field(lua_State* vm,int table,const char* name,std::string_view expected){if(!raw(vm,table,name))return false;const bool ok=text(vm,lua_gettop(vm),expected);lua_pop(vm,1);return ok;}
inline bool plain(lua_State* vm,int table,unsigned size){
    if(!lua_istable(vm,table))return false;if(lua_getmetatable(vm,table)){lua_pop(vm,1);return false;}
    unsigned n=0;lua_pushnil(vm);while(lua_next(vm,table)){lua_pop(vm,1);if(++n>size){lua_pop(vm,1);return false;}}return n==size;
}
inline bool same_field(lua_State* vm,int table,const char* key,int expected){if(!raw(vm,table,key))return false;const bool ok=lua_rawequal(vm,-1,expected)!=0;lua_pop(vm,1);return ok;}
// Inspect actual source local variables, not a row or condition supplied as a
// new network/native Lua argument. The debug info is from the exact executing
// original function with its single in-memory inserted predicate.
inline int local_at(lua_State* vm,lua_Debug& frame,const char* wanted){
    int found=0;for(int n=1;n<48;++n){const auto* name=lua_getlocal(vm,&frame,n);if(!name)return found;
        if(!std::strcmp(name,wanted)){if(found)return 0;found=lua_gettop(vm);}else lua_pop(vm,1);}
    return 0;
}
inline bool callsite(lua_State* vm,lua_Debug& logic_frame){
    string_path logic_path{},idle_path{};
    if(!FS.update_path(logic_path,"$game_scripts$","xr_logic.script",false)||!FS.update_path(idle_path,"$game_scripts$","sr_idle.script",false))return false;
    const std::string logic_source=std::string("@")+logic_path,idle_source=std::string("@")+idle_path;bool inner=false;
    for(int depth=0;depth<16;++depth){lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;if(!std::strcmp(frame.what,"C"))continue;
        if(!inner){if(logic_source!=frame.source||frame.currentline!=logic_line||frame.linedefined!=logic_begin||frame.lastlinedefined!=logic_end)return false;
            logic_frame=frame;inner=true;continue;}
        return idle_source==frame.source&&frame.currentline==26&&frame.linedefined==17&&frame.lastlinedefined==29;
    }return false;
}
inline bool flag(lua_State* vm,int row,const char* key,const char* expected){
    if(!raw(vm,row,key)||!plain(vm,lua_gettop(vm),1))return false;lua_rawgeti(vm,-1,1);const int one=lua_gettop(vm);
    if(!plain(vm,one,2)||!field(vm,one,"name",expected)||!raw(vm,one,"required")||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
    lua_pop(vm,3);return true;
}
inline std::string compact(std::string_view p){std::string out;for(char c:p)if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')out.push_back(c);return out;}
inline std::string path_key(std::string_view p){std::string out;for(char c:p){if(c=='/')c='\\';if(c>='A'&&c<='Z')c=char(c-'A'+'a');out.push_back(c);}return out;}
inline bool actual_ini(lua_State* vm,int at,const Rule& rule){
    using namespace luabind::detail;
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
    const auto* instance=get_instance(vm,at);const auto* cls=instance?instance->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    const CInifile* ini=static_cast<const CScriptIniFile*>(instance->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path effective{};if(!ini||!ini->fname()||!FS.update_path(effective,"$game_config$",rule.config,false)||path_key(ini->fname())!=path_key(effective))return false;
    if(!ini->section_exist(rule.start)||!ini->section_exist(rule.next)||ini->line_count(rule.start)!=1||ini->line_count(rule.next)!=0||!ini->line_exist(rule.start,"on_actor_inside"))return false;
    const auto* actual=ini->r_string(rule.start,"on_actor_inside");
    const auto expected=std::string("{+")+rule.required+"}"+rule.next+"%+"+rule.give+"%";
    return actual&&compact(actual)==expected;
}
inline bool logic_current(lua_State* vm,const Rule& rule,const CScriptGameObject* zone,const CScriptGameObject* actor,std::uint16_t native_id){
    if(!lua_checkstack(vm,160)||lua_gethook(vm))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_Debug frame{};if(!callsite(vm,frame))return false;
    const auto st=local_at(vm,frame,"st"),list=local_at(vm,frame,"l"),condition=local_at(vm,frame,"c");
    if(!st||!list||!condition||!plain(vm,list,1)||!plain(vm,condition,2)||!field(vm,condition,"name","on_actor_inside")||
       !field(vm,st,"scheme","sr_idle")||!field(vm,st,"section",rule.start)||!same_field(vm,st,"logic",list))return false;
    lua_rawgeti(vm,list,1);if(!lua_rawequal(vm,-1,condition))return false;lua_pop(vm,1);
    if(!raw(vm,condition,"condlist")||!plain(vm,lua_gettop(vm),1))return false;
    lua_rawgeti(vm,-1,1);const int row=lua_gettop(vm);
    if(!plain(vm,row,3)||!field(vm,row,"section",rule.next)||!flag(vm,row,"infop_check",rule.required)||!flag(vm,row,"infop_set",rule.give))return false;
    // The local scheme and its native ini are still the actual db.storage
    // row for this zone, in the exact currently active source section.
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"db"))return false;const int db=lua_gettop(vm);
    const auto actor_wrapper=local_at(vm,frame,"actor");const auto zone_wrapper=local_at(vm,frame,"npc");
    if(!actor_wrapper||!zone_wrapper)return false;
    // Both arguments came through the stock game's typed Lua binding. Match
    // them to the genuine original frame and owner, never a supplied ID.
    using namespace luabind::detail;
    const auto wrapper=[&](int at,const CScriptGameObject* actual){
        if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
        const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
        return cls&&cls->get_class_type()==class_rep::cpp_class&&cls->name()&&!std::strcmp(cls->name(),"game_object")&&
            obj->get_instance(registered_class<CScriptGameObject>::id).first==actual;
    };
    if(!wrapper(actor_wrapper,actor)||!wrapper(zone_wrapper,zone)||!same_field(vm,db,"actor",actor_wrapper)||
       !raw(vm,st,"npc")||!wrapper(lua_gettop(vm),zone)||!raw(vm,db,"storage")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,native_id);const int storage=lua_gettop(vm);
    if(!field(vm,storage,"active_scheme","sr_idle")||!field(vm,storage,"active_section",rule.start)||!field(vm,storage,"ini_filename",rule.config)||
       !same_field(vm,storage,"sr_idle",st)||!raw(vm,st,"ini")||!same_field(vm,storage,"ini",lua_gettop(vm))||!actual_ini(vm,lua_gettop(vm),rule))return false;
    return true;
}
inline bool zone_current(CSpaceRestrictor& zone,const Rule& rule){return stock_task_party::detail::zone_current(zone,stock_task_party::Rule{"","zaton",rule.zone});}
}
#endif
inline bool party_inside(const CScriptGameObject* script_zone,const CScriptGameObject* script_actor)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!script_zone||!script_actor||!g_actor||script_actor!=g_actor->OXRMP_ExistingLuaGameObject()||!g_pGameLevel)return false;
        auto* target=dynamic_cast<CSpaceRestrictor*>(&script_zone->object());
        if(!target||target->OXRMP_ExistingLuaGameObject()!=script_zone||!target->cName().c_str())return false;
        const auto* selected=rule(target->cName().c_str()); // cheap: no other restrictor is broadened
        if(!selected||!detail::owner_ready()||!Level().name().c_str()||std::string_view(Level().name().c_str())!="zaton"||
           !g_actor->HasInfo(selected->required)||g_actor->HasInfo(selected->give)||!detail::zone_current(*target,*selected)||
           !GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto id=target->ID();const auto born=target->spawn_time();const auto* entity=Level().Server->ID_to_entity(id);
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto epoch=native::connection_epoch();const auto world=native::ground_generation();
        const auto host_position=story->Position();if(!entity||!scene||!world||!epoch||!_valid(host_position)||!physics_world())return false;
        const auto still=[&]{return detail::owner_ready()&&g_pGameLevel==scene&&g_actor==story&&native::connection_epoch()==epoch&&native::ground_generation()==world&&
            managed_sleep_zone::detail::same_position(story->Position(),host_position)&&Level().Objects.net_Find(id)==target&&Level().Server->ID_to_entity(id)==entity&&
            target->spawn_time()==born&&detail::zone_current(*target,*selected)&&story->HasInfo(selected->required)&&!story->HasInfo(selected->give);};
        if(!still())return false;const auto step=physics_world()->StepsNum();unsigned visited=0;bool any=false,malformed=false;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
               !native_guest_actor::valid(pose)||pose.world!=world||guest.ID()!=pose.id||cse.ID!=pose.id||&guest==story||guest.spatial.node_ptr||
               guest.getDestroy()||!guest.g_Alive()||!cse.g_Alive()||!solved.step||solved.step!=step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||
               !managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
            // Same stock utils.npc_in_zone physical point/sphere, on the
            // actual solved guest body, never a peer-provided coordinate.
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
        if(!complete||malformed||!visited||!any||!still()||physics_world()->StepsNum()!=step)return false;
        // Only a positively solved candidate needs the private source/logic
        // proof. All other stock conditions keep their usual cost/behavior.
        if(!original_surge_task::cop_resource("$game_scripts$","xr_logic.script",logic)||
           !original_surge_task::cop_resource("$game_scripts$","sr_idle.script",idle)||!original_surge_task::cop_resource("$game_scripts$","utils.script",utils)||
           !original_surge_task::cop_resource("$game_config$",selected->config,selected->pin)||
           !managed_shelter_native::cop_cover_callback("utils","npc_in_zone","utils.script",566,568)||
           !managed_shelter_native::cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)||
           !managed_shelter_native::cop_cover_callback("xr_logic","switch_to_section","xr_logic.script",682,710)||
           !detail::logic_current(vm,*selected,script_zone,script_actor,id))return false;
        // Returning true permits the original currently executing stock
        // predicate to continue with its exact existing actor0 and condlist.
        // It is the stock script that gives the flag and switches state.
        return still()&&physics_world()->StepsNum()==step;
    }catch(...){return false;}
#else
    (void)script_zone;(void)script_actor;return false;
#endif
}
}

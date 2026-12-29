#pragma once
#include "stock_story_zone_script.hpp"
#include "stock_base_alarm_script.hpp"
#include "stock_squad_spawn_script.hpp"
#include "stock_corpse_cleanup_script.hpp"
#include "stock_task_party_native.hpp"
#include "party_rollback_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "xrServerEntities/script_ini_file.h"
#include "ai/stalker/ai_stalker.h"
#include "smart_zone.h"
#include "xrServerEntities/xrServer_Objects_ALife.h"
#include "managed_alife_switch_native.hpp"
#include "xrAICore/Navigation/level_graph.h"
#include "managed_weapon_visual_native.hpp"
#include "managed_zone_stock_native.hpp"
#include "ai/monsters/tushkano/tushkano.h"
#include "ai/monsters/burer/burer.h"
#include "ai/monsters/snork/snork.h"
#include "ai/monsters/chimera/chimera.h"
#include "ai/monsters/pseudogigant/pseudo_gigant.h"
#include "ai/monsters/controller/controller.h"
#include "ai/monsters/dog/dog.h"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife.h"
#include "xrAICore/Navigation/PatrolPath/patrol_path_storage.h"
#include "xrAICore/Navigation/PatrolPath/patrol_path.h"
#include "xrAICore/Navigation/game_level_cross_table.h"
#include "xrAICore/Navigation/level_graph.h"
#include "alife_graph_registry.h"
#include "alife_level_registry.h"
#include <luabind/detail/class_rep.hpp>
#include <luabind/detail/object_rep.hpp>
#include <luabind/function.hpp>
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
inline bool callsite(lua_State* vm,lua_Debug& logic_frame,const Rule& rule){
    string_path logic_path{},idle_path{};
    if(!FS.update_path(logic_path,"$game_scripts$","xr_logic.script",false)||!FS.update_path(idle_path,"$game_scripts$","sr_idle.script",false))return false;
    const std::string logic_source=std::string("@")+logic_path,idle_source=std::string("@")+idle_path;bool inner=false;
    for(int depth=0;depth<16;++depth){lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return false;if(!std::strcmp(frame.what,"C"))continue;
        if(!inner){if(logic_source!=frame.source||frame.currentline!=(exit_rule(rule)?(named(rule)?named_exit_logic_line:exit_logic_line):(named(rule)?named_logic_line:logic_line))||frame.linedefined!=logic_begin||frame.lastlinedefined!=logic_end)return false;
            logic_frame=frame;inner=true;continue;}
        return idle_source==frame.source&&frame.currentline==26&&frame.linedefined==17&&frame.lastlinedefined==29;
    }return false;
}
inline bool flags(lua_State* vm,int row,const char* key,const Flags& expected){
    if(!raw(vm,row,key)||!plain(vm,lua_gettop(vm),unsigned(expected.size())))return false;const int list=lua_gettop(vm);
    for(std::size_t n=0;n<expected.size();++n){
        lua_rawgeti(vm,list,int(n+1));const int one=lua_gettop(vm);
        if(!plain(vm,one,2)||!field(vm,one,"name",expected[n].name.c_str())||!raw(vm,one,"required")||
           !lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=expected[n].required)return false;
        lua_pop(vm,2);
    }
    lua_pop(vm,1);return true;
}
// Independent verification of the full *parsed* stock effect sequence. No
// guessed action, additional effect, alternative, extra parameter or result.
inline bool spawn_effects_current(lua_State* vm,int row,const Spawn& spawn){
    if(!raw(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),2))return false;
    const int list=lua_gettop(vm);
    lua_rawgeti(vm,list,1);const int first=lua_gettop(vm);
    if(!plain(vm,first,2)||!field(vm,first,"name",spawn.latch)||!raw(vm,first,"required")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
    lua_rawgeti(vm,list,2);const int fn=lua_gettop(vm);
    if(!plain(vm,fn,3)||!field(vm,fn,"func","create_squad")||!raw(vm,fn,"expected")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||!raw(vm,fn,"params")||!plain(vm,lua_gettop(vm),2))return false;
    const int params=lua_gettop(vm);lua_rawgeti(vm,params,1);lua_rawgeti(vm,params,2);
    return text(vm,-2,spawn.squad)&&text(vm,-1,spawn.smart);
}
inline bool anomaly_effects_current(lua_State* vm,int row,const char* name){
    if(!name||!raw(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),1))return false;
    lua_rawgeti(vm,-1,1);const auto effect=lua_gettop(vm);
    if(!plain(vm,effect,3)||!field(vm,effect,"func","enable_anomaly")||!raw(vm,effect,"expected")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||!raw(vm,effect,"params")||!plain(vm,lua_gettop(vm),1))return false;
    lua_rawgeti(vm,-1,1);return text(vm,-1,name);
}
inline bool anomaly_ini_current(const CInifile& ini,const Rule& rule){
    if(!rule.anomaly)return true;
    // The full live original re-arm circuit, not just its trigger row.
    const auto exact=[&](const char* section,const char* key,const std::string& expected){
        if(!ini.section_exist(section)||ini.line_count(section)!=1||!ini.line_exist(section,key))return false;
        const auto* value=ini.r_string(section,key);if(!value||xr_strlen(value)>512)return false;
        std::string compact;for(char c:std::string_view(value))if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);
        return compact==expected;
    };
    return exact("logic","active","sr_idle")&&exact("sr_idle","on_info",std::string("sr_idle@2%=disable_anomaly(")+rule.anomaly+")%")&&
        exact("sr_idle@3","on_timer","15000|sr_idle");
}
inline bool relocation_effects_current(lua_State* vm,int row,const Relocate& expected){
    if(!raw(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),2))return false;
    const auto list=lua_gettop(vm);lua_rawgeti(vm,list,1);const auto flag=lua_gettop(vm);
    if(!plain(vm,flag,2)||!field(vm,flag,"name",expected.latch)||!raw(vm,flag,"required")||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
    lua_rawgeti(vm,list,2);const auto effect=lua_gettop(vm);
    if(!plain(vm,effect,3)||!field(vm,effect,"func","teleport_squad")||!raw(vm,effect,"expected")||!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||
       !raw(vm,effect,"params")||!plain(vm,lua_gettop(vm),3))return false;
    const auto params=lua_gettop(vm);lua_rawgeti(vm,params,1);lua_rawgeti(vm,params,2);lua_rawgeti(vm,params,3);
    return text(vm,-3,expected.squad)&&text(vm,-2,expected.patrol)&&lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==1;
}
inline bool relocation_ini_current(const CInifile& ini,const Rule& rule){
    const auto& r=rule.relocate;if(!r.latch)return true;
    const auto exact=[&](const char* section,const char* key,const std::string& expected){
        if(!ini.section_exist(section)||ini.line_count(section)!=1||!ini.line_exist(section,key))return false;
        const auto* value=ini.r_string(section,key);if(!value||xr_strlen(value)>512)return false;
        std::string compact;for(char c:std::string_view(value))if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n')compact.push_back(c);return compact==expected;
    };
    return exact("logic","active","sr_idle@pre")&&exact("sr_idle@pre","on_info",std::string("{+")+r.prereq+"}sr_idle@wait")&&
        exact("sr_idle@timer","on_game_timer","60|{-zat_b38_stalker_cop_find_lair_pda_play}sr_idle@info%=play_sound(zat_b38_stalker_cop_find_lair_pda)+zat_b38_stalker_cop_find_lair_pda_play%")&&
        exact("sr_idle@info","on_signal","sound_end|{-zat_b38_disappearance_stalkers_meet_ment_give}sr_idle@fail_check%+zat_b38_disappearance_stalkers_meet_ment_give%");
}
inline bool world_flags(const CActor& actor,const Rule& rule,const Descriptor& descriptor){
    for(const auto& f:descriptor.required)if(bool(actor.HasInfo(f.name.c_str()))!=f.required)return false;
    if(rule.spawn.latch&&actor.HasInfo(rule.spawn.latch))return false;
    if(rule.relocate.latch&&(actor.HasInfo(rule.relocate.latch)||!actor.HasInfo(rule.relocate.prereq)))return false;
    bool changed=false;for(const auto& f:descriptor.give)if(bool(actor.HasInfo(f.name.c_str()))!=f.required)changed=true;
    // Do not reapply a no-section-change pulse. A still-active exact
    // transition is valid even if another stock path already set its flags.
    return changed||*rule.next;
}
inline std::string path_key(std::string_view p){std::string out;for(char c:p){if(c=='/')c='\\';if(c>='A'&&c<='Z')c=char(c-'A'+'a');out.push_back(c);}return out;}
// Check the entire current merged config, including the stock timers and
// alternate original sections. A replacement under an original filename
// is not authority to execute unseen effects when a guest reaches a zone.
inline bool occupancy_ini_current(const CInifile& ini,const Rule& rule){
    if(!rule.occupancy)return true;
    unsigned count=0;
    for(const auto& sec:occupancy_sections)if(sec.file==rule.occupancy){
        ++count;if(!ini.section_exist(sec.name)||sec.lines>12||ini.line_count(sec.name)!=sec.lines)return false;
        std::string normalized;std::string_view prior;
        for(unsigned n=0;n<sec.lines;++n){
            pcstr k=nullptr,v=nullptr;if(!ini.r_line(sec.name,int(n),&k,&v)||!k||!*k||!v||!*v||
                xr_strlen(k)>128||xr_strlen(v)>1024||prior.compare(k)>=0)return false;
            normalized+=k;normalized.push_back('\0');normalized+=v;normalized.push_back('\0');prior=k;
        }
        if(original_surge_task::fingerprint(normalized)!=sec.stamp)return false;
    }
    return count!=0&&count==ini.section_count();
}
inline bool actual_ini(lua_State* vm,int at,const Rule& rule,Descriptor& result){
    using namespace luabind::detail;
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
    const auto* instance=get_instance(vm,at);const auto* cls=instance?instance->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return false;
    const CInifile* ini=static_cast<const CScriptIniFile*>(instance->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path effective{};if(!ini||!ini->fname()||!FS.update_path(effective,"$game_config$",rule.config,false)||path_key(ini->fname())!=path_key(effective))return false;
    if(!ini->section_exist(rule.start)||(*rule.next&&!ini->section_exist(rule.next))||
       ini->line_count(rule.start)!=rule.lines||!ini->line_exist(rule.start,rule.condition))return false;
    const auto* actual=ini->r_string(rule.start,rule.condition);
    if(!actual)return false;
    const auto descriptor=describe(rule,actual);
    if(!descriptor||!occupancy_ini_current(*ini,rule)||!anomaly_ini_current(*ini,rule)||!relocation_ini_current(*ini,rule))return false;result=*descriptor;return true;
}
inline bool wrapper(lua_State* vm,int at,const CScriptGameObject* actual){
    using namespace luabind::detail;
    if(!actual||lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return false;
    const auto* obj=get_instance(vm,at);const auto* cls=obj?obj->crep():nullptr;
    return cls&&cls->get_class_type()==class_rep::cpp_class&&cls->name()&&!std::strcmp(cls->name(),"game_object")&&
        obj->get_instance(registered_class<CScriptGameObject>::id).first==actual;
}
inline bool active_source(lua_State* vm,const Rule& rule){
    if(!lua_checkstack(vm,52)||lua_gethook(vm))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_Debug frame{};if(!callsite(vm,frame,rule))return false;
    const auto st=local_at(vm,frame,"st"),condition=local_at(vm,frame,"c");
    return st&&condition&&field(vm,st,"scheme","sr_idle")&&field(vm,st,"section",rule.start)&&field(vm,condition,"name",rule.condition);
}
inline bool logic_current(lua_State* vm,const Rule& rule,const CScriptGameObject* owner,const CScriptGameObject* actor,
                          const CScriptGameObject* target,std::uint16_t native_id,Descriptor& result){
    if(!lua_checkstack(vm,160)||lua_gethook(vm))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_Debug frame{};if(!callsite(vm,frame,rule))return false;
    const auto st=local_at(vm,frame,"st"),list=local_at(vm,frame,"l"),condition=local_at(vm,frame,"c"),index=local_at(vm,frame,"n");
    if(!st||!list||!condition||!index||!plain(vm,list,rule.lines)||lua_type(vm,index)!=LUA_TNUMBER||
       !plain(vm,condition,named(rule)?3:2)||!field(vm,condition,"name",rule.condition)||
       !field(vm,st,"scheme","sr_idle")||!field(vm,st,"section",rule.start)||!same_field(vm,st,"logic",list))return false;
    const auto at=lua_tonumber(vm,index);
    if(!(at>=1&&at<=rule.lines)||at!=int(at))return false;
    lua_rawgeti(vm,list,int(at));if(!lua_rawequal(vm,-1,condition))return false;lua_pop(vm,1);
    if(named(rule)&&!field(vm,condition,"v1",rule.zone))return false;
    if(!raw(vm,condition,"condlist")||!plain(vm,lua_gettop(vm),1))return false;
    lua_rawgeti(vm,-1,1);const int row=lua_gettop(vm);
    if(!plain(vm,row,3)||!field(vm,row,"section",rule.next))return false;
    // Independently identify the original owner storage and the actual
    // named-zone Lua wrapper. No target ID or coordinate from the caller.
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"db"))return false;const int db=lua_gettop(vm);
    const auto actor_wrapper=local_at(vm,frame,"actor");const auto owner_wrapper=local_at(vm,frame,"npc");
    if(!actor_wrapper||!owner_wrapper||!wrapper(vm,actor_wrapper,actor)||!wrapper(vm,owner_wrapper,owner)||
       !same_field(vm,db,"actor",actor_wrapper)||!raw(vm,st,"npc")||!wrapper(vm,lua_gettop(vm),owner))return false;
    if(named(rule)){
        if(!raw(vm,db,"zone_by_name")||!raw(vm,lua_gettop(vm),rule.zone)||!wrapper(vm,lua_gettop(vm),target))return false;
    }else if(target!=owner)return false;
    if(!raw(vm,db,"storage")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,native_id);const int storage=lua_gettop(vm);
    if(!field(vm,storage,"active_scheme","sr_idle")||!field(vm,storage,"active_section",rule.start)||!field(vm,storage,"ini_filename",rule.config)||
       !same_field(vm,storage,"sr_idle",st)||!raw(vm,st,"ini")||!same_field(vm,storage,"ini",lua_gettop(vm))||!actual_ini(vm,lua_gettop(vm),rule,result))return false;
    return flags(vm,row,"infop_check",result.required)&&(rule.relocate.latch?relocation_effects_current(vm,row,rule.relocate):(rule.anomaly?anomaly_effects_current(vm,row,rule.anomaly):(rule.spawn.latch?spawn_effects_current(vm,row,rule.spawn):flags(vm,row,"infop_set",result.give))));
}
// Read already-existing stock singleton upvalues. Never call getters (both
// can allocate a new board/registry) or use Lua metamethods.
inline int stock_instance(lua_State* vm,int at,int module,const char* name){
    using namespace luabind::detail;
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep)||
       !raw(vm,module,name)||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(class_rep))return 0;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));
    if(!lua_getmetatable(vm,-1)||!raw(vm,lua_gettop(vm),"__luabind_classrep")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return 0;
    const auto* obj=get_instance(vm,at);
    if(!obj||obj->crep()!=cls||cls->get_class_type()!=class_rep::lua_class||!cls->name()||std::strcmp(cls->name(),name))return 0;
    lua_getfenv(vm,at);return lua_istable(vm,-1)?lua_gettop(vm):0;
}
inline bool raw_nil(lua_State* vm,int at,const char* name){
    if(!raw(vm,at,name))return false;const bool nil=lua_isnil(vm,-1);lua_pop(vm,1);return nil;
}
inline bool board_method(lua_State* vm,int instance,int fields,int module,const char* key,const char* source,int lo,int hi){
    using namespace luabind::detail;
    if(!raw_nil(vm,fields,key))return false;
    get_instance(vm,instance)->crep()->get_table(vm);
    if(!raw(vm,lua_gettop(vm),key)||!lua_isfunction(vm,-1)||lua_iscfunction(vm,-1))return false;
    const int fn=lua_gettop(vm);lua_getfenv(vm,fn);if(!lua_rawequal(vm,-1,module))return false;lua_pop(vm,1);
    lua_Debug d{};if(!lua_getinfo(vm,">S",&d))return false;lua_pop(vm,1);
    return d.source&&source==std::string_view(d.source)&&d.what&&!std::strcmp(d.what,"Lua")&&d.linedefined==lo&&d.lastlinedefined==hi;
}
// Merged system.ini may replace an original section even if the corresponding
// included file is pristine. Match each actual spawned member and patrol.
inline bool members_ready(const char* section,const char* patrol){
    if(!section||!patrol||!pSettings||pSettings->line_exist(section,"npc_random")||
       !pSettings->line_exist(section,"faction"))return false;
    const auto* faction=pSettings->r_string(section,"faction");
    const auto* members=pSettings->r_string(section,"npc");
    if(!faction||!members||!*members)return false;
    const SquadMembers* expected=nullptr;
    for(const auto& row:squad_members)if(!std::strcmp(section,row.section))expected=&row;
    if(!expected||std::strcmp(expected->patrol,patrol)||std::strcmp(expected->faction,faction))return false;
    std::string_view all(members);if(all.size()>768)return false;
    std::uint64_t stamp=UINT64_C(14695981039346656037);unsigned count=0;
    for(;;){
        const auto comma=all.find(',');auto name=all.substr(0,comma);
        while(!name.empty()&&(name.front()==' '||name.front()=='\t'))name.remove_prefix(1);
        while(!name.empty()&&(name.back()==' '||name.back()=='\t'))name.remove_suffix(1);
        if(name.empty()||name.size()>128||++count>8)return false;
        for(char c:name){if(!info_name(c))return false;stamp=(stamp^static_cast<unsigned char>(c))*UINT64_C(1099511628211);}
        const std::string entry(name);if(!pSettings->section_exist(entry.c_str()))return false;
        if(comma==std::string_view::npos)break;
        stamp=(stamp^UINT64_C(44))*UINT64_C(1099511628211);all.remove_prefix(comma+1);
    }
    if(stamp!=expected->list||!ai().get_game_graph()||!ai().get_level_graph())return false;
    const auto* path=ai().patrol_paths().path(patrol,true);
    const auto* zero=path?path->vertex(0):nullptr;
    if(!zero)return false;
    const auto& point=zero->data();const auto gv=point.game_vertex_id();
    return _valid(point.position())&&ai().level_graph().valid_vertex_id(point.level_vertex_id())&&
        ai().game_graph().valid_vertex_id(gv)&&ai().game_graph().vertex(gv)->level_id()==ai().alife().graph().level().level_id();
}
inline bool spawn_ready(lua_State* vm,const Rule& rule){
    using namespace luabind::detail;
    const auto& recipe=rule.spawn;if(!recipe.latch)return true;
    if(!lua_checkstack(vm,92)||!pSettings||!g_ai_space||!ai().get_alife()||!Level().Server||!g_actor||g_actor->HasInfo(recipe.latch))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    // Exact installed row descriptions, stock board and original effect, then
    // verify the active (merged) system_ini and its canonical patrol anchor.
    const SquadSource* descr=nullptr;for(const auto& src:squad_sources)if(std::string_view(rule.level)==src.level)descr=&src;
    const auto* sq=recipe.squad;
    if(!descr||!original_surge_task::cop_resource("$game_config$",descr->config,descr->pin)||
       !original_surge_task::cop_resource("$game_scripts$","xr_effects.script",spawn_effects)||
       !original_surge_task::cop_resource("$game_scripts$","sim_board.script",original_surge_task::cop::cover_inputs[2].pin)||
       !original_surge_task::cop_resource("$game_scripts$","story_objects.script",original_surge_task::cop::cover_inputs[6].pin)||
       !managed_shelter_native::cop_cover_callback("xr_effects","create_squad","xr_effects.script",1422,1457)||
       !managed_shelter_native::cop_cover_callback("sim_board","get_sim_board","sim_board.script",427,432)||
       !managed_shelter_native::cop_cover_callback("story_objects","get_story_objects_registry","story_objects.script",80,85)||
       !pSettings->section_exist(sq)||!pSettings->line_exist(sq,"npc")||!pSettings->line_exist(sq,"story_id")||
       !pSettings->line_exist(sq,"target_smart")||!pSettings->line_exist(sq,"spawn_point"))return false;
    const auto* id=pSettings->r_string(sq,"story_id");const auto* target=pSettings->r_string(sq,"target_smart");const auto* patrol=pSettings->r_string(sq,"spawn_point");
    if(!id||std::strcmp(id,sq)||!target||std::strcmp(target,recipe.smart)||!patrol||!*patrol||!members_ready(sq,patrol))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"sim_board"))return false;const int module=lua_gettop(vm);
    if(!raw(vm,module,"squad_ltx")||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(object_rep))return false;
    const auto* ini=get_instance(vm,lua_gettop(vm));const auto* ic=ini?ini->crep():nullptr;
    if(!ic||ic->get_class_type()!=class_rep::cpp_class||!ic->name()||std::strcmp(ic->name(),"ini_file")||
       static_cast<const CInifile*>(static_cast<CScriptIniFile*>(ini->get_instance(registered_class<CScriptIniFile>::id).first))!=pSettings)return false;
    if(!raw(vm,module,"get_sim_board"))return false;const int getter=lua_gettop(vm);
    const auto* up=lua_getupvalue(vm,getter,1);if(!up||std::strcmp(up,"board")||lua_getupvalue(vm,getter,2))return false;
    const int board=lua_gettop(vm);const int fields=stock_instance(vm,board,module,"sim_board");if(!fields)return false;
    string_path fixed{};if(!FS.update_path(fixed,"$game_scripts$","sim_board.script",false))return false;
    const auto source=std::string("@")+fixed;
    if(!board_method(vm,board,fields,module,"create_squad",source.c_str(),222,243)||
       !board_method(vm,board,fields,module,"assign_squad_to_smart",source.c_str(),259,295)||
       !board_method(vm,board,fields,module,"enter_smart",source.c_str(),321,344)||
       !board_method(vm,board,fields,module,"setup_squad_and_group",source.c_str(),347,383)||
       !raw(vm,fields,"smarts_by_names")||!raw(vm,lua_gettop(vm),recipe.smart))return false;
    const int smart_obj=lua_gettop(vm);
    if(!raw(vm,globals,"smart_terrain")||!stock_instance(vm,smart_obj,lua_gettop(vm),"se_smart_terrain"))return false;
    // Match to the actual live CSE by its native canonical ID, graph and
    // story name, not just a similarly named loaded server-side Lua object.
    const auto* obj=get_instance(vm,smart_obj);
    auto* smart=static_cast<CSE_ALifeSmartZone*>(obj->get_instance(registered_class<CSE_ALifeSmartZone>::id).first);
    // A stale Lua wrapper is not a native lifetime guarantee. Match addresses
    // against the simulator first, and reject an already spawned native group
    // even during an incomplete story-registry reload.
    if(!smart)return false;
    const auto& objects=ai().alife().objects().objects();if(objects.size()>65534)return false;
    bool registered=false;
    for(const auto& [key,object]:objects){
        if(!object||object->ID!=key)return false;
        if(object==smart)registered=true;
        if(object->s_name.c_str()&&!std::strcmp(object->s_name.c_str(),sq))return false;
    }
    if(!registered||smart->ID==UINT16_MAX||!smart->name_replace()||std::strcmp(smart->name_replace(),recipe.smart)||
       !smart->m_bALifeControl||ai().alife().objects().object(smart->ID,true)!=smart||
       !ai().get_game_graph()||!ai().game_graph().valid_vertex_id(smart->m_tGraphID)||
       ai().game_graph().vertex(smart->m_tGraphID)->level_id()!=ai().alife().graph().level().level_id())return false;
    if(!raw(vm,fields,"smarts")||!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,smart->ID);
    if(!same_field(vm,lua_gettop(vm),"smrt",smart_obj)||!raw(vm,lua_gettop(vm),"squads")||!lua_istable(vm,-1))return false;
    if(!raw(vm,globals,"story_objects"))return false;const int story=lua_gettop(vm);
    if(!raw(vm,story,"get_story_objects_registry"))return false;const int sg=lua_gettop(vm);
    up=lua_getupvalue(vm,sg,1);if(!up||std::strcmp(up,"story_obj_registry")||lua_getupvalue(vm,sg,2))return false;
    const int reg=stock_instance(vm,lua_gettop(vm),story,"story_objects_registry");
    if(!reg||!raw(vm,reg,"id_by_story_id")||!raw_nil(vm,lua_gettop(vm),sq)||!raw(vm,reg,"story_id_by_id")||!lua_istable(vm,-1))return false;
    const int reverse=lua_gettop(vm);lua_pushnil(vm);unsigned count=0;
    while(lua_next(vm,reverse)){if(++count>8192||text(vm,-1,sq))return false;lua_pop(vm,1);}
    return !g_actor->HasInfo(recipe.latch);
}
inline bool zone_current(CSpaceRestrictor& zone,const Rule& rule,const char* name){
    return stock_task_party::detail::zone_current(zone,stock_task_party::Rule{"",rule.level,name});
}
inline CSpaceRestrictor* target_zone(CSpaceRestrictor& owner,const Rule& rule){
    if(std::string_view(rule.zone)==rule.owner)return &owner;
    if(Level().Objects.o_count()>8192)return nullptr;
    CSpaceRestrictor* found=nullptr;
    for(u32 n=0;n<Level().Objects.o_count();++n){
        auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));
        if(!obj||!obj->cName().c_str()||std::string_view(obj->cName().c_str())!=rule.zone)continue;
        if(found)return nullptr;found=dynamic_cast<CSpaceRestrictor*>(obj);if(!found)return nullptr;
    }
    return found;
}
struct MonsterStack{lua_Debug switching{},picking{},update{},binder{};bool distance{},named{};};
inline std::optional<MonsterStack> matches_monster_stack(lua_State* vm,bool stalker=false){
    string_path logic_path{},binder_path{};
    if(!FS.update_path(logic_path,"$game_scripts$","xr_logic.script",false)||
       !FS.update_path(binder_path,"$game_scripts$",stalker?"xr_motivator.script":"bind_monster.script",false))return {};
    const std::string logic_source=std::string("@")+logic_path,binder_source=std::string("@")+binder_path;
    MonsterStack out;unsigned depth_lua=0;
    for(int depth=0;depth<16;++depth){
        lua_Debug frame{};if(!lua_getstack(vm,depth,&frame))break;
        if(!lua_getinfo(vm,"Sl",&frame)||!frame.what||!frame.source)return {};
        if(!std::strcmp(frame.what,"C"))continue;
        if(!depth_lua){
            if(logic_source!=frame.source)return {};
            if((frame.currentline==monster_distance_line||frame.currentline==monster_named_line)&&
               frame.linedefined==logic_begin&&frame.lastlinedefined==logic_end){
                out.distance=frame.currentline==monster_distance_line;out.named=frame.currentline==monster_named_line;
                out.switching=frame;depth_lua=2;continue;
            }
            if(frame.currentline!=monster_zone_line||frame.linedefined!=567||frame.lastlinedefined!=678)return {};
            out.picking=frame;depth_lua=1;continue;
        }
        if(depth_lua==1){
            if(logic_source!=frame.source||frame.currentline!=767||frame.linedefined!=logic_begin||frame.lastlinedefined!=logic_end)return {};
            out.switching=frame;depth_lua=2;continue;
        }
        if(stalker){
            // ONLY the original active-scheme branch of xr_motivator's
            // update_logic, reached through its real live native binder.
            // Its alternate combat override, manual effect and death/
            // dialogue calls stay actor0-only.
            if(depth_lua==2){
                if(binder_source!=frame.source||frame.currentline!=579||frame.linedefined!=547||frame.lastlinedefined!=585)return {};
                out.update=frame;depth_lua=3;continue;
            }
            if(binder_source!=frame.source||frame.currentline!=366||frame.linedefined!=354||frame.lastlinedefined!=469)return {};
            out.binder=frame;return out;
        }
        // Real original live monster binder update; close calls from another
        // scheme, a manually called condlist, dialogue, death, or Lua thread.
        if(binder_source!=frame.source||frame.currentline!=60||frame.linedefined!=40||frame.lastlinedefined!=133)return {};
        return out;
    }
    return {};
}
// Verify actual merged native CInifile data before the original transition.
// The pinned engine's r_line enumerates sorted native key/value entries;
// all these reviewed stock sections are ASCII, with no quoted whitespace.
// This rejects even a same-count in-memory path/radius/restriction rewrite.
inline bool monster_section_current(const CInifile& ini,unsigned file,std::string_view section){
    const MonsterSection* expected=nullptr;
    if(file<monster_files.size()){
        for(const auto& row:monster_sections)if(row.file==file&&section==row.name){expected=&row;break;}
    }else{
        for(const auto& row:stalker_sections)if(row.file==file&&section==row.name){expected=&row;break;}
    }
    const auto max_lines=file<monster_files.size()?16u:24u;
    if(!expected||!ini.section_exist(expected->name)||ini.line_count(expected->name)!=expected->lines||expected->lines>max_lines)return false;
    std::string canonical;canonical.reserve(512);std::string_view previous;
    for(unsigned n=0;n<expected->lines;++n){
        const char* key=nullptr;const char* value=nullptr;
        if(!ini.r_line(expected->name,int(n),&key,&value)||!key||!*key||!value||!*value||
           xr_strlen(key)>128||xr_strlen(value)>1024||previous.compare(key)>=0)return false;
        previous=key;canonical+=key;canonical.push_back('\0');
        canonical+=value;canonical.push_back('\0');
        if(canonical.size()>8192)return false;
    }
    return original_surge_task::fingerprint(canonical)==expected->stamp;
}
inline std::optional<MonsterDescriptor> monster_ini(lua_State* vm,int at,const MonsterAnchor& rule){
    using namespace luabind::detail;
    const auto* file=encounter_file(rule.file);
    if(!file||lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(object_rep))return {};
    const auto* instance=get_instance(vm,at);const auto* cls=instance?instance->crep():nullptr;
    if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),"ini_file"))return {};
    const CInifile* ini=static_cast<const CScriptIniFile*>(instance->get_instance(registered_class<CScriptIniFile>::id).first);
    string_path effective{};if(!ini||!ini->fname()||
       !FS.update_path(effective,"$game_config$",file->config,false)||path_key(ini->fname())!=path_key(effective)||
       !ini->section_exist(rule.start)||ini->line_count(rule.start)!=rule.ini_lines||!ini->line_exist(rule.start,rule.condition)||
       !monster_section_current(*ini,rule.file,rule.start))return {};
    const auto* value=ini->r_string(rule.start,rule.condition);if(!value)return {};
    const auto descriptor=describe_monster(rule,value);if(!descriptor)return {};
    for(const auto& branch:descriptor->rows)if(!monster_section_current(*ini,rule.file,branch.next))return {};
    return descriptor;
}
inline std::optional<unsigned> monster_index(lua_State* vm,int index,unsigned bound){
    if(!index||lua_type(vm,index)!=LUA_TNUMBER)return {};
    const auto at=lua_tonumber(vm,index);
    if(!(at>=1&&at<=bound)||at!=unsigned(at))return {};return unsigned(at);
}
inline bool monster_condlist(lua_State* vm,int list,const MonsterDescriptor& descriptor){
    if(!plain(vm,list,unsigned(descriptor.rows.size())))return false;
    for(unsigned n=0;n<descriptor.rows.size();++n){
        const auto& expected=descriptor.rows[n];
        lua_rawgeti(vm,list,int(n+1));const int row=lua_gettop(vm);
        if(!plain(vm,row,3)||!field(vm,row,"section",expected.next)||!raw(vm,row,"infop_set")||!plain(vm,lua_gettop(vm),0)||
           !raw(vm,row,"infop_check")||!plain(vm,lua_gettop(vm),unsigned(expected.checks.size())))return false;
        const int checks=lua_gettop(vm);
        for(unsigned j=0;j<expected.checks.size();++j){
            const auto& condition=expected.checks[j];lua_rawgeti(vm,checks,int(j+1));const int check=lua_gettop(vm);
            if(!plain(vm,check,3)||!field(vm,check,"func",condition.distance?"dist_to_actor_le":"actor_in_zone")||!raw(vm,check,"expected")||
               !lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=condition.expected||!raw(vm,check,"params")||!plain(vm,lua_gettop(vm),1))return false;
            lua_rawgeti(vm,-1,1);
            if(condition.distance?(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=condition.distance):!text(vm,-1,condition.zone))return false;
            lua_pop(vm,4);
        }
        lua_pop(vm,3);
    }
    return true;
}
struct MonsterMatch{const MonsterAnchor* rule{};unsigned distance{};std::string zone;bool squared{};};
inline std::optional<MonsterMatch> monster_source_current(lua_State* vm,const CScriptGameObject* owner,const CScriptGameObject* actor,u16 native_id,bool stalker=false){
    if(!lua_checkstack(vm,192)||lua_gethook(vm)||!Level().name().c_str())return {};
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    auto frames=matches_monster_stack(vm,stalker);if(!frames)return {};
    auto& frame=frames->switching;
    const int st=local_at(vm,frame,"st"),list=local_at(vm,frame,"l"),condition=local_at(vm,frame,"c"),index=local_at(vm,frame,"n");
    if(!st||!list||!condition||!index||!same_field(vm,st,"logic",list))return {};
    const auto owner_wrapper=local_at(vm,frame,"npc"),actor_wrapper=local_at(vm,frame,"actor");
    if(!owner_wrapper||!actor_wrapper||!wrapper(vm,owner_wrapper,owner)||!wrapper(vm,actor_wrapper,actor)||
       !raw(vm,st,"npc")||!wrapper(vm,lua_gettop(vm),owner))return {};
    if(!raw(vm,st,"section")||lua_type(vm,-1)!=LUA_TSTRING)return {};
    std::size_t active_bytes=0,condition_bytes=0;
    const auto* active_data=lua_tolstring(vm,-1,&active_bytes);if(!active_data)return {};
    const std::string_view active(active_data,active_bytes);lua_pop(vm,1);
    if(!raw(vm,condition,"name")||lua_type(vm,-1)!=LUA_TSTRING)return {};
    const auto* condition_data=lua_tolstring(vm,-1,&condition_bytes);if(!condition_data)return {};
    const std::string_view condition_name(condition_data,condition_bytes);lua_pop(vm,1);
    // Several original files deliberately reuse the same mob_home section
    // names. Select the exact *current* db.storage INI source before a
    // section/condition match can become a candidate.
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"db"))return {};const int db=lua_gettop(vm);
    if(!same_field(vm,db,"actor",actor_wrapper)||!raw(vm,db,"storage")||!lua_istable(vm,-1))return {};
    lua_rawgeti(vm,-1,native_id);const int storage=lua_gettop(vm);
    if(stalker){
        // Independently bind the two actual running motivator frames to
        // this exact native NPC and its current storage (not a forged
        // callback that happens to invoke xr_logic with an old INI).
        const auto update_owner=local_at(vm,frames->update,"object"),update_storage=local_at(vm,frames->update,"st");
        const auto update_actor=local_at(vm,frames->update,"actor"),switched=local_at(vm,frames->update,"switched");
        const auto update_alive=local_at(vm,frames->update,"object_alive");
        const auto binder_owner=local_at(vm,frames->binder,"object"),binder_actor=local_at(vm,frames->binder,"actor");
        const auto binder_alive=local_at(vm,frames->binder,"object_alive");
        if(!update_owner||!wrapper(vm,update_owner,owner)||!update_storage||!lua_rawequal(vm,update_storage,storage)||
           !update_actor||!wrapper(vm,update_actor,actor)||!switched||!lua_isboolean(vm,switched)||lua_toboolean(vm,switched)||
           !update_alive||!lua_isboolean(vm,update_alive)||!lua_toboolean(vm,update_alive)||
           !binder_owner||!wrapper(vm,binder_owner,owner)||!binder_actor||!wrapper(vm,binder_actor,actor)||
           !binder_alive||!lua_isboolean(vm,binder_alive)||!lua_toboolean(vm,binder_alive))return {};
    }
    const MonsterAnchor* selected=nullptr;
    const auto select=[&](const auto& rules){
        for(const auto& rule:rules){
            const auto* file=encounter_file(rule.file);
            if(!file||std::string_view(file->level)!=Level().name().c_str()||frames->distance!=monster_distance(rule)||
               frames->named!=monster_named(rule)||active!=rule.start||condition_name!=rule.condition||
               !field(vm,storage,"ini_filename",file->config))continue;
            if(selected)return false;selected=&rule;
        }
        return true;
    };
    if(!(stalker?select(stalker_anchors):select(monster_anchors))||!selected)return {};
    const auto scheme=std::string_view(selected->start).substr(0,std::string_view(selected->start).find('@'));
    if(!field(vm,st,"scheme",scheme)||!plain(vm,list,selected->logic_lines)||
       !plain(vm,condition,(frames->distance||frames->named)?3:2))return {};
    const auto pos=monster_index(vm,index,selected->logic_lines);if(!pos)return {};
    lua_rawgeti(vm,list,int(*pos));if(!lua_rawequal(vm,-1,condition))return {};lua_pop(vm,1);
    const std::string scheme_name(scheme);
    if(!field(vm,storage,"active_scheme",scheme)||!field(vm,storage,"active_section",selected->start)||
       !same_field(vm,storage,scheme_name.c_str(),st)||!raw(vm,st,"ini")||!same_field(vm,storage,"ini",lua_gettop(vm)))return {};
    const auto descriptor=monster_ini(vm,lua_gettop(vm),*selected);if(!descriptor)return {};
    if(!raw(vm,condition,"condlist"))return {};const int condlist=lua_gettop(vm);
    if(!monster_condlist(vm,condlist,*descriptor))return {};
    if(frames->distance){
        if(!descriptor->distance||!raw(vm,condition,"v1")||lua_type(vm,-1)!=LUA_TNUMBER||
           lua_tonumber(vm,-1)!=descriptor->distance)return {};
        return MonsterMatch{selected,descriptor->distance,{}};
    }
    if(frames->named){
        if(descriptor->named_zone.empty()||!field(vm,condition,"v1",descriptor->named_zone))return {};
        return MonsterMatch{selected,0,descriptor->named_zone};
    }
    auto& pick=frames->picking;const auto pc=local_at(vm,pick,"condlist"),pn=local_at(vm,pick,"npc"),pa=local_at(vm,pick,"actor");
    const auto cond=local_at(vm,pick,"cond"),infop=local_at(vm,pick,"infop");
    const auto outer=monster_index(vm,local_at(vm,pick,"n"),unsigned(descriptor->rows.size()));
    if(!pc||!pn||!pa||!cond||!infop||!outer||!lua_rawequal(vm,pc,condlist)||
       !wrapper(vm,pn,owner)||!wrapper(vm,pa,actor))return {};
    const auto& branch=descriptor->rows[*outer-1];
    const auto inner=monster_index(vm,local_at(vm,pick,"inum"),unsigned(branch.checks.size()));
    if(!inner)return {};
    lua_rawgeti(vm,condlist,int(*outer));if(!lua_rawequal(vm,-1,cond)||!raw(vm,cond,"infop_check"))return {};
    lua_rawgeti(vm,-1,int(*inner));if(!lua_rawequal(vm,-1,infop))return {};
    const auto& check=branch.checks[*inner-1];
    // The executing stock actor_in_zone resolves this exact registered
    // canonical restrictor; dist_to_actor_le uses its original squared
    // native distance. Neither is a caller-supplied position or handle.
    return MonsterMatch{selected,check.distance,check.zone,bool(check.distance)};
}
template<class Monster>inline bool monster_factory(CBaseMonster& monster,CLASS_ID stock,CLASS_ID alias,const char* client,const char* script){
    if(typeid(monster)!=typeid(Monster))return false;
    const auto cls=monster.GetClassId();if(cls==stock)return true;
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    return cls==alias&&g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(cls,client,"se_monster.se_monster",script);
#else
    (void)alias;(void)client;(void)script;return false;
#endif
}
inline bool monster_kind_current(CBaseMonster& monster,const MonsterFile& file){
    switch(file.kind){
    case 0:return monster_factory<CTushkano>(monster,CLSID_AI_TUSHKANO,xray::make_clsid("SM_TUSHK"),"CTushkano","tushkano_s");
    case 1:return monster_factory<CBurer>(monster,CLSID_AI_BURER,xray::make_clsid("SM_BURER"),"CBurer","burer_s");
    case 2:return monster_factory<CSnork>(monster,CLSID_AI_SNORK,xray::make_clsid("SM_SNORK"),"CSnork","snork_s");
    case 3:return monster_factory<CChimera>(monster,CLSID_AI_CHIMERA,xray::make_clsid("SM_CHIMS"),"CChimera","chimera_s");
    case 4:return monster_factory<CPseudoGigant>(monster,CLSID_AI_GIANT,xray::make_clsid("SM_GIANT"),"CPseudoGigant","gigant_s");
    case 5:return monster_factory<CController>(monster,CLSID_AI_CONTROLLER,xray::make_clsid("SM_CONTR"),"CController","controller_s");
    case 6:return (typeid(monster)==typeid(CAI_Dog)&&monster.GetClassId()==CLSID_AI_DOG_BLACK)||
        monster_factory<CAI_Dog>(monster,CLSID_AI_DOG_RED,xray::make_clsid("SM_DOG_S"),"CAI_Dog","dog_s");
    default:return false;
    }
}
inline bool stalker_kind_current(CAI_Stalker& npc,const campaign_native::HostAgentSource& source){
    if(!(typeid(npc)==typeid(CAI_Stalker)))return false;
    const auto cls=npc.GetClassId();
    if(cls==CLSID_AI_STALKER)return source.owns(npc,true);
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    const auto* cse=dynamic_cast<const CSE_ALifeHumanStalker*>(source.host.ID_to_entity(npc.ID()));
    const auto* section=npc.cNameSect().c_str();
    return cls==xray::make_clsid("AI_STL_S")&&g_object_factory&&pSettings&&section&&*section&&
        pSettings->section_exist(section)&&pSettings->line_exist(section,"class")&&pSettings->r_clsid(section,"class")==cls&&
        g_object_factory->OXRMP_MatchesScriptPair(cls,"CAI_Stalker","se_stalker.se_stalker","script_stalker")&&
        cse&&cse->m_tClassID==cls&&cse->owner==&source.local&&cse->m_bALifeControl&&cse->m_bOnline&&cse->g_Alive()&&
        source.sim.objects().object(npc.ID(),true)==cse&&campaign_native::HostAgentSource::census_entity(*cse,AgentKind::stalker);
#else
    return false;
#endif
}
inline bool supported_monster_body(const CBaseMonster& monster){
    return typeid(monster)==typeid(CTushkano)||typeid(monster)==typeid(CBurer)||typeid(monster)==typeid(CSnork)||
        typeid(monster)==typeid(CChimera)||typeid(monster)==typeid(CPseudoGigant)||typeid(monster)==typeid(CController)||typeid(monster)==typeid(CAI_Dog);
}
inline CSpaceRestrictor* monster_zone(const MonsterMatch& match){
    if(match.zone.empty()||Level().Objects.o_count()>8192)return nullptr;
    CSpaceRestrictor* found=nullptr;
    for(u32 n=0;n<Level().Objects.o_count();++n){
        auto* obj=smart_cast<CGameObject*>(Level().Objects.o_get_by_iterator(n));
        if(!obj||!obj->cName().c_str()||std::string_view(obj->cName().c_str())!=match.zone)continue;
        if(found)return nullptr;found=dynamic_cast<CSpaceRestrictor*>(obj);if(!found)return nullptr;
    }
    const auto* file=encounter_file(match.rule->file);
    if(!found||!file||!stock_task_party::detail::zone_current(*found,stock_task_party::Rule{"",file->level,match.zone.c_str()}))return nullptr;
    return found;
}
inline bool monster_zone_wrapper(lua_State* vm,const MonsterMatch& match,const CSpaceRestrictor& zone){
    if(!lua_checkstack(vm,12)||lua_gethook(vm))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    return raw(vm,lua_gettop(vm),"db")&&raw(vm,lua_gettop(vm),"zone_by_name")&&raw(vm,lua_gettop(vm),match.zone.c_str())&&
        wrapper(vm,lua_gettop(vm),zone.OXRMP_ExistingLuaGameObject());
}
// Repeated original mob binder updates can visit the same mounted bytes
// for several NPCs in one owner Device frame. Share only exact VFS source
// verification within that frame/scope. Never cache the registry, Lua
// closure, condlist, creature, geometry, guest pose or predicate result.
struct MonsterPinFrame{
    const void* filesystem{};const void* vm{};const void* scene{};
    std::uint64_t epoch{},load{};u32 world{},frame{};
    std::array<std::optional<bool>,monster_files.size()> files{};
    std::array<std::optional<bool>,stalker_files.size()> stalkers{};
    std::optional<bool> common,stalker_common,stalker_parent,distance,zone;
};
inline thread_local MonsterPinFrame monster_pin_frame;
inline bool monster_mounted_pins(const MonsterMatch& match){
    using namespace original_surge_task;
    auto& memo=monster_pin_frame;
    if(!xr_FS||!GEnv.ScriptEngine||!g_pGameLevel||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
        memo={};return false;
    }
    const auto* vm=GEnv.ScriptEngine->lua();const auto epoch=native::connection_epoch();
    const auto world=native::ground_generation();const auto load=managed_scripted_emission::native_load_serial();
    const auto* source=encounter_file(match.rule->file);
    if(!vm||!epoch||!world||!load||!source){memo={};return false;}
    if(memo.filesystem!=xr_FS.get()||memo.vm!=vm||memo.scene!=g_pGameLevel||memo.frame!=Device.dwFrame||
       memo.epoch!=epoch||memo.world!=world||memo.load!=load){
        memo={};memo.filesystem=xr_FS.get();memo.vm=vm;memo.scene=g_pGameLevel;memo.frame=Device.dwFrame;
        memo.epoch=epoch;memo.world=world;memo.load=load;
    }
    const bool stalker=stalker_rule(*match.rule);
    auto& file=stalker?memo.stalkers[match.rule->file-monster_files.size()]:memo.files[match.rule->file];
    if(!file)file=cop_resource("$game_config$",source->config,source->pin);
    auto& common=stalker?memo.stalker_common:memo.common;
    if(!common){
        if(stalker)common=cop_resource("$game_scripts$","xr_logic.script",logic)&&
            cop_resource("$game_scripts$","xr_motivator.script",stalker_xr_motivator)&&
            cop_resource("$game_scripts$","xr_walker.script",stalker_xr_walker)&&
            cop_resource("$game_scripts$","bind_stalker.script",stalker_bind_stalker)&&
            cop_resource("$game_scripts$","se_stalker.script",stalker_se_stalker);
        else common=cop_resource("$game_scripts$","xr_logic.script",logic)&&
            cop_resource("$game_scripts$","bind_monster.script",monster_bind_monster)&&
            cop_resource("$game_scripts$","mob_walker.script",monster_mob_walker)&&cop_resource("$game_scripts$","mob_home.script",monster_mob_home)&&
            cop_resource("$game_scripts$","mob_jump.script",monster_mob_jump);
    }
    // The original underground walker files inherit their actual native
    // movement/restriction state from this included source.
    if(stalker&&std::string_view(source->level)=="jupiter_underground"){
        if(!memo.stalker_parent)memo.stalker_parent=cop_resource("$game_config$","scripts\\underpass\\pas_b400_general.ltx",stalker_underpass_general);
        if(!*memo.stalker_parent)return false;
    }
    const bool linear=match.distance&&!match.squared;
    auto& lane=linear?memo.distance:memo.zone;
    if(!lane)lane=linear?cop_resource("$game_scripts$","_g.script",cop::cover_inputs[5].pin):
        cop_resource("$game_scripts$","xr_conditions.script",cop::cover_inputs[1].pin)&&cop_resource("$game_scripts$","utils.script",utils);
    return *file&&*common&&*lane&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
}
inline bool monster_source_pins(const MonsterMatch& match){
    const auto active=std::string_view(match.rule->start).substr(0,9);
    return monster_mounted_pins(match)&&
        (stalker_rule(*match.rule)?
            managed_shelter_native::cop_cover_callback("xr_walker","set_scheme","xr_walker.script",171,202)&&
            managed_shelter_native::cop_cover_callback("xr_motivator","update_logic","xr_motivator.script",547,585):
            (active=="mob_home@"?managed_shelter_native::cop_cover_callback("mob_home","set_scheme","mob_home.script",116,129):
            managed_shelter_native::cop_cover_callback("mob_walker","set_scheme","mob_walker.script",274,289)))&&
        managed_shelter_native::cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)&&
        managed_shelter_native::cop_cover_callback("xr_logic","switch_to_section","xr_logic.script",682,710)&&
        (match.distance?(match.squared?managed_shelter_native::cop_cover_callback("xr_conditions","dist_to_actor_le","xr_conditions.script",102,108):
            managed_shelter_native::cop_cover_callback(nullptr,"distance_between","_g.script",179,181)):
            (monster_named(*match.rule)||managed_shelter_native::cop_cover_callback("xr_conditions","actor_in_zone","xr_conditions.script",190,193))&&
            managed_shelter_native::cop_cover_callback("utils","npc_in_zone","utils.script",566,568));
}
inline bool scripted_monster_party(CGameObject& monster,const CScriptGameObject* owner,const CScriptGameObject* script_actor,bool stalker=false){
    auto* human=stalker?dynamic_cast<CAI_Stalker*>(&monster):nullptr;
    auto* creature=stalker?nullptr:dynamic_cast<CBaseMonster*>(&monster);
    if(stalker?(!human||typeid(*human)!=typeid(CAI_Stalker)):(!creature||!supported_monster_body(*creature)))return false;
    auto* living=monster.cast_entity_alive();
    if(!owner_ready()||!g_actor||!living||!living->g_Alive()||!monster.getReady()||monster.getDestroy()||
       monster.OXRMP_ExistingLuaGameObject()!=owner||!g_pGameLevel||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||
       !xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!physics_world())return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
    const auto id=monster.ID();const auto observed=monster_source_current(vm,owner,script_actor,id,stalker);
    if(!observed||stalker!=stalker_rule(*observed->rule))return false;
    const auto* file=encounter_file(observed->rule->file);if(!file)return false;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);if(!source)return false;
    if(stalker?!stalker_kind_current(*human,*source):!monster_kind_current(*creature,*file))return false;
    const auto birth=source->birth(monster,stalker);if(!birth)return false;
    const auto* entity=source->sim.objects().object(id,true);
    if(!entity||source->host.ID_to_entity(id)!=entity||!entity->m_bALifeControl||!entity->m_bOnline)return false;
    auto* target=observed->distance?nullptr:monster_zone(*observed);
    if(!observed->distance&&(!target||!monster_zone_wrapper(vm,*observed,*target)))return false;
    const auto scene=g_pGameLevel;const auto story=g_actor;const auto epoch=native::connection_epoch();const auto world=native::ground_generation();
    const auto pos=monster.Position(),host_pos=story->Position();const auto target_born=target?target->spawn_time():0;
    if(!epoch||!world||!_valid(pos)||!_valid(host_pos))return false;
    const auto still=[&]{
        if(!owner_ready()||g_actor!=story||g_pGameLevel!=scene||native::connection_epoch()!=epoch||native::ground_generation()!=world||
           Level().Objects.net_Find(id)!=&monster||!living->g_Alive()||monster.getDestroy()||
           !managed_sleep_zone::detail::same_position(monster.Position(),pos)||
           !managed_sleep_zone::detail::same_position(story->Position(),host_pos))return false;
        const auto again=campaign_native::HostAgentSource::bind(*story);
        return again&&again->sim.objects().object(id,true)==entity&&again->birth(monster,stalker)==birth&&
            (!stalker||stalker_kind_current(*human,*again))&&
            (!target||(monster_zone(*observed)==target&&target->spawn_time()==target_born));
    };
    if(!still())return false;const auto step=physics_world()->StepsNum();unsigned visited=0;bool any=false,malformed=false;
    const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
        const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
        if(!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
           !native_guest_actor::valid(pose)||pose.world!=world||guest.ID()!=pose.id||cse.ID!=pose.id||&guest==story||
           guest.spatial.node_ptr||guest.getDestroy()||!guest.g_Alive()||!cse.g_Alive()||!solved.step||solved.step!=step||
           !(pose.body==solved.body)||pose.pitch!=solved.pitch||!managed_sleep_zone::detail::same_solved_position(guest.Position(),pose)){malformed=true;return;}
        const auto range=float(observed->distance);
        any=(target?managed_sleep_zone::detail::inside(*target,guest.Position()):
            (observed->squared?guest.Position().distance_to_sqr(monster.Position())<=range*range:
            guest.Position().distance_to(monster.Position())<=observed->distance))||any;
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
    if(!complete||malformed||!visited||!any||!still()||physics_world()->StepsNum()!=step||!monster_source_pins(*observed))return false;
    const auto confirmed=monster_source_current(vm,owner,script_actor,id,stalker);
    return confirmed&&confirmed->rule==observed->rule&&confirmed->distance==observed->distance&&confirmed->zone==observed->zone&&confirmed->squared==observed->squared&&
        (!target||monster_zone_wrapper(vm,*observed,*target))&&still()&&physics_world()->StepsNum()==step;
}

#include "stock_story_anomaly_native.inc"
#include "stock_story_relocation_native.inc"
#include "stock_base_alarm_native.inc"
#include "stock_smart_proximity_native.inc"
#include "stock_squad_spawn_native.inc"
#include "stock_corpse_cleanup_native.inc"
}
#endif
inline bool party_inside(const CScriptGameObject* script_zone,const CScriptGameObject* script_actor,bool exit=false)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // A stock exit on an unrelated object or during offline solo play
        // must never depend on a cooperative transport or observer frame.
        if(exit){
            if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return true;
            if(!script_zone)return false;
            auto* probe=dynamic_cast<CSpaceRestrictor*>(&script_zone->object());
            if(!probe||!probe->cName().c_str())return true;
            const Rule* known=nullptr;
            for(const auto& row:occupancy_rules)if(exit_rule(row)&&std::string_view(probe->cName().c_str())==row.owner&&
                Level().name().c_str()&&std::string_view(Level().name().c_str())==row.level){known=&row;break;}
            if(!known)return true;
            if(!native_guest_host_runtime::remote_manual_load_required()&&native_guest_host_runtime::runtime().idle()&&native::sync_members().empty())return true;
            if(!GEnv.ScriptEngine||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
            auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
            // Do not suppress a modded/unrelated negative callback just
            // because it happens to run on a familiar restrictor name.
            if(!detail::active_source(vm,*known)||!original_surge_task::cop_resource("$game_config$",known->config,known->pin))return true;
        }
        if(!script_zone||!script_actor||!g_actor||script_actor!=g_actor->OXRMP_ExistingLuaGameObject()||!g_pGameLevel)return false;
        if(auto* stalker=dynamic_cast<CAI_Stalker*>(&script_zone->object()))
            return detail::scripted_monster_party(*stalker,script_zone,script_actor,true);
        if(auto* monster=dynamic_cast<CBaseMonster*>(&script_zone->object()))
            return detail::scripted_monster_party(*monster,script_zone,script_actor);
        auto* owner=dynamic_cast<CSpaceRestrictor*>(&script_zone->object());
        if(!owner||owner->OXRMP_ExistingLuaGameObject()!=script_zone||!owner->cName().c_str())return false;
        if(!exit&&detail::base_alarm_party(*owner,script_zone,script_actor))return true;
        const std::string_view owner_name=owner->cName().c_str();
        bool candidate=false;for(const auto& r:all_rules)if(owner_name==r.owner){candidate=true;break;}
        if(!candidate||!detail::owner_ready()||!Level().name().c_str()||
           !GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const Rule* selected=nullptr;CSpaceRestrictor* target=nullptr;Descriptor descriptor;
        for(const auto& r:all_rules){
            if(exit!=exit_rule(r)||owner_name!=r.owner||std::string_view(Level().name().c_str())!=r.level||
               !detail::active_source(vm,r)||!detail::zone_current(*owner,r,r.owner))continue;
            auto* zone=detail::target_zone(*owner,r);Descriptor observed;
            if(!zone||!detail::zone_current(*zone,r,r.zone)||
               !detail::logic_current(vm,r,script_zone,script_actor,zone->OXRMP_ExistingLuaGameObject(),owner->ID(),observed)||!detail::world_flags(*g_actor,r,observed))continue;
            if(selected)return false;selected=&r;target=zone;descriptor=std::move(observed);
        }
        if(!selected||!target)return false;
        const auto id=target->ID(),owner_id=owner->ID();const auto born=target->spawn_time(),owner_born=owner->spawn_time();
        const auto* entity=Level().Server->ID_to_entity(id);const auto* owner_entity=Level().Server->ID_to_entity(owner_id);
        const auto* scene=g_pGameLevel;auto* story=g_actor;const auto epoch=native::connection_epoch();const auto world=native::ground_generation();
        const auto host_position=story->Position();if(!entity||!owner_entity||!scene||!world||!epoch||!_valid(host_position)||!physics_world())return false;
        const auto still=[&]{return detail::owner_ready()&&g_pGameLevel==scene&&g_actor==story&&native::connection_epoch()==epoch&&native::ground_generation()==world&&
            managed_sleep_zone::detail::same_position(story->Position(),host_position)&&Level().Objects.net_Find(id)==target&&Level().Server->ID_to_entity(id)==entity&&
            Level().Objects.net_Find(owner_id)==owner&&Level().Server->ID_to_entity(owner_id)==owner_entity&&owner->spawn_time()==owner_born&&
            target->spawn_time()==born&&detail::zone_current(*owner,*selected,selected->owner)&&detail::zone_current(*target,*selected,selected->zone)&&
            detail::world_flags(*story,*selected,descriptor);};
        if(!still())return false;const auto step=physics_world()->StepsNum();unsigned visited=0;bool any=false,malformed=false;
        const auto inspect=[&](const CActor& guest,const CSE_ALifeCreatureActor& cse,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            if((selected->occupancy&&!admitted)||!still()||++visited>bootstrap::max_managed_guests||!lease.alive()||lease.session()!=epoch||lease.world()!=world||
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
        if(!complete||malformed||!visited||!still()||physics_world()->StepsNum()!=step)return false;
        // An unavailable or stale party is never proof of absence. Recheck
        // even actor0 against the same physical exit shape/physics step.
        if(exit?(any||managed_sleep_zone::detail::inside(*target,story->Position())):!any)return false;
        // Only a positively solved candidate needs the private source/logic
        // proof. All other stock conditions keep their usual cost/behavior.
        Descriptor confirmed;
        if(!original_surge_task::cop_resource("$game_scripts$","xr_logic.script",logic)||
           !original_surge_task::cop_resource("$game_scripts$","sr_idle.script",idle)||!original_surge_task::cop_resource("$game_scripts$","utils.script",utils)||
           !original_surge_task::cop_resource("$game_config$",selected->config,selected->pin)||
           !managed_shelter_native::cop_cover_callback("utils","npc_in_zone","utils.script",566,568)||
           !managed_shelter_native::cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678)||
           !managed_shelter_native::cop_cover_callback("xr_logic","switch_to_section","xr_logic.script",682,710)||
           !detail::logic_current(vm,*selected,script_zone,script_actor,target->OXRMP_ExistingLuaGameObject(),owner_id,confirmed)||!same(descriptor,confirmed))return false;
        // Returning true permits the original currently executing stock
        // predicate to continue with its exact existing actor0 and condlist.
        // It is the stock script that gives the flag and switches state.
        return detail::relocation_ready(vm,*selected)&&detail::anomaly_ready(vm,*selected)&&detail::spawn_ready(vm,*selected)&&still()&&physics_world()->StepsNum()==step;
    }catch(...){return false;}
#else
    (void)script_zone;(void)script_actor;return exit;
#endif
}
}

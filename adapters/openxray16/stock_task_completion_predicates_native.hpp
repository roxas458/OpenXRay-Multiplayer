#pragma once
#include "stock_task_completion_source.hpp"
#include "stock_story_zone_native.hpp"
#include <cmath>
#include "stock_alife_condition_native.hpp"
#include "stock_level_condition_native.hpp"
#include "stock_alife_info_binding_native.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"

namespace oxrmp::stock_task_completion_predicates {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
namespace comp=stock_task_completion;
namespace orig=ground_native::cop_supply;
namespace slices=stock_alife_condition::detail;
namespace bound=stock_alife_condition::binding;
namespace level_binding=stock_level_condition::detail;
inline constexpr orig::Pin conditions{"xr_conditions.script",48295,UINT64_C(0x7a23dcc94914b744),original_surge_task::cop::cover_inputs[1].pin.sha};
struct Expected{orig::Bytes condition,squad,story,getter;};
inline std::optional<Expected> installed(comp::Condition kind){
    if(kind==comp::Condition::info)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    const auto compile=[&](const orig::Pin& pin,unsigned begin,unsigned end,const char* prefix,unsigned captures=0)->std::optional<orig::Bytes>{
        const auto body=slices::mounted_slice(pin,begin,end);if(!body)return {};
        const auto text=std::string(prefix)+*body;lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,text.data(),text.size(),"=oxrmp_task_shared_predicate")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,captures);
    };
    const bool level=kind==comp::Condition::actor_on_level;
    const auto condition=compile(conditions,level?23065:27811,level?23242:28106,"return function(actor,npc,p)");
    if(!condition)return {};Expected out;out.condition=*condition;
    if(level)return out;
    const auto squad=compile(orig::inputs[3],22243,22342,"return function(story_id)");
    const auto story=compile(orig::inputs[3],21338,21424,"return function(story_obj_id)");
    const auto getter=compile(orig::inputs[1],2583,2707,"local story_obj_registry;return function()",1);
    if(!squad||!story||!getter)return {};
    out.squad=*squad;out.story=*story;out.getter=*getter;return out;
}
inline bool code_is(lua_State* vm,int fn,const orig::Bytes& expected,unsigned captures,const char* module){
    const auto code=orig::code(vm,fn,captures);return code&&*code==expected&&orig::environment(vm,fn,module);
}
inline std::optional<std::uint16_t> object_id(lua_State* vm,int at){
    if(lua_type(vm,at)!=LUA_TNUMBER)return {};const auto id=lua_tonumber(vm,at);
    if(!std::isfinite(id)||id<0||id>=65535||std::floor(id)!=id)return {};return static_cast<std::uint16_t>(id);
}
inline bool text(lua_State* vm,int at,std::string_view name){
    std::size_t n{};if(lua_type(vm,at)!=LUA_TSTRING)return false;const auto* p=lua_tolstring(vm,at,&n);
    return p&&std::string_view(p,n)==name;
}
struct Review{const comp::Check* check;const Expected* expected;const CALifeSimulator* sim;std::optional<bool> result;unsigned squad_id{};};
inline bool level_current(lua_State* vm,int fn){
    if(!orig::resolve(vm,fn,"level"))return false;const int level=lua_gettop(vm);
    const auto& registered=level_binding::registered;
    if(registered.vm!=vm||!level_binding::rooted(vm,level,1)||!orig::raw_member(vm,level,"name"))return false;
    const int name=lua_gettop(vm);
    if(!level_binding::rooted(vm,name,2)||lua_tocfunction(vm,name)!=registered.function)return false;
    for(unsigned n=1;n<=registered.upvalues;++n){
        if(!lua_getupvalue(vm,name,int(n))||!level_binding::rooted(vm,lua_gettop(vm),int(2+n)))return false;lua_pop(vm,1);
    }
    if(lua_getupvalue(vm,name,int(registered.upvalues+1)))return false;
    // The original actor_on_level uses ordinary pairs(), never execute it
    // or a replaced Lua iterator.
    if(!orig::resolve(vm,fn,"pairs")||!lua_iscfunction(vm,-1))return false;
    const int pairs=lua_gettop(vm);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    return orig::raw_member(vm,lua_gettop(vm),"pairs")&&lua_rawequal(vm,pairs,-1);
}
inline std::optional<bool> squad_current(lua_State* vm,int fn,Review& out){
    if(!orig::resolve(vm,fn,"get_story_squad"))return {};const int squad=lua_gettop(vm);
    if(!code_is(vm,squad,out.expected->squad,0,nullptr)||!orig::resolve(vm,squad,"alife")||!bound::rooted(vm,lua_gettop(vm),17)||
       !orig::resolve(vm,squad,"get_story_object_id"))return {};
    const int story=lua_gettop(vm);
    if(!code_is(vm,story,out.expected->story,0,nullptr)||!orig::resolve(vm,story,"story_objects"))return {};
    const int module=lua_gettop(vm);
    if(!orig::module(vm,"story_objects")||!lua_rawequal(vm,module,-1)||!orig::raw_member(vm,module,"get_story_objects_registry"))return {};
    const int getter=lua_gettop(vm);
    if(!code_is(vm,getter,out.expected->getter,1,"story_objects"))return {};
    const auto* cls=orig::klass(vm,"story_objects","story_objects_registry");if(!cls)return {};
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!orig::exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry")||lua_getupvalue(vm,getter,2))return {};
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!orig::raw_member(vm,fields,"id_by_story_id")||!orig::plain(vm,lua_gettop(vm)))return {};
    const int direct=lua_gettop(vm);
    lua_pushlstring(vm,out.check->argument.data(),out.check->argument.size());lua_rawget(vm,direct);
    std::optional<std::uint16_t> id;
    if(!lua_isnil(vm,-1)){id=object_id(vm,-1);if(!id||!*id)return {};}
    lua_pop(vm,1);
    if(!orig::raw_member(vm,fields,"story_id_by_id")||!orig::plain(vm,lua_gettop(vm)))return {};
    const int reverse=lua_gettop(vm);
    for(unsigned pass=0;pass<2;++pass){
        unsigned seen=0,matches=0;const int row=pass?reverse:direct;lua_pushnil(vm);
        while(lua_next(vm,row)){
            const auto found=object_id(vm,pass?-2:-1);const auto name=pass?-1:-2;
            if(++seen>65534||!found||lua_type(vm,name)!=LUA_TSTRING)return {};
            const bool named=text(vm,name,out.check->argument);
            if(named!=(id&&*id==*found))return {};
            if(named)++matches;lua_pop(vm,1);
        }
        if(matches!=(id?1u:0u))return {};
    }
    // Prove actual stock ALife native method registration and the live
    // simulator via the original has_alife_info capture, without calling it.
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!orig::raw_member(vm,globals,"has_alife_info"))return {};
    const auto* aa=lua_getupvalue(vm,lua_gettop(vm),1);
    if(!aa||std::strcmp(aa,"aa")||!bound::lookup_bound(vm,lua_gettop(vm),out.sim))return {};
    if(!id){
        const auto& objects=out.sim->objects().objects();if(objects.size()>65534)return {};
        for(const auto& [key,entity]:objects)if(!entity||entity->ID!=key||(entity->name_replace()&&out.check->argument==entity->name_replace()))return {};
        return false; // true verified original story-registry absence
    }
    const auto* entity=out.sim->objects().object(*id,true);
    const auto* group=dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>(entity);
    if(!group||group->ID!=*id||group->m_alife_simulator!=out.sim||!group->m_bALifeControl||
       !ai().game_graph().valid_vertex_id(group->m_tGraphID))return {};
    const auto* server=Level().Server->ID_to_entity(*id);
    if((group->m_bOnline&&!server)||(server&&server!=static_cast<const CSE_Abstract*>(group)))return {};
    out.squad_id=*id;return true;
}
inline int inspect(lua_State* vm){
    try{
        auto* out=static_cast<Review*>(lua_touserdata(vm,1));if(!out||!out->check||!out->expected||!out->sim||!lua_checkstack(vm,180)||!orig::module(vm,"xr_conditions"))return 0;
        if(!orig::raw_member(vm,lua_gettop(vm),out->check->name.c_str()))return 0;const int fn=lua_gettop(vm);
        if(!code_is(vm,fn,out->expected->condition,0,"xr_conditions"))return 0;
        if(out->check->kind==comp::Condition::actor_on_level){
            if(level_current(vm,fn)&&Level().name().c_str())out->result=std::string_view(Level().name().c_str())==out->check->argument;
        }else if(out->check->kind==comp::Condition::squad_exist)out->result=squad_current(vm,fn,*out);
    }catch(...){}
    return 0;
}
inline std::optional<bool> read_observed(const comp::Check& check,unsigned* observed_squad)noexcept{
    try{
        if(!g_pGameLevel||!g_actor||g_actor->ID()!=0||!native::is_host()||!native::shared_campaign()||!native::session_ready()||
           !Level().Server||!g_ai_space||!ai().get_alife()||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
        if(check.kind==comp::Condition::info)return bool(g_actor->HasInfo(check.name.c_str()));
        const auto expected=installed(check.kind);if(!expected)return {};
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
        struct Restore{lua_State* vm;int top;bool running;~Restore(){lua_settop(vm,top);lua_gc(vm,running?LUA_GCRESTART:LUA_GCSTOP,0);}}
            guard{vm,lua_gettop(vm),lua_gc(vm,LUA_GCISRUNNING,0)!=0};
        lua_gc(vm,LUA_GCSTOP,0);Review out{&check,&*expected,ai().get_alife(),{}};
        const auto rc=lua_cpcall(vm,inspect,&out);
        if(rc||!out.result)return {};
        if(observed_squad){if(check.kind!=comp::Condition::squad_exist)return {};*observed_squad=out.squad_id;}
        return out.result;
    }catch(...){return {};}
}
// Keep a unary callable, including when passed by function pointer to
// unique_satisfied. Default arguments are not part of a function type.
inline std::optional<bool> read(const comp::Check& check)noexcept{return read_observed(check,nullptr);}
inline bool exact_checks(lua_State* vm,int row,const comp::Checks& checks){
    namespace zone=stock_story_zone::detail;
    const auto top=lua_gettop(vm);const auto verify=[&]{
        if(!zone::raw(vm,row,"infop_check")||!zone::plain(vm,lua_gettop(vm),unsigned(checks.size())))return false;const int list=lua_gettop(vm);
        for(std::size_t i=0;i<checks.size();++i){
            const auto& c=checks[i];lua_rawgeti(vm,list,int(i+1));const int entry=lua_gettop(vm);
            if(c.kind==comp::Condition::info){
                if(!zone::plain(vm,entry,2)||!zone::field(vm,entry,"name",c.name)||!zone::raw(vm,entry,"required")||
                   !lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=c.required)return false;
            }else{
                if(!zone::plain(vm,entry,3)||!zone::field(vm,entry,"func",c.name)||!zone::raw(vm,entry,"expected")||
                   !lua_isboolean(vm,-1)||bool(lua_toboolean(vm,-1))!=c.required||!zone::raw(vm,entry,"params")||
                   !zone::plain(vm,lua_gettop(vm),1))return false;
                lua_rawgeti(vm,-1,1);if(!zone::text(vm,-1,c.argument))return false;
            }
            lua_settop(vm,list);
        }
        return true;
    };
    const bool ok=verify();lua_settop(vm,top);return ok;
}
#endif
}

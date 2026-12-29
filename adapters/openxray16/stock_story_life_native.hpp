#pragma once
#include "stock_story_life_rules.hpp"
#include "stock_alife_condition_native.hpp"
#include "original_cop_surge.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "alife_object_registry.h"
namespace oxrmp::stock_story_life_condition {
namespace detail {
namespace original=ground_native::cop_supply;
namespace shared=stock_alife_condition;
using original::Bytes;
inline constexpr original::Pin conditions{"xr_conditions.script",48295,UINT64_C(0x7a23dcc94914b744),original_surge_task::cop::cover_inputs[1].pin.sha};
struct Expected{Bytes alive,story_id,registry_getter,stalker,clsid;};
inline std::optional<Expected> installed(){
    struct Slice{const original::Pin* file;unsigned begin,end;const char* prefix;unsigned captures;};
    constexpr Slice specs[]{
        {&conditions,11242,11595,"return function(actor,npc,p)",0},
        {&original::inputs[3],21338,21424,"return function(story_obj_id)",0},
        {&original::inputs[1],2583,2707,"local story_obj_registry;return function()",1},
        {&original::inputs[3],10455,10542,"local stalker_classes;return function(object,class_id)",1},
        {&original::inputs[3],7217,7279,"return function(npc)",0}
    };
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};Expected result;Bytes* const outputs[]{&result.alive,&result.story_id,&result.registry_getter,&result.stalker,&result.clsid};
    for(unsigned n=0;n<5;++n){const auto& spec=specs[n];const auto body=shared::detail::mounted_slice(*spec.file,spec.begin,spec.end);if(!body)return {};
        const auto code=std::string(spec.prefix)+*body;lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_story_life_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto actual=original::code(scratch.vm,1,spec.captures);if(!actual)return {};*outputs[n]=*actual;
    }return result;
}
inline bool code_is(lua_State* vm,int fn,const Bytes& expected,unsigned captures,const char* module){
    const auto actual=original::code(vm,fn,captures);return actual&&*actual==expected&&original::environment(vm,fn,module);
}
inline bool text(lua_State* vm,int at,std::string_view wanted){std::size_t n=0;if(lua_type(vm,at)!=LUA_TSTRING)return false;const auto* p=lua_tolstring(vm,at,&n);return p&&std::string_view(p,n)==wanted;}
inline std::optional<std::uint16_t> id(lua_State* vm,int at){
    if(lua_type(vm,at)!=LUA_TNUMBER)return {};const auto n=lua_tonumber(vm,at);
    if(!std::isfinite(n)||n<0||n>=UINT16_MAX||std::floor(n)!=n)return {};return static_cast<std::uint16_t>(n);
}
struct Read{const Rule* rule{};const Expected* expected{};const CALifeSimulator* current{};std::string_view name;
    std::optional<std::uint16_t> native;const CSE_ALifeHumanStalker* stalker{};bool alive{},ok{};};
inline bool same_module(lua_State* vm,int fn,const char* name){if(!original::resolve(vm,fn,name))return false;const int module=lua_gettop(vm);return original::module(vm,name)&&lua_rawequal(vm,module,-1)!=0;}
inline bool native_method(lua_State* vm,int userdata,const char* class_name,const char* method){
    using namespace luabind::detail;
    if(!original::member(vm,userdata,method)||!lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return false;
    const int actual=lua_gettop(vm);lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!original::raw_member(vm,lua_gettop(vm),class_name)||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(class_rep))return false;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));if(!cls||cls->get_class_type()!=class_rep::cpp_class||!cls->name()||std::strcmp(cls->name(),class_name))return false;
    cls->get_table(vm);return original::raw_member(vm,lua_gettop(vm),method)&&lua_rawequal(vm,actual,-1)!=0;
}
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));if(!out||!out->rule||!out->current||!out->expected||out->name.empty()||!lua_checkstack(vm,180))return 0;
    const auto& expected=*out->expected;const auto name=out->rule->callback.substr(8); // exact dialogs. prefix
    if(!original::module(vm,"dialogs"))return 0;
    lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,-2);const int callback=lua_gettop(vm);
    if(!same_module(vm,callback,"xr_conditions")||!original::raw_member(vm,lua_gettop(vm),"is_alive"))return 0;
    const int alive_fn=lua_gettop(vm);if(!code_is(vm,alive_fn,expected.alive,0,"xr_conditions"))return 0;
    if(!original::resolve(vm,alive_fn,"alife")||!shared::binding::rooted(vm,lua_gettop(vm),17)||!original::resolve(vm,callback,"has_alife_info"))return 0;
    const int helper=lua_gettop(vm);const auto* aa=lua_getupvalue(vm,helper,1);
    if(!aa||std::strcmp(aa,"aa")||!shared::binding::lookup_bound(vm,lua_gettop(vm),out->current))return 0;
    if(!original::resolve(vm,alive_fn,"get_story_object_id"))return 0;const int get_id=lua_gettop(vm);
    if(!code_is(vm,get_id,expected.story_id,0,nullptr)||!same_module(vm,get_id,"story_objects")||!original::raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return 0;
    const int get_registry=lua_gettop(vm);if(!code_is(vm,get_registry,expected.registry_getter,1,"story_objects"))return 0;
    const auto* registry_class=original::klass(vm,"story_objects","story_objects_registry");if(!registry_class)return 0;
    const auto* registry_up=lua_getupvalue(vm,get_registry,1);
    if(!registry_up||std::strcmp(registry_up,"story_obj_registry")||!original::exact_instance(vm,lua_gettop(vm),registry_class,"story_objects_registry")||lua_getupvalue(vm,get_registry,2))return 0;
    const int registry=lua_gettop(vm);lua_getfenv(vm,registry);const int fields=lua_gettop(vm);
    if(!original::raw_member(vm,fields,"id_by_story_id")||!original::plain(vm,lua_gettop(vm)))return 0;
    const int by_story=lua_gettop(vm);lua_pushlstring(vm,out->name.data(),out->name.size());lua_rawget(vm,by_story);
    if(!lua_isnil(vm,-1)){out->native=id(vm,-1);if(!out->native||!*out->native)return 0;}
    lua_pop(vm,1);
    // Prove both original registry directions. A missing/uninitialized or
    // contradictory row is not a dead NPC, and never enables a story choice.
    unsigned seen=0,matches=0;lua_pushnil(vm);while(lua_next(vm,by_story)){
        const auto current=id(vm,-1);if(++seen>65534||lua_type(vm,-2)!=LUA_TSTRING||!current)return 0;
        if(out->native&&*current==*out->native){if(!text(vm,-2,out->name))return 0;++matches;}
        lua_pop(vm,1);
    }if(matches!=(out->native?1u:0u))return 0;
    if(!original::raw_member(vm,fields,"story_id_by_id")||!original::plain(vm,lua_gettop(vm)))return 0;
    const int by_id=lua_gettop(vm);seen=matches=0;lua_pushnil(vm);while(lua_next(vm,by_id)){
        const auto current=id(vm,-2);if(++seen>65534||!current||lua_type(vm,-1)!=LUA_TSTRING)return 0;
        if(text(vm,-1,out->name)){if(!out->native||*current!=*out->native)return 0;++matches;}
        else if(out->native&&*current==*out->native)return 0;
        lua_pop(vm,1);
    }if(matches!=(out->native?1u:0u))return 0;
    if(!original::resolve(vm,alive_fn,"IsStalker"))return 0;const int is_stalker=lua_gettop(vm);
    if(!code_is(vm,is_stalker,expected.stalker,1,nullptr)||!original::resolve(vm,is_stalker,"get_clsid")||!code_is(vm,lua_gettop(vm),expected.clsid,0,nullptr))return 0;
    const auto* classes=lua_getupvalue(vm,is_stalker,1);if(!classes||std::strcmp(classes,"stalker_classes")||!original::plain(vm,lua_gettop(vm))||lua_getupvalue(vm,is_stalker,2))return 0;
    const int stalker_classes=lua_gettop(vm);
    if(!out->native){
        const auto& objects=out->current->objects().objects();if(objects.size()>65534)return 0;
        // Missing exact script alias is stock false, but never infer it
        // merely from missing visible NPCs or an unregistered live entity.
        for(const auto& [id,entity]:objects){if(!entity||entity->ID!=id)return 0;if(entity->name_replace()&&out->name==entity->name_replace())return 0;}
        out->ok=true;return 0;
    }
    auto* entity=out->current->objects().object(*out->native,true);auto* stalker=dynamic_cast<CSE_ALifeHumanStalker*>(entity);
    if(!stalker||stalker->ID!=*out->native||!std::isfinite(stalker->get_health())||!stalker->m_bALifeControl)return 0;
    // The original C++ server class and its actual Lua instance still use
    // the registered native clsid/alive methods, not actor or peer metadata.
    if(!luabind::get_back_reference(vm,entity))return 0;const int userdata=lua_gettop(vm);
    if(!native_method(vm,userdata,"cse_abstract","clsid")||!native_method(vm,userdata,"cse_alife_creature_abstract","alive"))return 0;
    lua_rawgeti(vm,stalker_classes,stalker->script_clsid());if(!lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return 0;
    out->stalker=stalker;out->alive=stalker->g_Alive();out->ok=true;return 0;
}
}
// A diagnostic two-key observation alone cannot authorize an interaction.
// The separately requested uniqueness scan only proves the registry component;
// the caller still needs the exact host-owned entity, profile, contact and receipt.
namespace contact_trace {
enum class Pair { unknown, mismatch, matched };
struct Probe {const detail::original::Expected* source;const char* alias;u16 object;Pair pair;bool unique{};};
inline int read_pair(lua_State* vm){
    namespace original=detail::original;
    auto* p=static_cast<Probe*>(lua_touserdata(vm,1));
    if(!p||!p->source||!p->alias||!lua_checkstack(vm,48))return 0;
    const auto* cls=original::klass(vm,"story_objects","story_objects_registry");
    if(!cls||!original::module(vm,"story_objects")||
       !original::raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return 0;
    const int getter=lua_gettop(vm);
    if(!original::original(vm,getter,*p->source,3)||!original::environment(vm,getter,"story_objects"))return 0;
    lua_settop(vm,getter);
    const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||
       !original::exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry")||lua_getupvalue(vm,getter,2))return 0;
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!original::raw_member(vm,fields,"id_by_story_id")||!original::plain(vm,lua_gettop(vm)))return 0;
    const int by_story=lua_gettop(vm);
    if(!original::raw_member(vm,lua_gettop(vm),p->alias))return 0;
    const auto forward=detail::id(vm,-1);
    if(!original::raw_member(vm,fields,"story_id_by_id")||!original::plain(vm,lua_gettop(vm)))return 0;
    const int by_id=lua_gettop(vm);lua_pushinteger(vm,p->object);lua_rawget(vm,by_id);
    if(!forward||*forward!=p->object||!detail::text(vm,-1,p->alias)){p->pair=Pair::mismatch;return 0;}
    if(p->unique){
        // Bidirectional equality alone misses another alias sharing the same live
        // native object, or a stale different object still claiming this alias.
        for(int pass=0;pass!=2;++pass){
            unsigned seen=0,matches=0;const int table=pass?by_id:by_story;
            lua_pushnil(vm);
            while(lua_next(vm,table)){
                const auto n=detail::id(vm,pass?-2:-1);const int name=pass?-1:-2;
                if(++seen>65534||!n||lua_type(vm,name)!=LUA_TSTRING)return 0;
                const bool named=detail::text(vm,name,p->alias),same=(*n==p->object);
                if(named!=same)return 0;
                if(named)++matches;
                lua_pop(vm,1);
            }
            if(matches!=1)return 0;
        }
    }
    p->pair=Pair::matched;
    return 0;
}
inline Pair observe_registered_pair(lua_State* vm,const char* alias,u16 object,bool require_unique=false)noexcept{
    try{
        if(!vm||lua_gethook(vm)||!alias||!*alias||!object||object==UINT16_MAX)return Pair::unknown;
        const auto source=detail::original::installed();if(!source)return Pair::unknown;
        Probe probe{&*source,alias,object,Pair::unknown,require_unique};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;lua_gc(vm,LUA_GCSTOP,0);
        const auto error=lua_cpcall(vm,read_pair,&probe);lua_settop(vm,top);
        if(running)lua_gc(vm,LUA_GCRESTART,0);
        return error?Pair::unknown:probe.pair;
    }catch(...){return Pair::unknown;}
}
} // namespace contact_trace
struct Result{bool passed{};std::string identity;};
template<class Read>std::optional<Result> review(lua_State* vm,std::string_view callback,Read&& read)noexcept{
    try{
        const auto* rule=find(callback);if(!rule||!vm||!g_ai_space||!ai().get_alife())return {};
        const auto* current=ai().get_alife();
        // Reuse the exact original pure-info closure and current native
        // A-Life helper proof, then prove the additional real life query.
        const stock_alife_condition::Rule source{rule->callback,0,rule->begin,rule->end,2,stock_alife_condition::Logic::either,{freedom,duty}};
        if(!stock_alife_condition::loaded(vm,source))return {};
        const auto decision=decide(*rule,std::forward<Read>(read));if(!decision)return {};
        const auto prefix="stock_monolith:"+std::string(callback)+":";
        if(decision->direct)return Result{*decision->direct,prefix+"direct:"+std::to_string(decision->leader)};
        const auto expected=detail::installed();if(!expected)return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Read proof{rule,&*expected,current,leaders[decision->leader]};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok||ai().get_alife()!=current||bool(proof.native)!=bool(proof.stalker))return {};
        if(proof.native&&(current->objects().object(*proof.native,true)!=proof.stalker||proof.stalker->g_Alive()!=proof.alive))return {};
        const bool passed=decision->invert?!proof.alive:proof.alive;
        return Result{passed,prefix+std::to_string(decision->leader)+":"+(proof.native?std::to_string(*proof.native):"absent")+":"+(proof.alive?"alive":"dead")};
    }catch(...){return {};}
}
}

#pragma once
#include "stock_actor_info_binding_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "script_binder_object.h"

namespace oxrmp::stock_actor_info_callback {
namespace detail {
namespace original=ground_native::cop_supply;
using original::Bytes;using original::Pin;
// Exact owner-supplied original binder + _g leaf ranges. No retail source
// copied. The native stock inventory-info callback only evaluates the actual
// native name() and invokes the original disabled logging function.
inline constexpr Pin binder_pin{"bind_stalker.script",19492,UINT64_C(0xb0750cee449de13d),
    {{0x79,0x17,0x76,0xde,0x47,0x4f,0x3f,0x94,0x54,0x0f,0xf2,0xe5,0x80,0x50,0x18,0x7c,0x2e,0xc8,0x76,0xe7}}};
constexpr unsigned binder_begin=5102,binder_end=5201,printf_begin=2255,printf_end=2826;
struct Expected{Bytes info,logger;};
inline std::optional<Expected> installed()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        using stock_alife_condition::detail::mounted_slice;
        const auto info=mounted_slice(binder_pin,binder_begin,binder_end);
        const auto logger=mounted_slice(original::inputs[3],printf_begin,printf_end,768);
        if(!info||!logger)return {};
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        const auto compile=[&](const std::string& input,unsigned flags)->std::optional<Bytes>{
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,input.data(),input.size(),"=oxrmp_stock_actor_info_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            return original::code(scratch.vm,1,0,flags);
        };
        const auto a=compile("return function(self,npc,info_id)"+*info,0);
        const auto b=compile("return function(fmt,...)"+*logger,2); // LuaJIT PROTO_VARARG; no upvalues/children
        const auto empty=compile("return function(fmt,...) end",2);
        if(!a||!b||!empty||!(*b==*empty))return {};
        return Expected{*a,*b};
    }catch(...){return {};}
}
struct Proof{const luabind::object* function{};const luabind::object* receiver{};CScriptBinderObject* binder{};
    const CScriptGameObject* actor{};const Expected* expected{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Proof*>(lua_touserdata(vm,1));
    if(!out||!out->function||!out->receiver||!out->binder||!out->actor||!out->expected||!lua_checkstack(vm,128))return 0;
    using namespace original;
    out->function->push(vm);const int fn=lua_gettop(vm);const auto actual=code(vm,fn,0);
    if(!actual||!(*actual==out->expected->info)||!environment(vm,fn,"bind_stalker"))return 0;
    // Existing actual actor binder's own receiver, never another script
    // table with a similarly named method. Read its Lua back-reference.
    out->receiver->push(vm);const int receiver=lua_gettop(vm);
    const auto cls=klass(vm,"bind_stalker","actor_binder");
    if(!exact_instance(vm,receiver,cls,"actor_binder")||!luabind::get_back_reference(vm,out->binder)||
       !lua_rawequal(vm,receiver,-1)||!member(vm,receiver,"info_callback")||!lua_rawequal(vm,fn,-1))return 0;
    if(!resolve(vm,fn,"printf"))return 0;const int logger=lua_gettop(vm);
    const auto logging=code(vm,logger,0,2);
    if(!logging||!(*logging==out->expected->logger)||!environment(vm,logger,nullptr))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw_member(vm,lua_gettop(vm),"printf")||!lua_rawequal(vm,logger,-1))return 0;
    // The pinned stock actor game object and actual registered native name
    // method must be unchanged. No arbitrary __index or replacement method.
    if(!module(vm,"db")||!raw_member(vm,lua_gettop(vm),"actor")||
       !binding::exact_binding(vm,lua_gettop(vm),out->actor))return 0;
    out->ok=true;return 0;
}
}
inline bool review(const luabind::object& fn,const luabind::object& receiver,CScriptBinderObject* binder,
    const CScriptGameObject* actor)noexcept{
    try{
        if(!binder||!actor||binder->m_object!=actor||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();
        if(!vm||lua_gethook(vm)||!fn.is_valid()||fn.interpreter()!=vm||!receiver.is_valid()||receiver.interpreter()!=vm)return false;
        const auto expected=detail::installed();if(!expected)return false;
        detail::Proof proof{&fn,&receiver,binder,actor,&*expected};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&proof.ok&&binder->m_object==actor;
    }catch(...){return false;}
}
}

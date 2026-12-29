#pragma once
#include <lua.hpp>
#include <luajit.h>
#include <luabind/function.hpp>

// Capture precisely the native IsImportantSave function at stock level
// registration, before scripts can replace or mutate its closure captures.
// A false flag is meaningful only with this exact live native binding.
namespace oxrmp::stock_route_autosave::binding {
inline thread_local lua_State* registered{};
inline unsigned char key{};
inline bool root_value(lua_State* vm,int at,int slot){
    lua_pushlightuserdata(vm,&key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1)){lua_pop(vm,1);return false;}
    lua_rawgeti(vm,-1,slot);const bool same=lua_rawequal(vm,at,-1)!=0;lua_pop(vm,2);return same;
}
inline int register_native(lua_State* vm){
    auto* out=static_cast<bool*>(lua_touserdata(vm,1));if(!out||!lua_checkstack(vm,48))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);lua_pushliteral(vm,"IsImportantSave");lua_rawget(vm,-2);
    const int fn=lua_gettop(vm);
    if(!lua_iscfunction(vm,fn)||!luabind::detail::is_luabind_function(vm,fn))return 0;
    lua_pushlightuserdata(vm,&key);lua_createtable(vm,12,0);const int root=lua_gettop(vm);
    lua_pushvalue(vm,fn);lua_rawseti(vm,root,1);
    unsigned n=1;for(;n<=9;++n){if(!lua_getupvalue(vm,fn,int(n)))break;if(n>8)return 0;lua_rawseti(vm,root,1+int(n));}
    lua_pushinteger(vm,int(n-1));lua_rawseti(vm,root,10);lua_rawset(vm,LUA_REGISTRYINDEX);*out=true;return 0;
}
inline void capture(lua_State* vm)noexcept{
    registered=nullptr;if(!vm||lua_gethook(vm))return;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);bool ok=false;const auto rc=lua_cpcall(vm,register_native,&ok);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(!rc&&ok)registered=vm;
}
inline bool exact(lua_State* vm,int fn){
    if(registered!=vm||!lua_iscfunction(vm,fn)||!root_value(vm,fn,1))return false;
    unsigned n=1;for(;n<=9;++n){if(!lua_getupvalue(vm,fn,int(n)))break;if(n>8||!root_value(vm,lua_gettop(vm),1+int(n)))return false;lua_pop(vm,1);}
    lua_pushlightuserdata(vm,&key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,10);const bool same=lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==n-1;
    lua_pop(vm,2);return same;
}
}

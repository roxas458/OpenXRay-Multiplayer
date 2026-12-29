#pragma once
#include <lua.hpp>
// Included only in the actual xrScriptEngine DLL. Root its own original
// math.random, table and closure captures immediately after luaopen_math
// and before any game scripts. Readiness is an inspection, never a draw.
namespace oxrmp::stock_farewell_random {
inline unsigned char root_key{};
inline bool raw(lua_State* vm,int table,const char* key){
    if(!lua_istable(vm,table))return false;
    lua_pushstring(vm,key);lua_rawget(vm,table);return true;
}
inline int capture(lua_State* vm){
    if(!lua_checkstack(vm,32))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"math")||!lua_istable(vm,-1))return 0;
    const int math=lua_gettop(vm);
    if(!raw(vm,math,"random")||!lua_iscfunction(vm,-1))return 0;
    const int fn=lua_gettop(vm);lua_createtable(vm,12,0);const int root=lua_gettop(vm);
    lua_pushvalue(vm,math);lua_rawseti(vm,root,1);
    lua_pushvalue(vm,fn);lua_rawseti(vm,root,2);
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,fn,n))break;
        if(n>8)return 0;lua_rawseti(vm,root,n+3);
    }
    lua_pushinteger(vm,n-1);lua_rawseti(vm,root,3);
    lua_pushlightuserdata(vm,&root_key);lua_pushvalue(vm,root);lua_rawset(vm,LUA_REGISTRYINDEX);
    return 0;
}
inline void capture_stock(lua_State* vm)noexcept{
    if(!vm||lua_gethook(vm))return;
    const int top=lua_gettop(vm);lua_cpcall(vm,capture,nullptr);lua_settop(vm,top);
}
struct Draw{bool consume{},ok{};unsigned value{};};
inline int access(lua_State* vm){
    auto* out=static_cast<Draw*>(lua_touserdata(vm,1));if(!out||!lua_checkstack(vm,48))return 0;
    lua_pushlightuserdata(vm,&root_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return 0;const int root=lua_gettop(vm);
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"math")||!lua_istable(vm,-1))return 0;
    const int math=lua_gettop(vm);lua_rawgeti(vm,root,1);
    if(!lua_rawequal(vm,math,-1)||!raw(vm,math,"random")||!lua_iscfunction(vm,-1))return 0;
    const int fn=lua_gettop(vm);lua_rawgeti(vm,root,2);
    if(!lua_rawequal(vm,fn,-1))return 0;
    lua_rawgeti(vm,root,3);if(lua_type(vm,-1)!=LUA_TNUMBER)return 0;
    const int count=static_cast<int>(lua_tonumber(vm,-1));if(count<0||count>8)return 0;
    for(int n=1;n<=count;++n){
        if(!lua_getupvalue(vm,fn,n))return 0;
        lua_rawgeti(vm,root,n+3);const bool same=lua_rawequal(vm,-1,-2)!=0;lua_pop(vm,2);
        if(!same)return 0;
    }
    if(lua_getupvalue(vm,fn,count+1))return 0;
    if(out->consume){
        lua_pushvalue(vm,fn);lua_pushinteger(vm,1);lua_pushinteger(vm,99);
        if(lua_pcall(vm,2,1,0)||lua_type(vm,-1)!=LUA_TNUMBER)return 0;
        const double k=lua_tonumber(vm,-1);
        if(k<1||k>99||k!=static_cast<unsigned>(k))return 0;out->value=static_cast<unsigned>(k);
    }
    out->ok=true;return 0;
}
inline bool verified(lua_State* vm,bool consume,unsigned& result)noexcept{
    if(!vm||lua_gethook(vm))return false;
    Draw out{consume};const int top=lua_gettop(vm);
    const int rc=lua_cpcall(vm,access,&out);lua_settop(vm,top);
    if(rc||!out.ok)return false;result=out.value;return true;
}
}

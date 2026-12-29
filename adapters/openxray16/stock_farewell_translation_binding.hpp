#pragma once
#include <lua.hpp>
// Root the actual stock game.translate_string function during xrGame
// registration. The provider calls StringTable directly (the exact C++
// binding body), but only while the live namespace resolves this function.
namespace oxrmp::stock_farewell_translation {
inline unsigned char root_key{};
inline bool raw(lua_State* vm,int table,const char* key){
    if(!lua_istable(vm,table))return false;
    lua_pushstring(vm,key);lua_rawget(vm,table);return true;
}
inline int capture(lua_State* vm){
    if(!lua_checkstack(vm,32))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"game")||!lua_istable(vm,-1))return 0;
    const int game=lua_gettop(vm);
    if(!raw(vm,game,"translate_string")||!lua_iscfunction(vm,-1))return 0;
    const int fn=lua_gettop(vm);lua_createtable(vm,12,0);const int root=lua_gettop(vm);
    lua_pushvalue(vm,game);lua_rawseti(vm,root,1);lua_pushvalue(vm,fn);lua_rawseti(vm,root,2);
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,fn,n))break;
        if(n>8)return 0;lua_rawseti(vm,root,n+3);
    }
    lua_pushinteger(vm,n-1);lua_rawseti(vm,root,3);
    lua_pushlightuserdata(vm,&root_key);lua_pushvalue(vm,root);lua_rawset(vm,LUA_REGISTRYINDEX);return 0;
}
inline void capture_stock(lua_State* vm)noexcept{
    if(!vm||lua_gethook(vm))return;
    const int top=lua_gettop(vm);lua_cpcall(vm,capture,nullptr);lua_settop(vm,top);
}
inline bool exact(lua_State* vm,int table){
    const int top=lua_gettop(vm);
    lua_pushlightuserdata(vm,&root_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1)){lua_settop(vm,top);return false;}const int root=lua_gettop(vm);
    lua_rawgeti(vm,root,1);bool ok=lua_rawequal(vm,table,-1)&&raw(vm,table,"translate_string")&&lua_iscfunction(vm,-1);
    if(ok){
        const int fn=lua_gettop(vm);lua_rawgeti(vm,root,2);ok=lua_rawequal(vm,fn,-1)!=0;
        lua_rawgeti(vm,root,3);const int count=static_cast<int>(lua_tonumber(vm,-1));
        if(lua_type(vm,-1)!=LUA_TNUMBER||count<0||count>8)ok=false;
        for(int n=1;ok&&n<=count;++n){
            if(!lua_getupvalue(vm,fn,n)){ok=false;break;}
            lua_rawgeti(vm,root,n+3);ok=lua_rawequal(vm,-1,-2)!=0;lua_pop(vm,2);
        }
        if(ok&&lua_getupvalue(vm,fn,count+1))ok=false;
    }
    lua_settop(vm,top);return ok;
}
}

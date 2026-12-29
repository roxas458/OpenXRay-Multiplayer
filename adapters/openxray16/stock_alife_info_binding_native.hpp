#pragma once
#include "alife_simulator.h"
#include <luabind/detail/class_rep.hpp>
#include <luabind/detail/object_rep.hpp>
#include <luabind/function.hpp>
#include <lua.hpp>
#include <luajit.h>
#include <cstring>

// Capture the stock registered C++ simulator class and raw instance member
// binding before any script can shadow it. Never invoke __index or has_info.
namespace oxrmp::stock_alife_condition::binding {
using namespace luabind::detail;
inline thread_local lua_State* registered_vm{};
inline unsigned char registration_key{};
inline bool raw(lua_State* vm,int table,const char* key){
    if(!lua_istable(vm,table))return false;
    lua_pushstring(vm,key);lua_rawget(vm,table);return true;
}
inline bool rooted(lua_State* vm,int at,int slot){
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1)){lua_pop(vm,1);return false;}
    lua_rawgeti(vm,-1,slot);const bool same=lua_rawequal(vm,at,-1)!=0;lua_pop(vm,2);return same;
}
inline bool plain_class(lua_State* vm,int at){
    return lua_type(vm,at)==LUA_TUSERDATA&&lua_objlen(vm,at)==sizeof(class_rep)&&is_class_rep(vm,at);
}
// Slot layout: class, method table, instance metatable, method, raw index,
// numeric luabind tag, method upvalues. Root all these in the actual VM.
inline int inspect_registration(lua_State* vm){
    auto* out=static_cast<bool*>(lua_touserdata(vm,1));if(!out||!lua_checkstack(vm,48))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"alife_simulator")||!plain_class(vm,lua_gettop(vm)))return 0;
    const int cls=lua_gettop(vm);const auto* rep=static_cast<class_rep*>(lua_touserdata(vm,cls));
    if(!rep||rep->get_class_type()!=class_rep::cpp_class||!rep->name()||std::strcmp(rep->name(),"alife_simulator")||!rep->bases().empty())return 0;
    rep->get_table(vm);const int members=lua_gettop(vm);
    if(!raw(vm,members,"has_info")||!lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return 0;
    const int method=lua_gettop(vm);
    // Optional distinct native story lookup functions are rooted alongside
    // the already reviewed info query; missing lookup never disables the
    // existing pure-info path.
    int lookup=0,global_alife=0;
    if(raw(vm,members,"object")&&lua_iscfunction(vm,-1)&&is_luabind_function(vm,-1))lookup=lua_gettop(vm);
    if(raw(vm,globals,"alife")&&lua_iscfunction(vm,-1)&&is_luabind_function(vm,-1))global_alife=lua_gettop(vm);
    lua_rawgeti(vm,LUA_REGISTRYINDEX,rep->metatable_ref());const int meta=lua_gettop(vm);
    if(!raw(vm,meta,"__index")||!lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return 0;
    const int index=lua_gettop(vm);
    lua_rawgeti(vm,meta,1);const int tag=lua_gettop(vm);
    if(!lua_iscfunction(vm,tag)||lua_tocfunction(vm,tag)!=lua_tocfunction(vm,index)||lua_getupvalue(vm,tag,1))return 0;
    lua_pushlightuserdata(vm,&registration_key);lua_createtable(vm,16,0);
    const int root=lua_gettop(vm);
    const int slots[]{cls,members,meta,method,index,tag};
    for(int n=0;n<6;++n){lua_pushvalue(vm,slots[n]);lua_rawseti(vm,root,n+1);}
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,method,int(n)))break;
        if(n>8)return 0;
        lua_rawseti(vm,root,int(6+n));
    }
    lua_pushinteger(vm,int(n-1));lua_rawseti(vm,root,15);
    if(lookup&&global_alife){
        lua_pushvalue(vm,lookup);lua_rawseti(vm,root,16);lua_pushvalue(vm,global_alife);lua_rawseti(vm,root,17);
        // Root both exact closures and their native luabind captures. A
        // script-rebound lookup must not authorize terrain or story reads.
        for(int pass=0;pass<2;++pass){
            const int fn=pass?global_alife:lookup,offset=pass?27:18;unsigned n=1;
            for(;n<=9;++n){if(!lua_getupvalue(vm,fn,int(n)))break;if(n>8)return 0;lua_rawseti(vm,root,offset+int(n));}
            lua_pushinteger(vm,n-1);lua_rawseti(vm,root,offset);
        }
    }
    lua_rawset(vm,LUA_REGISTRYINDEX);*out=true;return 0;
}
inline void capture_registered_alife_info(lua_State* vm)noexcept{
    registered_vm=nullptr;
    if(!vm||lua_gethook(vm))return;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);bool ok=false;const auto rc=lua_cpcall(vm,inspect_registration,&ok);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(!rc&&ok)registered_vm=vm;
}
// The pinned Luabind push_new_instance sets the exact class table as
// uservalue and the registered native instance metatable. Writes can add
// a private uservalue table whose metatable is that class table. Inspect
// both raw alternatives and require the original method, C++ instance and
// current simulator. Rebound or foreign simulator objects cannot authorize.
inline bool exact_binding(lua_State* vm,int userdata,const CALifeSimulator* current){
    if(!current||registered_vm!=vm||lua_type(vm,userdata)!=LUA_TUSERDATA||
       lua_objlen(vm,userdata)!=sizeof(object_rep)||!lua_getmetatable(vm,userdata))return false;
    const int meta=lua_gettop(vm);
    if(!rooted(vm,meta,3)||!raw(vm,meta,"__index")||!rooted(vm,lua_gettop(vm),5)||
       !lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return false;
    lua_rawgeti(vm,meta,1);
    if(!rooted(vm,lua_gettop(vm),6)||!lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"alife_simulator")||!rooted(vm,lua_gettop(vm),1))return false;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));
    const auto* instance=get_instance(vm,userdata);
    if(!cls||!instance||instance->crep()!=cls||
       instance->get_instance(registered_class<CALifeSimulator>::id).first!=current)return false;
    cls->get_table(vm);const int members=lua_gettop(vm);
    if(!rooted(vm,members,2)||!raw(vm,members,"has_info")||!rooted(vm,lua_gettop(vm),4))return false;
    const int method=lua_gettop(vm);
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,method,int(n)))break;
        if(n>8||!rooted(vm,lua_gettop(vm),int(6+n)))return false;
        lua_pop(vm,1);
    }
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,15);if(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=n-1)return false;
    lua_getfenv(vm,userdata);const int fields=lua_gettop(vm);
    if(!lua_istable(vm,fields))return false;
    if(!lua_rawequal(vm,fields,members)){
        if(!lua_getmetatable(vm,fields)||!lua_rawequal(vm,-1,members)||!raw(vm,fields,"has_info"))return false;
        if(!lua_isnil(vm,-1)&&!lua_rawequal(vm,-1,method))return false;
    }
    return true;
}
inline bool lookup_captures(lua_State* vm,int fn,int offset){
    unsigned n=1;
    for(;n<=9;++n){if(!lua_getupvalue(vm,fn,int(n)))break;if(n>8||!rooted(vm,lua_gettop(vm),offset+int(n)))return false;lua_pop(vm,1);}
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,offset);const bool same=lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==n-1;lua_pop(vm,2);return same;
}
inline bool lookup_bound(lua_State* vm,int userdata,const CALifeSimulator* current){
    if(!exact_binding(vm,userdata,current))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw(vm,globals,"alife")||!rooted(vm,lua_gettop(vm),17)||!lookup_captures(vm,lua_gettop(vm),27)||!raw(vm,globals,"alife_simulator")||!rooted(vm,lua_gettop(vm),1))return false;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));if(!cls)return false;
    cls->get_table(vm);const int methods=lua_gettop(vm);
    if(!rooted(vm,methods,2)||!raw(vm,methods,"object")||!rooted(vm,lua_gettop(vm),16)||!lookup_captures(vm,lua_gettop(vm),18))return false;
    const int original=lua_gettop(vm);lua_getfenv(vm,userdata);const int fields=lua_gettop(vm);
    if(!lua_rawequal(vm,fields,methods)){
        if(!lua_getmetatable(vm,fields)||!lua_rawequal(vm,-1,methods)||!raw(vm,fields,"object"))return false;
        if(!lua_isnil(vm,-1)&&!lua_rawequal(vm,-1,original))return false;
    }
    return true;
}
}

namespace oxrmp::stock_alife_condition {
inline void capture_registered_alife_info(lua_State* vm)noexcept{binding::capture_registered_alife_info(vm);}
}

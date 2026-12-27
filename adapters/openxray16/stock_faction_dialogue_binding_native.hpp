#pragma once
#include "script_game_object.h"
#include "alife_space.h"
#include <luabind/detail/class_rep.hpp>
#include <luabind/detail/object_rep.hpp>
#include <luabind/function.hpp>
#include <lua.hpp>
#include <luajit.h>
#include <cstring>

// Capture the stock registered C++ game-object class and raw instance member
// binding before any script can shadow it. Never invoke __index or relation.
namespace oxrmp::stock_faction_dialogue::binding {
struct Constant{const char* name;int value;};
inline constexpr Constant constants[]{{"friend",int(ALife::eRelationTypeFriend)},{"neutral",int(ALife::eRelationTypeNeutral)},{"enemy",int(ALife::eRelationTypeEnemy)}};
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
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"game_object")||!plain_class(vm,lua_gettop(vm)))return 0;
    const int cls=lua_gettop(vm);const auto* rep=static_cast<class_rep*>(lua_touserdata(vm,cls));
    if(!rep||rep->get_class_type()!=class_rep::cpp_class||!rep->name()||std::strcmp(rep->name(),"game_object")||!rep->bases().empty())return 0;
    rep->get_table(vm);const int members=lua_gettop(vm);
    if(!raw(vm,members,"relation")||!lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return 0;
    const int method=lua_gettop(vm);
    if(!raw(vm,members,"id")||!lua_iscfunction(vm,-1)||!is_luabind_function(vm,-1))return 0;
    const int id_method=lua_gettop(vm);
    lua_rawgeti(vm,LUA_REGISTRYINDEX,rep->metatable_ref());const int meta=lua_gettop(vm);
    if(!raw(vm,meta,"__index")||!lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return 0;
    const int index=lua_gettop(vm);
    lua_rawgeti(vm,meta,1);const int tag=lua_gettop(vm);
    if(!lua_iscfunction(vm,tag)||lua_tocfunction(vm,tag)!=lua_tocfunction(vm,index)||lua_getupvalue(vm,tag,1))return 0;
    if(!lua_getmetatable(vm,cls))return 0;
    const int static_meta=lua_gettop(vm);if(!raw(vm,static_meta,"__index")||!lua_iscfunction(vm,-1))return 0;
    const int static_index=lua_gettop(vm);
    lua_pushlightuserdata(vm,&registration_key);lua_createtable(vm,36,0);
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
    lua_pushvalue(vm,static_meta);lua_rawseti(vm,root,16);lua_pushvalue(vm,static_index);lua_rawseti(vm,root,17);
    n=1;for(;n<=9;++n){if(!lua_getupvalue(vm,static_index,int(n)))break;if(n>8)return 0;lua_rawseti(vm,root,int(17+n));}
    lua_pushinteger(vm,int(n-1));lua_rawseti(vm,root,26);
    lua_pushvalue(vm,id_method);lua_rawseti(vm,root,27);
    n=1;for(;n<=9;++n){if(!lua_getupvalue(vm,id_method,int(n)))break;if(n>8)return 0;lua_rawseti(vm,root,int(27+n));}
    lua_pushinteger(vm,int(n-1));lua_rawseti(vm,root,36);
    lua_rawset(vm,LUA_REGISTRYINDEX);*out=true;return 0;
}
inline void capture_registered_story_relation(lua_State* vm)noexcept{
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
// existing actual story contact or actor object. Rebound or foreign Lua game objects cannot authorize.
inline bool exact_binding(lua_State* vm,int userdata,const CScriptGameObject* current,bool native_id=false){
    const char* member_name=native_id?"id":"relation";const int method_slot=native_id?27:4;
    const int captures_slot=native_id?27:6,count_slot=native_id?36:15;
    if(!current||registered_vm!=vm||lua_type(vm,userdata)!=LUA_TUSERDATA||
       lua_objlen(vm,userdata)!=sizeof(object_rep)||!lua_getmetatable(vm,userdata))return false;
    const int meta=lua_gettop(vm);
    if(!rooted(vm,meta,3)||!raw(vm,meta,"__index")||!rooted(vm,lua_gettop(vm),5)||
       !lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return false;
    lua_rawgeti(vm,meta,1);
    if(!rooted(vm,lua_gettop(vm),6)||!lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),"game_object")||!rooted(vm,lua_gettop(vm),1))return false;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,-1));
    const auto* instance=get_instance(vm,userdata);
    if(!cls||!instance||instance->crep()!=cls||
       instance->get_instance(registered_class<CScriptGameObject>::id).first!=current)return false;
    cls->get_table(vm);const int members=lua_gettop(vm);
    if(!rooted(vm,members,2)||!raw(vm,members,member_name)||!rooted(vm,lua_gettop(vm),method_slot))return false;
    const int method=lua_gettop(vm);
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,method,int(n)))break;
        if(n>8||!rooted(vm,lua_gettop(vm),int(captures_slot+n)))return false;
        lua_pop(vm,1);
    }
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;
    lua_rawgeti(vm,-1,count_slot);if(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=n-1)return false;
    lua_getfenv(vm,userdata);const int fields=lua_gettop(vm);
    if(!lua_istable(vm,fields))return false;
    if(!lua_rawequal(vm,fields,members)){
        if(!lua_getmetatable(vm,fields)||!lua_rawequal(vm,-1,members)||!raw(vm,fields,member_name))return false;
        if(!lua_isnil(vm,-1)&&!lua_rawequal(vm,-1,method))return false;
    }
    return true;
}
inline bool exact_id(lua_State* vm,int userdata,const CScriptGameObject* current){return exact_binding(vm,userdata,current,true);}
inline bool exact_constants(lua_State* vm,int class_index){
    if(registered_vm!=vm||!rooted(vm,class_index,1)||!lua_getmetatable(vm,class_index)||!rooted(vm,lua_gettop(vm),16)||
       !raw(vm,lua_gettop(vm),"__index")||!rooted(vm,lua_gettop(vm),17)||!lua_iscfunction(vm,-1))return false;
    const int closure=lua_gettop(vm);unsigned n=1;
    for(;n<=9;++n){if(!lua_getupvalue(vm,closure,int(n)))break;if(n>8||!rooted(vm,lua_gettop(vm),int(17+n)))return false;lua_pop(vm,1);}
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;lua_rawgeti(vm,-1,26);if(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=n-1)return false;
    const auto* cls=static_cast<class_rep*>(lua_touserdata(vm,class_index));if(!cls)return false;
    const auto& values=cls->static_constants();
    for(const auto& want:constants){unsigned matches=0;for(const auto& row:values)if(row.first&&!std::strcmp(row.first,want.name)){if(row.second!=want.value)return false;++matches;}
        if(matches!=1)return false;
        // The real enum lookup falls through the original native class;
        // a raw table override of a relation number is not accepted.
        cls->get_default_table(vm);if(!raw(vm,lua_gettop(vm),want.name)||(!lua_isnil(vm,-1)&&(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=want.value)))return false;lua_pop(vm,2);
        cls->get_table(vm);if(!raw(vm,lua_gettop(vm),want.name)||(!lua_isnil(vm,-1)&&(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=want.value)))return false;lua_pop(vm,2);
    }return true;
}

}

namespace oxrmp::stock_faction_dialogue {
inline void capture_registered_story_relation(lua_State* vm)noexcept{binding::capture_registered_story_relation(vm);}
}

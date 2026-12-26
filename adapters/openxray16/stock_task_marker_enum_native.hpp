#pragma once
#include "xrScriptEngine/script_space.hpp"
#include <lua.hpp>
#include <luajit.h>
#include <cstring>
#include <optional>
#include <string_view>

namespace oxrmp::typed_stock_quest::marker_enum {
// Exact built-in enum identity captured immediately after the pinned ALife
// exporter registers the actual C++ story_ids class. One private native
// registry entry roots the class/metatable/closure for this VM (replaced on
// registration, released by stock VM destruction). Current raw values must
// be identical to those objects before dereferencing any class representation.
struct Stamp{
    lua_State* vm{};const void* native_class{};const void* metatable{};const void* index{};lua_CFunction function{};unsigned upvalues{};
    bool operator==(const Stamp& b)const noexcept{return vm==b.vm&&native_class==b.native_class&&metatable==b.metatable&&index==b.index&&function==b.function&&upvalues==b.upvalues;}
};
inline thread_local Stamp registered{};
inline unsigned char registration_key{}; // single registry slot per actual VM, not a Lua-visible string
inline bool same_registered_value(lua_State* vm,int index,int slot){
    lua_pushlightuserdata(vm,&registration_key);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1)){lua_pop(vm,1);return false;}
    lua_rawgeti(vm,-1,slot);const bool same=lua_rawequal(vm,index,-1)!=0;lua_pop(vm,2);return same;
}
inline bool root_registered_values(lua_State* vm,int klass,int meta,int index,unsigned upvalues){
    lua_pushlightuserdata(vm,&registration_key);lua_createtable(vm,static_cast<int>(3+upvalues),0);
    lua_pushvalue(vm,klass);lua_rawseti(vm,-2,1);
    lua_pushvalue(vm,meta);lua_rawseti(vm,-2,2);
    lua_pushvalue(vm,index);lua_rawseti(vm,-2,3);
    for(unsigned n=1;n<=upvalues;++n){
        if(!lua_getupvalue(vm,index,static_cast<int>(n)))return false;
        lua_rawseti(vm,-2,static_cast<int>(3+n));
    }
    lua_rawset(vm,LUA_REGISTRYINDEX); // replaces only our prior slot, no repeated unbounded registrations
    return true;
}
struct Read{
    const Stamp* expected{};std::string_view symbol{};int value{};std::size_t count{};Stamp actual{};bool ok{};
};
inline bool raw_symbol(lua_State* vm,std::string_view name,int expected){
    if(!lua_istable(vm,-1))return false;
    lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,-2);
    const bool match=lua_isnil(vm,-1)||(lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==expected);
    lua_pop(vm,2);return match; // no raw member shadows the original constant with a different value
}
inline int read(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));if(!out||!lua_checkstack(vm,8))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);lua_pushliteral(vm,"story_ids");lua_rawget(vm,-2);lua_remove(vm,-2);
    // In a later read, never cast a replacement userdata merely because it
    // resembles a Luabind class. Its actual address must be the one captured
    // by the original C++ exporter, with the original native metatable.
    const int klass=lua_gettop(vm);
    if(out->expected&&(lua_touserdata(vm,-1)!=out->expected->native_class||!same_registered_value(vm,klass,1)))return 0;
    using namespace luabind::detail;
    if(lua_type(vm,-1)!=LUA_TUSERDATA||!is_class_rep(vm,-1))return 0;
    auto* crep=static_cast<class_rep*>(lua_touserdata(vm,-1));
    if(!crep||crep->get_class_type()!=class_rep::cpp_class||!crep->name()||std::strcmp(crep->name(),"story_ids")||!crep->bases().empty())return 0;
    if(!lua_getmetatable(vm,-1))return 0;
    const int meta_index=lua_gettop(vm);const auto* meta=lua_topointer(vm,-1);lua_pushliteral(vm,"__index");lua_rawget(vm,-2);
    const int closure_index=lua_gettop(vm);
    if(!lua_iscfunction(vm,-1))return 0; // never a script closure
    unsigned upvalues=0;
    for(unsigned n=1;n<=9;++n){
        if(!lua_getupvalue(vm,closure_index,static_cast<int>(n)))break;
        if(n>8||(out->expected&&!same_registered_value(vm,lua_gettop(vm),static_cast<int>(3+n))))return 0;
        ++upvalues;lua_pop(vm,1);
    }
    out->actual={vm,crep,meta,lua_topointer(vm,-1),lua_tocfunction(vm,-1),upvalues};
    if(!out->actual.metatable||!out->actual.index||!out->actual.function)return 0;
    if(out->expected){
        if(!same_registered_value(vm,meta_index,2)||!same_registered_value(vm,closure_index,3)||!(out->actual==*out->expected)||out->symbol.empty()||out->symbol.size()>128||out->value<0||!out->count||out->count>8193)return 0;
        // Same pinned read-only class_rep APIs as xrScriptEngine's native
        // BindingsDumper. Never invoke __index or a Lua callback.
        const auto& constants=crep->static_constants();if(constants.size()!=out->count)return 0;
        unsigned matches=0;
        for(const auto& item:constants)if(item.first&&out->symbol==item.first){if(item.second!=out->value)return 0;++matches;}
        if(matches!=1)return 0;
        lua_pop(vm,2);
        crep->get_default_table(vm);if(!raw_symbol(vm,out->symbol,out->value))return 0;
        crep->get_table(vm);if(!raw_symbol(vm,out->symbol,out->value))return 0;
    }else if(!root_registered_values(vm,klass,meta_index,closure_index,upvalues))return 0;
    out->ok=true;return 0;
}
inline std::optional<Stamp> inspect(lua_State* vm,const Stamp* expected=nullptr,std::string_view symbol={},int value=0,std::size_t count=0)noexcept{
    if(!vm||lua_gethook(vm)||(expected&&expected->vm!=vm))return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);Read proof{expected,symbol,value,count};const auto rc=lua_cpcall(vm,read,&proof);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !rc&&proof.ok?std::optional<Stamp>(proof.actual):std::nullopt;
}
inline void capture_registered_story_enum(lua_State* vm)noexcept{registered=inspect(vm).value_or(Stamp{});}
inline std::optional<Stamp> checked_story_enum(lua_State* vm,std::string_view symbol,int value,std::size_t count)noexcept{
    if(!registered.vm||!registered.native_class)return {};
    return inspect(vm,&registered,symbol,value,count);
}
}

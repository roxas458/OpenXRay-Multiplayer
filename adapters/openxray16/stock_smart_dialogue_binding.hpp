#pragma once
#include <luabind/detail/class_rep.hpp>
#include <luabind/detail/object_rep.hpp>
#include <luabind/function.hpp>
#include <lua.hpp>
#include <luajit.h>
#include <cstring>

// Capture the actual CoP-compatible CSE name and smart-terrain property
// at their original native exports. The evaluator will not invoke Lua or
// __index: it proves the same raw property getter and real native instance.
namespace oxrmp::stock_smart_dialogue::binding {
using namespace luabind::detail;
struct Member {const char* cls;const char* field;bool property;};
inline constexpr Member specs[]{{"cse_abstract","name",false},{"cse_alife_monster_abstract","m_smart_terrain_id",true}};
inline unsigned char roots[2]{};
inline bool raw(lua_State* vm,int table,const char* key){
    if(!lua_istable(vm,table))return false;
    lua_pushstring(vm,key);lua_rawget(vm,table);return true;
}
inline bool closure_image(lua_State* vm,int fn,int image,bool write){
    if(!lua_iscfunction(vm,fn))return false;
    if(write){lua_pushvalue(vm,fn);lua_rawseti(vm,image,1);}
    else{lua_rawgeti(vm,image,1);const bool same=lua_rawequal(vm,fn,-1)!=0;lua_pop(vm,1);if(!same)return false;}
    unsigned n=1;
    for(;n<=9;++n){
        if(!lua_getupvalue(vm,fn,int(n)))break;
        if(n>8)return false;
        if(write)lua_rawseti(vm,image,int(2+n));
        else{lua_rawgeti(vm,image,int(2+n));const bool same=lua_rawequal(vm,-1,-2)!=0;lua_pop(vm,2);if(!same)return false;}
    }
    if(write){lua_pushinteger(vm,n-1);lua_rawseti(vm,image,2);}
    else{lua_rawgeti(vm,image,2);const bool same=lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==n-1;lua_pop(vm,1);if(!same)return false;}
    return true;
}
inline bool checked_function(lua_State* vm,int fn,int root,bool write,bool property){
    if(property?lua_tocfunction(vm,fn)!=&property_tag:!is_luabind_function(vm,fn))return false;
    if(!closure_image(vm,fn,root,write))return false;
    // Luabind property_tag holds native getter/setter closures. Root their
    // own function_object captures as well, not merely the property tag.
    if(property)for(int n=1;n<=2;++n){
        if(!lua_getupvalue(vm,fn,n)||!is_luabind_function(vm,-1))return false;
        const int getter=lua_gettop(vm);
        if(write)lua_createtable(vm,10,0);else lua_rawgeti(vm,root,10+n);
        const int nested=lua_gettop(vm);
        if(!lua_istable(vm,nested)||!closure_image(vm,getter,nested,write))return false;
        if(write)lua_rawseti(vm,root,10+n);else lua_pop(vm,1);
        lua_pop(vm,1);
    }
    return true;
}
inline int capture(lua_State* vm){
    const auto* which=static_cast<const unsigned*>(lua_touserdata(vm,1));
    if(!which||*which>=2||!lua_checkstack(vm,64))return 0;
    const auto& spec=specs[*which];
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw(vm,lua_gettop(vm),spec.cls)||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(class_rep)||!is_class_rep(vm,-1))return 0;
    const int cls=lua_gettop(vm);const auto* rep=static_cast<const class_rep*>(lua_touserdata(vm,cls));
    if(!rep||rep->get_class_type()!=class_rep::cpp_class||!rep->name()||std::strcmp(rep->name(),spec.cls))return 0;
    rep->get_table(vm);const int members=lua_gettop(vm);
    if(!raw(vm,members,spec.field)||!lua_iscfunction(vm,-1))return 0;const int fn=lua_gettop(vm);
    lua_rawgeti(vm,LUA_REGISTRYINDEX,rep->metatable_ref());const int meta=lua_gettop(vm);
    if(!raw(vm,meta,"__index")||!lua_iscfunction(vm,-1)||lua_getupvalue(vm,-1,1))return 0;const int idx=lua_gettop(vm);
    lua_rawgeti(vm,meta,1);if(lua_tocfunction(vm,-1)!=lua_tocfunction(vm,idx)||lua_getupvalue(vm,-1,1))return 0;
    lua_createtable(vm,16,0);const int root=lua_gettop(vm);
    if(!checked_function(vm,fn,root,true,spec.property))return 0;
    lua_pushvalue(vm,cls);lua_rawseti(vm,root,13);
    lua_pushvalue(vm,members);lua_rawseti(vm,root,14);
    lua_pushvalue(vm,idx);lua_rawseti(vm,root,15);
    lua_pushlightuserdata(vm,&roots[*which]);lua_pushvalue(vm,root);lua_rawset(vm,LUA_REGISTRYINDEX);
    return 0;
}
inline void capture_stock(lua_State* vm,unsigned which)noexcept{
    if(!vm||which>=2||lua_gethook(vm))return;
    const int top=lua_gettop(vm);lua_cpcall(vm,capture,&which);lua_settop(vm,top);
}
// For a derived script class, require its real Luabind class table and
// native instance metatable, as well as a raw resolved member exactly
// matching the rooted base. Arbitrary Lua property overrides fail closed.
template<class Native> bool exact(lua_State* vm,int userdata,unsigned which,const Native* expected){
    if(which>=2||!expected||lua_type(vm,userdata)!=LUA_TUSERDATA||lua_objlen(vm,userdata)!=sizeof(object_rep))return false;
    const auto* obj=get_instance(vm,userdata);const auto* cls=obj?obj->crep():nullptr;
    if(!cls||obj->get_instance(registered_class<Native>::id).first!=expected||!lua_getmetatable(vm,userdata))return false;
    const int meta=lua_gettop(vm);lua_rawgeti(vm,LUA_REGISTRYINDEX,cls->metatable_ref());
    if(!lua_rawequal(vm,meta,-1))return false;
    const auto& spec=specs[which];
    lua_pushlightuserdata(vm,&roots[which]);lua_rawget(vm,LUA_REGISTRYINDEX);
    if(!lua_istable(vm,-1))return false;const int root=lua_gettop(vm);
    lua_rawgeti(vm,root,15);const auto original_index=lua_tocfunction(vm,-1);if(!original_index)return false;
    if(!raw(vm,meta,"__index")||lua_tocfunction(vm,-1)!=original_index||lua_getupvalue(vm,-1,1))return false;
    lua_rawgeti(vm,meta,1);if(lua_tocfunction(vm,-1)!=original_index||lua_getupvalue(vm,-1,1))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);if(!raw(vm,lua_gettop(vm),spec.cls))return false;
    const int base=lua_gettop(vm);lua_rawgeti(vm,root,13);
    if(!lua_rawequal(vm,base,-1))return false;
    const auto* rep=static_cast<const class_rep*>(lua_touserdata(vm,base));if(!rep)return false;
    rep->get_table(vm);const int members=lua_gettop(vm);lua_rawgeti(vm,root,14);
    if(!lua_rawequal(vm,members,-1)||!raw(vm,members,spec.field)||!checked_function(vm,lua_gettop(vm),root,false,spec.property))return false;
    cls->get_table(vm);const int derived=lua_gettop(vm);lua_getfenv(vm,userdata);const int own=lua_gettop(vm);
    if(!lua_istable(vm,own))return false;
    if(!lua_rawequal(vm,derived,own)){
        if(!lua_getmetatable(vm,own)||!lua_rawequal(vm,derived,-1))return false;lua_pop(vm,1);
    }
    if(!raw(vm,own,spec.field))return false;
    if(lua_isnil(vm,-1)){lua_pop(vm,1);if(!raw(vm,derived,spec.field))return false;}
    return checked_function(vm,lua_gettop(vm),root,false,spec.property);
}
}

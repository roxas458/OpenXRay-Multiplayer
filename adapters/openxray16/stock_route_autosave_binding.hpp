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

#include <luabind/detail/class_rep.hpp>
#include <array>
#include <cstring>
// Independent roots for the exact stock full-crew cutscene. Keep these
// optional so an unavailable UI class cannot change existing guide/save
// functionality. No registration-time game object or HUD is created.
namespace oxrmp::stock_route_autosave::cutscene_binding {
using namespace luabind::detail;
struct Methods{const char* parent;bool klass;std::array<const char*,8> names;};
inline constexpr std::array<Methods,4> methods{{
    {"game_object",true,{"is_talking","active_slot","activate_slot","object","torch_enabled","enable_torch","night_vision_enabled","enable_night_vision"}},
    {"level",false,{"show_weapon","disable_input","hide_indicators_safe"}},
    {"CUIGameCustom",true,{"HideActorMenu","HidePdaMenu"}},
    {nullptr,false,{"get_hud"}}}};
inline unsigned char keys[4]{};
inline thread_local lua_State* registered[4]{};
inline bool raw(lua_State* vm,int table,const char* name){
    if(!lua_istable(vm,table))return false;lua_pushstring(vm,name);lua_rawget(vm,table);return true;
}
inline bool table(lua_State* vm,unsigned kind){
    const auto& group=methods[kind];lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!group.parent)return true;
    if(!raw(vm,lua_gettop(vm),group.parent))return false;
    if(!group.klass)return lua_istable(vm,-1);
    const int cls=lua_gettop(vm);
    if(lua_type(vm,cls)!=LUA_TUSERDATA||lua_objlen(vm,cls)!=sizeof(class_rep)||!is_class_rep(vm,cls))return false;
    const auto* rep=static_cast<class_rep*>(lua_touserdata(vm,cls));
    if(!rep||rep->get_class_type()!=class_rep::cpp_class||!rep->name()||std::strcmp(rep->name(),group.parent))return false;
    rep->get_table(vm);return lua_istable(vm,-1);
}
inline bool save_callable(lua_State* vm,int fn,int root,unsigned n){
    if(!lua_iscfunction(vm,fn)||!is_luabind_function(vm,fn))return false;
    lua_createtable(vm,10,0);const int row=lua_gettop(vm);lua_pushvalue(vm,fn);lua_rawseti(vm,row,1);
    unsigned c=1;for(;c<=9;++c){if(!lua_getupvalue(vm,fn,int(c)))break;if(c>8)return false;lua_rawseti(vm,row,1+int(c));}
    lua_pushinteger(vm,int(c-1));lua_rawseti(vm,row,10);lua_rawseti(vm,root,int(2+n));return true;
}
struct Capture{unsigned kind;bool exact{};};
inline int register_native(lua_State* vm){
    auto* out=static_cast<Capture*>(lua_touserdata(vm,1));if(!out||out->kind>=methods.size()||!lua_checkstack(vm,48)||!table(vm,out->kind))return 0;
    const int members=lua_gettop(vm);lua_pushlightuserdata(vm,&keys[out->kind]);lua_createtable(vm,10,0);const int root=lua_gettop(vm);
    lua_pushvalue(vm,members);lua_rawseti(vm,root,1);
    for(unsigned n=0;n<methods[out->kind].names.size()&&methods[out->kind].names[n];++n){
        if(!raw(vm,members,methods[out->kind].names[n]))return 0;
        const int fn=lua_gettop(vm);if(!save_callable(vm,fn,root,n))return 0;lua_pop(vm,1);
    }
    lua_rawset(vm,LUA_REGISTRYINDEX);out->exact=true;return 0;
}
inline void capture(lua_State* vm,unsigned kind)noexcept{
    registered[kind]=nullptr;if(!vm||lua_gethook(vm))return;
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);Capture out{kind};const int rc=lua_cpcall(vm,register_native,&out);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(!rc&&out.exact)registered[kind]=vm;
}
inline void capture_level(lua_State* vm)noexcept{capture(vm,1);}
inline void capture_game(lua_State* vm)noexcept{capture(vm,0);}
inline void capture_hud(lua_State* vm)noexcept{capture(vm,2);capture(vm,3);}
inline bool rooted(lua_State* vm,int row,int value,int slot){
    lua_rawgeti(vm,row,slot);const bool equal=lua_rawequal(vm,value,-1)!=0;lua_pop(vm,1);return equal;
}
inline bool exact_callable(lua_State* vm,int row,int fn){
    if(!lua_istable(vm,row)||!lua_iscfunction(vm,fn)||!rooted(vm,row,fn,1))return false;
    unsigned c=1;for(;c<=9;++c){if(!lua_getupvalue(vm,fn,int(c)))break;
        if(c>8||!rooted(vm,row,lua_gettop(vm),1+int(c)))return false;lua_pop(vm,1);}
    lua_rawgeti(vm,row,10);const bool exact=lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==c-1;lua_pop(vm,1);return exact;
}
// Raw current registered callable table, exact rooted upvalues; the
// optional actor userdata has already passed the exact C++ binding proof.
// A private field shadow cannot substitute a different callable.
inline bool exact(lua_State* vm,unsigned kind,int receiver=0,int resolved=0){
    if(kind>=methods.size()||registered[kind]!=vm||!lua_checkstack(vm,48))return false;
    const int top=lua_gettop(vm);struct End{lua_State* vm;int top;~End(){lua_settop(vm,top);}} end{vm,top};
    if(!table(vm,kind))return false;const int members=lua_gettop(vm);
    lua_pushlightuserdata(vm,&keys[kind]);lua_rawget(vm,LUA_REGISTRYINDEX);const int root=lua_gettop(vm);
    if(!lua_istable(vm,root)||!rooted(vm,root,members,1)||(resolved&&kind==1&&!lua_rawequal(vm,members,resolved)))return false;
    if(receiver){
        lua_getfenv(vm,receiver);if(!lua_istable(vm,-1))return false;
        if(!lua_rawequal(vm,members,-1)){if(!lua_getmetatable(vm,-1)||!lua_rawequal(vm,members,-1))return false;lua_pop(vm,1);}
    }
    const int fields=receiver?lua_gettop(vm):0;
    for(unsigned n=0;n<methods[kind].names.size()&&methods[kind].names[n];++n){
        const char* name=methods[kind].names[n];if(!raw(vm,members,name))return false;
        const int fn=lua_gettop(vm);lua_rawgeti(vm,root,int(2+n));
        if(!exact_callable(vm,lua_gettop(vm),fn)||(resolved&&kind==3&&!lua_rawequal(vm,fn,resolved)))return false;
        if(fields){if(!raw(vm,fields,name)||(!lua_isnil(vm,-1)&&!lua_rawequal(vm,fn,-1)))return false;lua_pop(vm,1);}
        lua_pop(vm,2);
    }
    return true;
}
}

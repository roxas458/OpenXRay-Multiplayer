#pragma once
#include "xrScriptEngine/script_engine.hpp"
#include "xrCore/Crypto/xr_sha.h"
#include "xrCore/LocatorAPI.h"
#include "xrCore/FS.h"
#include <luabind/back_reference.hpp>
#include <luabind/detail/object_rep.hpp>
#include <luabind/detail/class_rep.hpp>
#include <luabind/function.hpp>
#include <lua.hpp>
#include <luajit.h>
#include <cstring>
#include <cmath>
#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace oxrmp::ground_native::cop_supply {
// Inspect only the actual registered instance and known original Lua story
// table. No constructor, global getter, __index, script callback or VM
// auto-load is invoked by this admission proof. Stock DestroyObject still
// owns unregister, including the actual script callback on the server CSE.
// Exact compatibility metadata for the owner-supplied CoP scripts. Only
// hashes, lengths and local source ranges are tracked, never script bodies.
struct Pin{const char* name;std::size_t length;std::uint64_t stamp;std::array<u8,20> sha;};
inline constexpr Pin inputs[]={
    {"se_item.script",16856,UINT64_C(0xb1aa9c1ab391393b),{{0xbd,0x29,0xf6,0x41,0x8d,0x6f,0xbe,0x95,0x1a,0x2e,0xed,0x4b,0x70,0x42,0xdf,0x40,0x78,0x04,0xa3,0xe3}}},
    {"story_objects.script",3609,UINT64_C(0x75ec31ef93313512),{{0x76,0xb0,0x60,0xd3,0xba,0x36,0x80,0x1c,0x98,0x97,0x6a,0xfe,0xb0,0x95,0x9d,0x89,0x33,0x01,0x85,0x57}}},
    {"treasure_manager.script",9216,UINT64_C(0xbe6768282aacf28d),{{0xc3,0x33,0x0d,0x34,0xf6,0xfc,0x9e,0x4d,0x15,0xb1,0x07,0xc8,0xba,0x00,0xd4,0x36,0xaa,0xe8,0x4d,0x4c}}},
    {"_g.script",23059,UINT64_C(0x161d673d2305c7bd),{{0x84,0x0c,0x15,0xba,0x7d,0x40,0xdc,0xaf,0xbf,0x67,0x5b,0x59,0xc4,0xa1,0x0f,0xc0,0x36,0x07,0x70,0xdb}}},
};
struct Bytes{
    std::array<unsigned char,4096> data{};std::size_t n{};
    bool append(const void* ptr,std::size_t len)noexcept{
        if(len>data.size()-n)return false;std::memcpy(data.data()+n,ptr,len);n+=len;return true;
    }
    bool operator==(const Bytes& b)const noexcept{return n==b.n&&!std::memcmp(data.data(),b.data.data(),n);}
};
inline int write_dump(lua_State*,const void* input,std::size_t length,void* context)noexcept{
    return static_cast<Bytes*>(context)->append(input,length)?0:1;
}
inline bool number(const Bytes& raw,std::size_t& pos,std::uint32_t& out,std::size_t limit)noexcept{
    out=0;for(unsigned i=0;i<5;++i){
        if(pos>=limit)return false;const auto b=raw.data[pos++];if(i==4&&(b&0xf0u))return false;
        out|=std::uint32_t(b&127u)<<(7*i);if(!(b&128u))return !i||b!=0;
    }return false;
}
// One complete LuaJIT v2 leaf prototype; keep code, arity, flags and every
// constant, remove only chunk name/debug spans. For the sole registry getter
// the parent-local slot number of its one verified upvalue can differ in the
// isolated compiler. Its live upvalue name and actual registry object are
// independently checked below. No other upvalue count or child is admitted.
inline std::optional<Bytes> code(lua_State* vm,int fn,unsigned captures,unsigned prototype_flags=0,unsigned max_ops=128,unsigned max_constants=32){
    if(!lua_isfunction(vm,fn)||lua_iscfunction(vm,fn)||captures>3||!max_ops||max_ops>512||!max_constants||max_constants>128||(prototype_flags!=0&&prototype_flags!=2))return {};
    lua_pushvalue(vm,fn);Bytes raw;const auto failed=lua_dump(vm,write_dump,&raw);lua_pop(vm,1);
    if(failed||raw.n<9||raw.data[0]!=0x1b||raw.data[1]!='L'||raw.data[2]!='J'||raw.data[3]!=2)return {};
    std::size_t p=4;std::uint32_t flags{},length{};
    if(!number(raw,p,flags,raw.n)||(flags&~11u))return {};
    if(!(flags&2u)){if(!number(raw,p,length,raw.n)||length>raw.n-p)return {};p+=length;}
    if(!number(raw,p,length,raw.n)||length<7||length>=raw.n-p)return {};
    const auto begin=p,end=p+length;if(end+1!=raw.n||raw.data[end])return {};
    const auto proto=raw.data[p++];p+=2;
    if(proto!=prototype_flags||raw.data[p++]!=captures)return {};
    std::uint32_t gc{},num{},bc{};
    if(!number(raw,p,gc,end)||!number(raw,p,num,end)||!number(raw,p,bc,end)||!bc||gc>max_constants||num>max_constants||bc>max_ops)return {};
    const auto prefix=p;std::uint32_t debug{},first{},lines{};
    if(!(flags&2u)&&(!number(raw,p,debug,end)||(debug&&(!number(raw,p,first,end)||!number(raw,p,lines,end)))))return {};
    if(debug>end-p||std::size_t(bc)*4+captures*2>end-p-debug)return {};
    const auto effective_flags=static_cast<unsigned char>(flags&~2u);Bytes normalized;
    const auto after_code=p+std::size_t(bc)*4;
    if(!normalized.append(&effective_flags,1)||!normalized.append(raw.data.data()+begin,prefix-begin)||
       !normalized.append(raw.data.data()+p,after_code-p)||
       !normalized.append(raw.data.data()+after_code+captures*2,end-debug-after_code-captures*2))return {};
    return normalized;
}
struct Expected{std::array<Bytes,4> prototypes;};
inline std::optional<Expected> installed()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        std::array<std::string,4> source;
        for(std::size_t n=0;n<source.size();++n){
            const auto& pin=inputs[n];string_path file{};
            if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
            const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
            struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
            if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
            const auto* bytes=static_cast<const u8*>(in.p->pointer());std::uint64_t digest=UINT64_C(14695981039346656037);
            for(std::size_t i=0;i<pin.length;++i){digest^=bytes[i];digest*=UINT64_C(1099511628211);}
            if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
            source[n].assign(reinterpret_cast<const char*>(bytes),pin.length);
        }
        // Local slice includes only a single verified method body and its
        // final end. The isolated no-library VM runs only our wrapper that
        // returns this closure. Neither the original module nor body runs.
        struct Slice{unsigned file;std::size_t begin,end;const char* prefix;unsigned captures;};
        constexpr Slice slices[]={
            {0,12957,13040,"return function(self)",0},
            {3,21474,21549,"return function(obj_id)",0},
            {1,1091,1248,"return function(self,obj_id)",0},
            {1,2583,2707,"local story_obj_registry;return function()",1}
        };
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};Expected expected;
        for(unsigned n=0;n<4;++n){
            const auto& item=slices[n];const auto& text=source[item.file];
            if(item.begin>=item.end||item.end>text.size()||item.end-item.begin>512)return {};
            const auto body=std::string(item.prefix)+text.substr(item.begin,item.end-item.begin);
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_cop_pickup_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            const auto value=code(scratch.vm,1,item.captures);if(!value)return {};
            expected.prototypes[n]=*value;
        }
        return expected;
    }catch(...){return {};}
}
struct Read { const CSE_ALifeItem* entity{};const Expected* expected{};bool ordinary{}; };
inline bool raw_member(lua_State* vm,int table,const char* key){
    if(!lua_istable(vm,table))return false;
    lua_pushstring(vm,key);lua_rawget(vm,table);return true;
}
inline const void* klass(lua_State* vm,const char* module,const char* name){
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!raw_member(vm,globals,module)||!raw_member(vm,lua_gettop(vm),name))return nullptr;
    if(lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::class_rep))return nullptr;
    const auto* expected=lua_touserdata(vm,-1);
    // Do not call is_class_rep(): its metatable lookup is not raw. First
    // retain only an address, then compare to the native instance's class.
    if(!lua_getmetatable(vm,-1)||!raw_member(vm,lua_gettop(vm),"__luabind_classrep")||
       !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return nullptr;
    return expected;
}
inline bool exact_instance(lua_State* vm,int index,const void* expected,const char* name){
    if(!expected||lua_type(vm,index)!=LUA_TUSERDATA||lua_objlen(vm,index)!=sizeof(luabind::detail::object_rep))return false;
    const auto* obj=luabind::detail::get_instance(vm,index);
    const auto* cls=obj?obj->crep():nullptr;
    return cls==expected&&cls->get_class_type()==luabind::detail::class_rep::lua_class&&
        cls->name()&&!std::strcmp(cls->name(),name);
}
inline bool no_secret(lua_State* vm,int userdata){
    // Luabind's pinned userdata uservalue is lua_getfenv under LuaJIT.
    // The original registration sets false or nil for an ordinary item.
    lua_getfenv(vm,userdata);const int fields=lua_gettop(vm);
    if(!raw_member(vm,fields,"secret_item"))return false;
    if(!lua_isnil(vm,-1))return lua_isboolean(vm,-1)&&!lua_toboolean(vm,-1);
    lua_pop(vm,1);if(!lua_getmetatable(vm,fields))return true;
    if(!raw_member(vm,lua_gettop(vm),"secret_item"))return false;
    return lua_isnil(vm,-1)||(lua_isboolean(vm,-1)&&!lua_toboolean(vm,-1));
}
// Follow the exact raw Luabind instance-field then class-table method
// lookup, without running __index or an overridden property callback.
inline bool member(lua_State* vm,int userdata,const char* key){
    lua_getfenv(vm,userdata);const int own=lua_gettop(vm);
    if(!raw_member(vm,own,key))return false;
    if(!lua_isnil(vm,-1))return true;
    lua_pop(vm,1);if(!lua_getmetatable(vm,own))return false;
    return raw_member(vm,lua_gettop(vm),key)&&!lua_isnil(vm,-1);
}
inline bool original(lua_State* vm,int fn,const Expected& expected,unsigned which){
    const auto value=code(vm,fn,which==3?1:0);
    return value&&*value==expected.prototypes[which];
}
inline bool module(lua_State* vm,const char* name){
    lua_pushvalue(vm,LUA_GLOBALSINDEX);return raw_member(vm,lua_gettop(vm),name)&&lua_istable(vm,-1);
}
inline bool environment(lua_State* vm,int fn,const char* name){
    if(!lua_isfunction(vm,fn)||lua_iscfunction(vm,fn))return false;
    lua_getfenv(vm,fn);const int actual=lua_gettop(vm);
    if(name){if(!module(vm,name))return false;}else lua_pushvalue(vm,LUA_GLOBALSINDEX);
    return lua_rawequal(vm,actual,-1)!=0;
}
inline bool resolve(lua_State* vm,int fn,const char* key){
    lua_getfenv(vm,fn);const int env=lua_gettop(vm);
    if(!raw_member(vm,env,key))return false;
    if(!lua_isnil(vm,-1))return true;
    // Stock namespace inheritance can consult only the exact global table.
    // Unknown, replaced or callable namespace metatables fail closed.
    lua_pop(vm,1);if(!lua_getmetatable(vm,env)||!raw_member(vm,lua_gettop(vm),"__index"))return false;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!lua_rawequal(vm,-1,-2))return false;
    lua_pop(vm,1);return raw_member(vm,lua_gettop(vm),key)&&!lua_isnil(vm,-1);
}
inline bool original_unregister(lua_State* vm,int userdata,const Expected& expected){
    const auto* object=luabind::detail::get_instance(vm,userdata);
    if(!object||object->crep()->bases().size()!=1)return false;
    const auto* base=object->crep()->bases().front().base;
    if(!base||base->get_class_type()!=luabind::detail::class_rep::cpp_class||!base->name()||std::strcmp(base->name(),"cse_alife_item"))return false;
    if(!member(vm,userdata,"on_unregister"))return false;const int fn=lua_gettop(vm);
    if(!original(vm,fn,expected,0)||!environment(vm,fn,"se_item")||!resolve(vm,fn,"cse_alife_item")||
       lua_touserdata(vm,-1)!=base)return false;
    base->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"on_unregister")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    if(!resolve(vm,fn,"unregister_story_object_by_id"))return false;const int unregister=lua_gettop(vm);
    if(!original(vm,unregister,expected,1)||!environment(vm,unregister,nullptr)||!resolve(vm,unregister,"story_objects"))return false;
    const int story=lua_gettop(vm);
    return module(vm,"story_objects")&&lua_rawequal(vm,story,-1);
}
inline bool plain(lua_State* vm,int at){
    if(!lua_istable(vm,at))return false;
    if(lua_getmetatable(vm,at)){lua_pop(vm,1);return false;}
    return true;
}
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));if(!out||!out->entity||!out->expected||!lua_checkstack(vm,80))return 0;
    const auto id=out->entity->ID;if(!id||id==UINT16_MAX)return 0;
    const auto* eatable=klass(vm,"se_item","se_eatable");
    if(!eatable||!luabind::get_back_reference(vm,out->entity)||!exact_instance(vm,lua_gettop(vm),eatable,"se_eatable")||
       !no_secret(vm,lua_gettop(vm)))return 0;
    lua_settop(vm,1); // reborrow, so inspection temporaries never alias userdata
    if(!luabind::get_back_reference(vm,out->entity)||!exact_instance(vm,lua_gettop(vm),eatable,"se_eatable")||
       !original_unregister(vm,lua_gettop(vm),*out->expected))return 0;
    lua_settop(vm,1);
    const auto* registry_class=klass(vm,"story_objects","story_objects_registry");
    if(!registry_class)return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    if(!raw_member(vm,lua_gettop(vm),"story_objects")||!raw_member(vm,lua_gettop(vm),"get_story_objects_registry")||
       !lua_isfunction(vm,-1)||lua_iscfunction(vm,-1))return 0;
    const int getter=lua_gettop(vm);
    if(!original(vm,getter,*out->expected,3)||!environment(vm,getter,"story_objects"))return 0;
    lua_settop(vm,getter);
    const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!exact_instance(vm,lua_gettop(vm),registry_class,"story_objects_registry"))return 0;
    if(lua_getupvalue(vm,getter,2))return 0; // exact original one-upvalue registry getter
    const int registry=lua_gettop(vm);
    if(!member(vm,registry,"unregister_by_id"))return 0;const int method=lua_gettop(vm);
    if(!original(vm,method,*out->expected,2)||!environment(vm,method,"story_objects"))return 0;
    lua_settop(vm,registry);
    // Prove absence in both maps, even if a stale inconsistent reverse row
    // exists. Never invoke the original getter or create a missing registry.
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!raw_member(vm,fields,"story_id_by_id")||!plain(vm,lua_gettop(vm)))return 0;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);
    if(!lua_isnil(vm,-1))return 0;
    lua_pop(vm,2);
    if(!raw_member(vm,fields,"id_by_story_id")||!plain(vm,lua_gettop(vm)))return 0;
    const int by_story=lua_gettop(vm);unsigned count=0;
    lua_pushnil(vm);
    while(lua_next(vm,by_story)){
        if(++count>65534||lua_type(vm,-2)!=LUA_TSTRING||lua_type(vm,-1)!=LUA_TNUMBER)return 0;
        const auto row=lua_tonumber(vm,-1);
        if(!std::isfinite(row)||row<0||row>=UINT16_MAX||row!=std::floor(row)||row==id)return 0;
        lua_pop(vm,1);
    }
    out->ordinary=true;return 0;
}
inline bool ordinary(const CSE_ALifeItem& entity){
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
    const auto expected=installed();if(!expected)return false;
    Read out{&entity,&*expected,false};const int top=lua_gettop(vm);
    const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);const auto result=lua_cpcall(vm,inspect,&out);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !result&&out.ordinary;
}
}

#pragma once
#include "cop_world_supply_script.hpp"
#include "script_binder_object.h"
#include "script_game_object.h"

// Original CoP uses a native CGraviArtefact AND a Lua frontend binder.
// Keep ordinary loose items eligible only after proving the actual loaded
// binder's removal path, exact db ownership and no story/treasure/anomaly
// bookkeeping. Never invoke the original actor's on_item_take callback.
namespace oxrmp::ground_native::cop_medusa {
using namespace cop_supply;
inline constexpr Pin inputs[]={
    {"bind_artefact.script",2196,UINT64_C(0x9a34042ffb86c2d),{{0x94,0xe3,0x89,0x89,0xa1,0x4b,0x97,0x65,0xa1,0xd0,0xf0,0x49,0xe3,0x1e,0xbb,0xcf,0x25,0x83,0xbc,0x60}}},
    {"db.script",2339,UINT64_C(0x88a2e30ae85d8477),{{0x53,0x39,0x46,0xd8,0x74,0x18,0x76,0x77,0xc5,0xf4,0x8a,0xcc,0x38,0xeb,0xda,0xdd,0xe3,0xfc,0xa2,0xee}}},
    {"bind_anomaly_zone.script",16065,UINT64_C(0x6ede728b78384451),{{0xc8,0xaa,0xce,0xd6,0x26,0xfe,0xe4,0x59,0x02,0xd3,0x2f,0x8d,0x21,0xa1,0xff,0xe7,0x0a,0xc7,0x80,0xb3}}},
    {"treasure_manager.script",9216,UINT64_C(0xbe6768282aacf28d),{{0xc3,0x33,0x0d,0x34,0xf6,0xfc,0x9e,0x4d,0x15,0xb1,0x07,0xc8,0xba,0x00,0xd4,0x36,0xaa,0xe8,0x4d,0x4c}}},
};
struct Original {cop_supply::Expected story;std::array<Bytes,3> codes;};
inline std::optional<Original> installed()noexcept{
    try{
        const auto story=cop_supply::installed();if(!story)return {};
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
        // Only exact bodies sliced from the installed original, never the
        // original game module or its function bodies executed in our VM.
        struct Slice{unsigned file;std::size_t begin,end;const char* prefix;unsigned captures;};
        constexpr Slice slices[]={
            {0,2131,2196,"return function(self,server_object)",0},
            {1,1317,1351,"return function(obj)",0},
            {3,9070,9214,"local treasure_manager;return function()",1}
        };
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};Original result{*story,{}};
        for(unsigned n=0;n<3;++n){
            const auto& item=slices[n];const auto& text=source[item.file];
            if(item.begin>=item.end||item.end>text.size()||item.end-item.begin>512)return {};
            const auto body=std::string(item.prefix)+text.substr(item.begin,item.end-item.begin);
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_medusa_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            const auto value=code(scratch.vm,1,item.captures);if(!value)return {};
            result.codes[n]=*value;
        }
        return result;
    }catch(...){return {};}
}
inline bool exact_code(lua_State* vm,int fn,const Original& expected,unsigned which){
    const auto value=code(vm,fn,which==2?1:0);return value&&*value==expected.codes[which];
}
inline bool absent_id(lua_State* vm,int fields,const char* key,u16 id){
    if(!raw_member(vm,fields,key)||!plain(vm,lua_gettop(vm)))return false;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);const bool absent=lua_isnil(vm,-1);lua_pop(vm,2);return absent;
}
inline bool story_absent(lua_State* vm,u16 id,const Original& expected){
    const auto* cls=klass(vm,"story_objects","story_objects_registry");
    if(!cls||!module(vm,"story_objects")||!raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return false;
    const int getter=lua_gettop(vm);
    if(!original(vm,getter,expected.story,3)||!environment(vm,getter,"story_objects"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry")||
       lua_getupvalue(vm,getter,2))return false;
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!absent_id(vm,fields,"story_id_by_id",id)||!raw_member(vm,fields,"id_by_story_id")||!plain(vm,lua_gettop(vm)))return false;
    const int by_story=lua_gettop(vm);unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,by_story)){
        if(++count>65534||lua_type(vm,-2)!=LUA_TSTRING||lua_type(vm,-1)!=LUA_TNUMBER)return false;
        const auto row=lua_tonumber(vm,-1);if(!std::isfinite(row)||row<0||row>=UINT16_MAX||row!=std::floor(row)||row==id)return false;
        lua_pop(vm,1);
    }
    return true;
}
inline bool treasure_absent(lua_State* vm,u16 id,const Original& expected){
    const auto* cls=klass(vm,"treasure_manager","CTreasureManager");
    if(!cls||!module(vm,"treasure_manager")||!raw_member(vm,lua_gettop(vm),"get_treasure_manager"))return false;
    const int getter=lua_gettop(vm);
    if(!exact_code(vm,getter,expected,2)||!environment(vm,getter,"treasure_manager"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"treasure_manager")||!exact_instance(vm,lua_gettop(vm),cls,"CTreasureManager")||
       lua_getupvalue(vm,getter,2))return false;
    lua_getfenv(vm,lua_gettop(vm));return absent_id(vm,lua_gettop(vm),"items_from_secrets",id);
}
inline bool anomaly_absent(lua_State* vm,u16 id){
    if(!module(vm,"bind_anomaly_zone"))return false;
    const int fields=lua_gettop(vm);
    return absent_id(vm,fields,"artefact_ways_by_id",id)&&absent_id(vm,fields,"artefact_points_by_id",id)&&
        absent_id(vm,fields,"parent_zones_by_artefact_id",id);
}
inline bool native_cleanup(lua_State* vm,int userdata,const Original& expected){
    const auto* instance=luabind::detail::get_instance(vm,userdata);
    if(!instance||instance->crep()->bases().size()!=1)return false;
    const auto* base=instance->crep()->bases().front().base;
    if(!base||base->get_class_type()!=luabind::detail::class_rep::cpp_class||!base->name()||std::strcmp(base->name(),"object_binder"))return false;
    if(!member(vm,userdata,"net_destroy"))return false;const int destroy=lua_gettop(vm);
    if(!exact_code(vm,destroy,expected,0)||!environment(vm,destroy,"bind_artefact")||!resolve(vm,destroy,"object_binder")||
       lua_touserdata(vm,-1)!=base)return false;
    base->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"net_destroy")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    // The original method uses the native bound 'object' property, not an
    // inserted per-instance Lua field. Its resolved property must be the
    // exact native base property, with the original luabind property tag.
    base->get_table(vm);if(!raw_member(vm,lua_gettop(vm),"object")||lua_tocfunction(vm,-1)!=&luabind::detail::property_tag)return false;
    const int property=lua_gettop(vm);
    if(!member(vm,userdata,"object")||!lua_rawequal(vm,property,-1))return false;
    if(!resolve(vm,destroy,"db"))return false;const int actual_db=lua_gettop(vm);
    if(!module(vm,"db")||!lua_rawequal(vm,actual_db,-1)||!raw_member(vm,actual_db,"del_obj"))return false;
    const int del=lua_gettop(vm);return exact_code(vm,del,expected,1)&&environment(vm,del,"db");
}
inline bool storage(lua_State* vm,u16 id,const CScriptGameObject* owner){
    if(!module(vm,"db")||!raw_member(vm,lua_gettop(vm),"storage")||!plain(vm,lua_gettop(vm)))return false;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);
    if(!owner)return lua_isnil(vm,-1);
    const int row=lua_gettop(vm);if(!plain(vm,row))return false;
    unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,row)){
        if(++count!=1||lua_type(vm,-2)!=LUA_TSTRING||std::strcmp(lua_tostring(vm,-2),"object"))return false;
        if(lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::object_rep))return false;
        const auto* entry=luabind::detail::get_instance(vm,lua_gettop(vm));
        if(!entry||entry->get_instance(luabind::detail::registered_class<CScriptGameObject>::id).first!=owner)return false;
        lua_pop(vm,1);
    }
    return count==1;
}
struct Query {u16 id{};CGameObject* object{};const Original* expected{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));
    if(!out||!out->expected||!out->id||out->id==UINT16_MAX||!lua_checkstack(vm,96))return 0;
    if(out->object){
        auto* binder=out->object->GetScriptBinderObject();
        if(!binder||!binder->m_object||&binder->m_object->object()!=out->object||out->object->ID()!=out->id)return 0;
        const auto* cls=klass(vm,"bind_artefact","artefact_binder");
        if(!cls||!luabind::get_back_reference(vm,binder)||!exact_instance(vm,lua_gettop(vm),cls,"artefact_binder")||
           !native_cleanup(vm,lua_gettop(vm),*out->expected))return 0;
        lua_settop(vm,1);if(!storage(vm,out->id,binder->m_object))return 0;
    }else if(!storage(vm,out->id,nullptr))return 0;
    lua_settop(vm,1);if(!anomaly_absent(vm,out->id))return 0;
    lua_settop(vm,1);if(!story_absent(vm,out->id,*out->expected))return 0;
    lua_settop(vm,1);if(!treasure_absent(vm,out->id,*out->expected))return 0;
    out->ok=true;return 0;
}
inline bool ordinary(u16 id,CGameObject* object)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto expected=installed();if(!expected)return false;
        Query out{id,object,&*expected,false};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);const auto result=lua_cpcall(vm,inspect,&out);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&out.ok;
    }catch(...){return false;}
}
}

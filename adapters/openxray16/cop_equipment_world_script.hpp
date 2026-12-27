#pragma once
#include "cop_medusa_script.hpp"

// The two exact original CoP public gear aliases have original simple
// on_unregister methods. Their on_register methods additionally update
// game statistics/treasures and are deliberately NOT used to create or
// promote a private base CSE. No original source text is shipped.
namespace oxrmp::ground_native::cop_equipment {
using namespace cop_supply;
struct Variant{personal::Kind kind;const char* alias;const char* base;std::size_t begin,end;bool wgl{};};
inline constexpr Variant variants[]{
    {personal::Kind::jacket,"se_outfit","cse_alife_item_custom_outfit",795,930},
    {personal::Kind::echo,"se_detector","cse_alife_item_detector",16337,16467},
    {personal::Kind::weapon,"se_weapon_magazined","cse_alife_item_weapon_magazined",5926,6064},
    {personal::Kind::ammo,"se_ammo","cse_alife_item_ammo",11330,11418},
    {personal::Kind::weapon,"se_weapon_magazined_w_gl","cse_alife_item_weapon_magazined_w_gl",6997,7140,true}
};
inline const Variant* variant(personal::Kind kind,bool wgl=false)noexcept{
    for(const auto& row:variants)if(row.kind==kind&&row.wgl==wgl)return &row;return nullptr;
}
struct Original{cop_medusa::Original registries;Bytes unregister;};
inline std::optional<Original> installed(const Variant& v)noexcept{
    try{
        const auto registries=cop_medusa::installed();if(!registries)return {};
        const auto& pin=cop_supply::inputs[0];string_path file{};
        if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
        const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
        struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
        if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
        const auto* bytes=static_cast<const u8*>(in.p->pointer());std::uint64_t digest=UINT64_C(14695981039346656037);
        for(std::size_t n=0;n<pin.length;++n){digest^=bytes[n];digest*=UINT64_C(1099511628211);}
        if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha||v.begin>=v.end||v.end>pin.length||v.end-v.begin>512)return {};
        // Evaluate only the isolated wrapper returning a leaf closure.
        // The live original constructor/module/method are never executed here.
        const auto body=std::string("return function(self)")+std::string(reinterpret_cast<const char*>(bytes+v.begin),v.end-v.begin);
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm||luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_gear_unregister_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto method=code(scratch.vm,1,0);if(!method)return {};
        return Original{*registries,*method};
    }catch(...){return {};}
}
inline bool story_cleanup(lua_State* vm,const Original& expected){
    const auto* cls=klass(vm,"story_objects","story_objects_registry");
    if(!cls||!module(vm,"story_objects")||!raw_member(vm,lua_gettop(vm),"get_story_objects_registry"))return false;
    const int getter=lua_gettop(vm);
    if(!original(vm,getter,expected.registries.story,3)||!environment(vm,getter,"story_objects"))return false;
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"story_obj_registry")||!exact_instance(vm,lua_gettop(vm),cls,"story_objects_registry")||lua_getupvalue(vm,getter,2))return false;
    const int registry=lua_gettop(vm);
    if(!member(vm,registry,"unregister_by_id"))return false;const int cleanup=lua_gettop(vm);
    return original(vm,cleanup,expected.registries.story,2)&&environment(vm,cleanup,"story_objects");
}
inline bool exact_unregister(lua_State* vm,int userdata,const Variant& v,const Original& expected){
    const auto* instance=luabind::detail::get_instance(vm,userdata);
    if(!instance||instance->crep()->bases().size()!=1)return false;
    const auto* base=instance->crep()->bases().front().base;
    if(!base||base->get_class_type()!=luabind::detail::class_rep::cpp_class||!base->name()||std::strcmp(base->name(),v.base))return false;
    // These wrapper methods are read/used by the selected online removal.
    // Do not execute a mod's substituted instance method before inspection.
    for(const char* key:{"can_save","used_ai_locations"}){
        const int top=lua_gettop(vm);base->get_table(vm);
        if(!raw_member(vm,lua_gettop(vm),key)||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
        const int native=lua_gettop(vm);
        if(!member(vm,userdata,key)||!lua_rawequal(vm,native,-1))return false;
        lua_settop(vm,top);
    }
    if(!member(vm,userdata,"on_unregister"))return false;const int fn=lua_gettop(vm);
    const auto actual=code(vm,fn,0);
    if(!actual||!(*actual==expected.unregister)||!environment(vm,fn,"se_item")||!resolve(vm,fn,v.base)||lua_touserdata(vm,-1)!=base)return false;
    base->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"on_unregister")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    if(!resolve(vm,fn,"unregister_story_object_by_id"))return false;const int helper=lua_gettop(vm);
    if(!original(vm,helper,expected.registries.story,1)||!environment(vm,helper,nullptr)||!resolve(vm,helper,"story_objects"))return false;
    const int story=lua_gettop(vm);return module(vm,"story_objects")&&lua_rawequal(vm,story,-1);
}
struct Query{u16 id{};const CSE_ALifeItem* entity{};const Variant* kind{};const Original* expected{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));
    if(!out||!out->kind||!out->expected||!out->id||out->id==UINT16_MAX||!lua_checkstack(vm,96))return 0;
    if(out->entity){
        const auto* cls=klass(vm,"se_item",out->kind->alias);
        if(out->entity->ID!=out->id||!cls||!luabind::get_back_reference(vm,out->entity)||
           !exact_instance(vm,lua_gettop(vm),cls,out->kind->alias)||!no_secret(vm,lua_gettop(vm)))return 0;
        lua_settop(vm,1);
        if(!luabind::get_back_reference(vm,out->entity)||!exact_instance(vm,lua_gettop(vm),cls,out->kind->alias)||
           !exact_unregister(vm,lua_gettop(vm),*out->kind,*out->expected))return 0;
        lua_settop(vm,1);if(!story_cleanup(vm,*out->expected))return 0;
    }
    lua_settop(vm,1);if(!cop_medusa::story_absent(vm,out->id,out->expected->registries))return 0;
    lua_settop(vm,1);if(!cop_medusa::treasure_absent(vm,out->id,out->expected->registries))return 0;
    out->ok=true;return 0;
}
inline bool query(personal::Kind kind,u16 id,const CSE_ALifeItem* entity,bool wgl=false)noexcept{
    try{
        const auto* v=variant(kind,wgl);if(!v||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto expected=installed(*v);if(!expected)return false;
        Query out{id,entity,v,&*expected,false};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);const auto result=lua_cpcall(vm,inspect,&out);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&out.ok;
    }catch(...){return false;}
}
inline bool ordinary(personal::Kind kind,const CSE_ALifeItem& e,bool wgl=false)noexcept{return query(kind,e.ID,&e,wgl);}
inline bool removed(personal::Kind kind,u16 id,bool wgl=false)noexcept{return query(kind,id,nullptr,wgl);}
}

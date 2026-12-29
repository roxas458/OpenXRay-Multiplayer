#pragma once
#include "cop_medusa_script.hpp"
#include "xrServerEntities/script_ini_file.h"

// Original CoP's generated inventory_box is S_INVBOX, always with the
// generic physics binder even when no logic scheme is active. The original
// binder is NOT removed, called, or modified by this observer. Only the
// native closed stock child removal may proceed from an exact inert box.
namespace oxrmp::ground_native::cop_box {
using namespace cop_supply;
inline constexpr Pin inputs[]={
    {"bind_physic_object.script",6460,UINT64_C(0x470278ba89d40f6f),{{0xc5,0x2c,0x61,0x63,0x10,0x2e,0x5a,0xb0,0x9a,0xfa,0xe2,0x10,0x67,0x8d,0x66,0xdc,0x59,0x28,0xd5,0xca}}},
    {"xr_logic.script",53145,UINT64_C(0xfa3f65b57448548e),{{0xf5,0x27,0x79,0x6a,0x76,0x2a,0x0b,0x8a,0xd8,0x57,0x60,0x9e,0x2a,0x14,0x3c,0x5a,0xa1,0x39,0x88,0x1b}}},
    {"modules.script",4849,UINT64_C(0x8204ef1a0cd244db),{{0x0b,0xe0,0x84,0x43,0x10,0xa6,0xc2,0x06,0x7c,0x8c,0x5a,0x1a,0xb6,0x49,0x08,0xac,0xc2,0x71,0x15,0xec}}},
};
struct Original{cop_medusa::Original registry;Bytes use;};
inline std::optional<Original> installed()noexcept{
    try{
        const auto registry=cop_medusa::installed();if(!registry)return {};
        std::string source;
        for(unsigned n=0;n<3;++n){
            const auto& pin=inputs[n];string_path file{};
            if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
            const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
            struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
            if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
            const auto* bytes=static_cast<const u8*>(in.p->pointer());std::uint64_t digest=UINT64_C(14695981039346656037);
            for(std::size_t i=0;i<pin.length;++i){digest^=bytes[i];digest*=UINT64_C(1099511628211);}
            if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
            if(!n)source.assign(reinterpret_cast<const char*>(bytes),pin.length);
        }
        // Only the original use_callback prototype, never its body executed.
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm||source.size()!=inputs[0].length)return {};
        const auto body=std::string("return function(self,obj,who)")+source.substr(5207,5468-5207);
        if(luaL_loadbuffer(scratch.vm,body.data(),body.size(),"=oxrmp_box_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto use=code(scratch.vm,1,0);if(!use)return {};
        return Original{*registry,*use};
    }catch(...){return {};}
}
inline bool native_relcase(lua_State* vm,int userdata,const void* cls,const Original& expected){
    if(!exact_instance(vm,userdata,cls,"generic_physics_binder"))return false;
    const auto* instance=luabind::detail::get_instance(vm,userdata);
    if(!instance||instance->crep()->bases().size()!=1)return false;
    const auto* base=instance->crep()->bases().front().base;
    if(!base||base->get_class_type()!=luabind::detail::class_rep::cpp_class||!base->name()||std::strcmp(base->name(),"object_binder"))return false;
    // Stock CInventoryBox::net_Relcase forwards to CGameObject's binder.
    // The pinned original class inherits the native no-op; reject overrides.
    base->get_table(vm);
    if(!raw_member(vm,lua_gettop(vm),"net_Relcase")||!lua_iscfunction(vm,-1)||!luabind::detail::is_luabind_function(vm,-1))return false;
    const int native=lua_gettop(vm);
    if(!member(vm,userdata,"net_Relcase")||!lua_rawequal(vm,native,-1)||!member(vm,userdata,"use_callback"))return false;
    const int use=lua_gettop(vm);const auto actual=code(vm,use,0);
    return actual&&*actual==expected.use&&environment(vm,use,"bind_physic_object");
}
inline bool absent(lua_State* vm,int row,const char* key){
    if(!raw_member(vm,row,key))return false;const bool ok=lua_isnil(vm,-1);lua_pop(vm,1);return ok;
}
inline bool string_field(lua_State* vm,int row,const char* key,const char* value){
    if(!raw_member(vm,row,key))return false;const bool ok=lua_type(vm,-1)==LUA_TSTRING&&!std::strcmp(lua_tostring(vm,-1),value);lua_pop(vm,1);return ok;
}
inline bool bool_field(lua_State* vm,int row,const char* key,bool value){
    if(!raw_member(vm,row,key))return false;const bool ok=lua_isboolean(vm,-1)&&bool(lua_toboolean(vm,-1))==value;lua_pop(vm,1);return ok;
}
inline bool inert_storage(lua_State* vm,int userdata,u16 id,const CScriptGameObject* owner,bool allow_loaded=false){
    lua_getfenv(vm,userdata);const int own=lua_gettop(vm);
    if(!lua_istable(vm,own)||!bool_field(vm,own,"initialized",true)||(!bool_field(vm,own,"loaded",false)&&(!allow_loaded||!bool_field(vm,own,"loaded",true)))||
       !absent(vm,own,"box_items")||!absent(vm,own,"particle")||!raw_member(vm,own,"st")||!plain(vm,lua_gettop(vm)))return false;
    const int binder_row=lua_gettop(vm);
    if(!module(vm,"db")||!raw_member(vm,lua_gettop(vm),"storage")||!plain(vm,lua_gettop(vm)))return false;
    lua_pushinteger(vm,id);lua_rawget(vm,-2);
    const int row=lua_gettop(vm);
    if(!plain(vm,row)||!lua_rawequal(vm,row,binder_row)||!absent(vm,row,"active_section")||!absent(vm,row,"active_scheme")||
       !absent(vm,row,"ph_on_hit")||!absent(vm,row,"overrides")||!string_field(vm,row,"gulag_name","")||
       !string_field(vm,row,"ini_filename","<customdata>")||!string_field(vm,row,"section_logic","logic")||
       !raw_member(vm,row,"stype")||lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=2)return false;
    lua_pop(vm,1);
    // Exact sole installed no-op dummy config, not an external logic file.
    if(!raw_member(vm,row,"ini")||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::object_rep))return false;
    const auto* rep=luabind::detail::get_instance(vm,lua_gettop(vm));
    auto* cfg=rep?static_cast<CScriptIniFile*>(rep->get_instance(luabind::detail::registered_class<CScriptIniFile>::id).first):nullptr;
    if(!cfg||cfg->sections().size()!=1||!cfg->section_exist("logic")||cfg->line_count("logic")!=1||
       !cfg->line_exist("logic","active"))return false;
    const auto* active=cfg->r_string("logic","active");if(!active||std::strcmp(active,"nil"))return false;
    lua_pop(vm,1);
    if(!raw_member(vm,row,"object")||lua_type(vm,-1)!=LUA_TUSERDATA||lua_objlen(vm,-1)!=sizeof(luabind::detail::object_rep))return false;
    const auto* object=luabind::detail::get_instance(vm,lua_gettop(vm));
    if(!object||object->get_instance(luabind::detail::registered_class<CScriptGameObject>::id).first!=owner)return false;
    lua_pop(vm,1);
    // These are the only inert fields assigned by the original fresh item
    // initializer and db.add_obj. Any unknown scheme/storage field refuses.
    unsigned count=0;lua_pushnil(vm);
    while(lua_next(vm,row)){
        if(++count>8||lua_type(vm,-2)!=LUA_TSTRING)return false;
        const auto* key=lua_tostring(vm,-2);
        if(std::strcmp(key,"object")&&std::strcmp(key,"stype")&&std::strcmp(key,"gulag_name")&&
           std::strcmp(key,"ini")&&std::strcmp(key,"ini_filename")&&std::strcmp(key,"section_logic")&&
           std::strcmp(key,"activation_time")&&std::strcmp(key,"activation_game_time"))return false;
        lua_pop(vm,1);
    }
    return true;
}
struct Query{u16 id{};CGameObject* box{};const CSE_ALifeInventoryBox* entity{};const Original* expected{};bool ok{},story_required{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Query*>(lua_touserdata(vm,1));
    if(!out||!out->expected||!out->id||out->id==UINT16_MAX||!lua_checkstack(vm,96))return 0;
    if(out->box){
        const auto* cls=klass(vm,"se_item","se_invbox");
        if(!out->entity||out->entity->ID!=out->id||!cls||!luabind::get_back_reference(vm,out->entity)||
           !exact_instance(vm,lua_gettop(vm),cls,"se_invbox")||!no_secret(vm,lua_gettop(vm)))return 0;
        lua_settop(vm,1);
        auto* binder=out->box->GetScriptBinderObject();
        if(!binder||!binder->m_object||&binder->m_object->object()!=out->box||out->box->ID()!=out->id)return 0;
        const auto* binder_class=klass(vm,"bind_physic_object","generic_physics_binder");
        if(!binder_class||!luabind::get_back_reference(vm,binder)||!native_relcase(vm,lua_gettop(vm),binder_class,*out->expected))return 0;
        lua_settop(vm,1);
        if(!luabind::get_back_reference(vm,binder)||!exact_instance(vm,lua_gettop(vm),binder_class,"generic_physics_binder")||
           !inert_storage(vm,lua_gettop(vm),out->id,binder->m_object))return 0;
        lua_settop(vm,1);
        if(!cop_medusa::story_absent(vm,out->id,out->expected->registry))return 0;
    }
    if(out->story_required){lua_settop(vm,1);if(!cop_medusa::story_absent(vm,out->id,out->expected->registry))return 0;}
    lua_settop(vm,1);if(!cop_medusa::treasure_absent(vm,out->id,out->expected->registry))return 0;
    out->ok=true;return 0;
}
inline bool query(u16 id,CGameObject* box,const CSE_ALifeInventoryBox* entity,bool story_required=false)noexcept{
    try{
        if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
        auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
        const auto expected=installed();if(!expected)return false;
        Query out{id,box,entity,&*expected,false,story_required};const int top=lua_gettop(vm);
        const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);const auto result=lua_cpcall(vm,inspect,&out);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !result&&out.ok;
    }catch(...){return false;}
}
inline bool ordinary(CGameObject& box,const CSE_ALifeInventoryBox& entity)noexcept{return query(box.ID(),&box,&entity);}
inline bool no_treasure(u16 id)noexcept{return query(id,nullptr,nullptr);}
inline bool no_story_or_treasure(u16 id)noexcept{return query(id,nullptr,nullptr,true);}
}

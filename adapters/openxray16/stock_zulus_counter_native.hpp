#pragma once
#include "stock_zulus_counter_rules.hpp"
#include "stock_faction_dialogue_binding_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "Actor.h"
#include "ai/stalker/ai_stalker.h"
#include "Level.h"
#include "character_info.h"

namespace oxrmp::stock_zulus_counter {
namespace detail {
namespace original=ground_native::cop_supply;
namespace binding=stock_faction_dialogue::binding;
using original::Bytes;
inline constexpr original::Pin conditions{"xr_conditions.script",48295,UINT64_C(0x7a23dcc94914b744),
    {{0xeb,0x7d,0xf1,0xc9,0x8d,0xa9,0xb7,0xe3,0xf8,0x76,0x6f,0x66,0xf9,0x9a,0xfd,0x17,0xe4,0xe1,0xa7,0x45}}};
inline constexpr original::Pin logic{"xr_logic.script",53145,UINT64_C(0xfa3f65b57448548e),
    {{0xf5,0x27,0x79,0x6a,0x76,0x2a,0x0b,0x8a,0xd8,0x57,0x60,0x9e,0x2a,0x14,0x3c,0x5a,0xa1,0x39,0x88,0x1b}}};
struct Expected{Bytes wrapper,npc,actor,compare,retrieve;};
inline std::optional<Expected> installed(const Rule& rule){
    if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    namespace source=stock_alife_condition::detail;
    const auto body=source::mounted_slice(source::inputs[1],rule.begin,rule.end);
    const auto who_npc=source::mounted_slice(source::inputs[0],17223,17336),who_actor=source::mounted_slice(source::inputs[0],15394,15507);
    const auto compare=source::mounted_slice(conditions,15214,15346),retrieve=source::mounted_slice(logic,46021,46333);
    if(!body||!who_npc||!who_actor||!compare||!retrieve)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    auto compile=[&](const std::string& code)->std::optional<Bytes>{
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_zulus_counter_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        return original::code(scratch.vm,1,0);
    };
    const auto a=compile("return function(first_speaker,second_speaker)"+*body);
    const auto b=compile("return function(first_speaker,second_speaker)"+*who_npc);
    const auto c=compile("return function(first_speaker,second_speaker)"+*who_actor);
    const auto d=compile("return function(actor,npc,p)"+*compare);
    const auto e=compile("return function(obj,varname,defval)"+*retrieve);
    if(!a||!b||!c||!d||!e)return {};
    return Expected{*a,*b,*c,*d,*e};
}
inline bool code_is(lua_State* vm,int fn,const Bytes& bytes,const char* owner){
    const auto actual=original::code(vm,fn,0);return actual&&*actual==bytes&&original::environment(vm,fn,owner);
}
inline bool module_from(lua_State* vm,int fn,const char* module){
    if(!original::resolve(vm,fn,module))return false;
    const int ref=lua_gettop(vm);return original::module(vm,module)&&lua_rawequal(vm,ref,-1);
}
struct Proof{const Rule* rule{};const Expected* expected{};const CScriptGameObject* actor{};const CScriptGameObject* npc_object{};u16 npc{};unsigned value{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Proof*>(lua_touserdata(vm,1));if(!out||!out->rule||!out->expected||!out->actor||!out->npc_object||!lua_checkstack(vm,180))return 0;
    using namespace original;const auto& expected=*out->expected;
    if(!module(vm,"dialogs_jupiter"))return 0;const auto leaf=out->rule->callback.substr(16);
    lua_pushlstring(vm,leaf.data(),leaf.size());lua_rawget(vm,-2);
    const int fn=lua_gettop(vm);if(!code_is(vm,fn,expected.wrapper,"dialogs_jupiter")||!module_from(vm,fn,"dialogs"))return 0;
    const int dialogs=lua_gettop(vm);if(!raw_member(vm,dialogs,"who_is_npc"))return 0;
    const int npc=lua_gettop(vm);if(!code_is(vm,npc,expected.npc,"dialogs")||!module_from(vm,npc,"db"))return 0;
    const int db=lua_gettop(vm);if(!raw_member(vm,dialogs,"who_is_actor"))return 0;
    const int actor=lua_gettop(vm);if(!code_is(vm,actor,expected.actor,"dialogs")||!module_from(vm,actor,"db")||!lua_rawequal(vm,db,-1))return 0;
    if(!module_from(vm,fn,"xr_conditions")||!raw_member(vm,lua_gettop(vm),"counter_equal"))return 0;
    const int compare=lua_gettop(vm);if(!code_is(vm,compare,expected.compare,"xr_conditions")||!module_from(vm,compare,"xr_logic")||
        !raw_member(vm,lua_gettop(vm),"pstor_retrieve"))return 0;
    const int retrieve=lua_gettop(vm);if(!code_is(vm,retrieve,expected.retrieve,"xr_logic")||!module_from(vm,retrieve,"db")||!lua_rawequal(vm,db,-1))return 0;
    if(!raw_member(vm,db,"actor")||!binding::exact_id(vm,lua_gettop(vm),out->actor))return 0;
    if(!raw_member(vm,db,"storage")||!plain(vm,lua_gettop(vm)))return 0;
    const int storage=lua_gettop(vm);lua_rawgeti(vm,storage,out->npc);
    if(!plain(vm,lua_gettop(vm))||!raw_member(vm,lua_gettop(vm),"object")||!binding::exact_id(vm,lua_gettop(vm),out->npc_object))return 0;
    lua_rawgeti(vm,storage,0);const int row=lua_gettop(vm);
    // Exact actor-zero storage row, not a member profile or count inferred
    // from hired IDs. Missing original pstor/key means the original default 0.
    if(!plain(vm,row)||!raw_member(vm,row,"object")||!binding::exact_id(vm,lua_gettop(vm),out->actor)||!raw_member(vm,row,"pstor"))return 0;
    if(lua_isnil(vm,-1)){out->ok=true;return 0;}
    if(!plain(vm,lua_gettop(vm)))return 0;lua_pushlstring(vm,counter.data(),counter.size());lua_rawget(vm,-2);
    if(lua_isnil(vm,-1)){out->ok=true;return 0;}
    if(lua_type(vm,-1)!=LUA_TNUMBER)return 0;const auto v=lua_tonumber(vm,-1);
    if(!std::isfinite(v)||v<0||v>3||std::floor(v)!=v)return 0;
    out->value=unsigned(v);out->ok=true;return 0;
}
inline bool actual(CActor& actor,CAI_Stalker& npc){
    const auto& owner=static_cast<const CInventoryOwner&>(npc);
    const auto specific=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto group=owner.CharacterInfo().Community().id();
    return g_actor==&actor&&actor.ID()==0&&actor.getReady()&&!actor.getDestroy()&&actor.g_Alive()&&npc.ID()!=0&&npc.ID()!=UINT16_MAX&&npc.getReady()&&!npc.getDestroy()&&npc.g_Alive()&&
        specific.c_str()&&std::string_view(specific.c_str())=="jup_b15_zulus"&&group.c_str()&&std::string_view(group.c_str())=="stalker"&&g_pGameLevel&&
        Level().name().c_str()&&std::string_view(Level().name().c_str())=="jupiter"&&Level().Objects.net_Find(actor.ID())==&actor&&Level().Objects.net_Find(npc.ID())==&npc;
}
}
struct Read{bool passed{};std::string identity;};
inline std::optional<Read> review(lua_State* vm,std::string_view callback,std::string_view topic_id,std::string_view phrase,CActor& canonical,CGameObject& contact)noexcept{
    try{
        const auto* rule=find(callback);auto* npc=dynamic_cast<CAI_Stalker*>(&contact);
        if(!rule||!allowed(*rule,topic_id,phrase)||!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(canonical)!=typeid(CActor)||
           !vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm)||!detail::actual(canonical,*npc))return {};
        const auto expected=detail::installed(*rule);if(!expected)return {};
        const auto* actor=canonical.OXRMP_ExistingLuaGameObject();const auto* speaker=npc->OXRMP_ExistingLuaGameObject();if(!actor||!speaker)return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Proof proof{rule,&*expected,actor,speaker,npc->ID()};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok||npc->OXRMP_ExistingLuaGameObject()!=speaker||canonical.OXRMP_ExistingLuaGameObject()!=actor||!detail::actual(canonical,*npc))return {};
        const auto value=evaluate(*rule,proof.value);if(!value)return {};
        return Read{*value,"stock_zulus_count:"+std::to_string(npc->ID())+":"+std::to_string(proof.value)};
    }catch(...){return {};}
}
}

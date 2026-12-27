#pragma once
#include "stock_party_recruitment_rules.hpp"
#include "stock_faction_dialogue_binding_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "Actor.h"
#include "ai/stalker/ai_stalker.h"
#include "Level.h"
#include "character_info.h"

namespace oxrmp::stock_party_recruitment {
namespace detail {
namespace original=ground_native::cop_supply;
namespace binding=stock_faction_dialogue::binding;
using original::Bytes;
inline constexpr original::Pin manager{"dialog_manager.script",32981,UINT64_C(0xae36158fbdc1c9de),
    {{0xb2,0x97,0xd9,0x21,0xb8,0x4d,0xad,0x02,0xd5,0xa7,0xd6,0xcd,0xda,0xaf,0xbf,0x85,0xfd,0x52,0x31,0xbd}}};
// Exact original leaf ranges, including both stock disabled-phrase tables.
// The original predicate captures exactly ONE local quest-disabled table;
// the ordinary disabled table is a module member. No script bodies shipped.
struct Expected{Bytes predicate,npc,action;};
inline std::optional<Expected> installed(){
    if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto condition=stock_alife_condition::detail::mounted_slice(manager,29239,29522);
    const auto action=stock_alife_condition::detail::mounted_slice(manager,29568,29775);
    const auto who=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[0],17223,17336);
    if(!condition||!action||!who)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    auto compile=[&](const std::string& code,unsigned captures)->std::optional<Bytes>{
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_party_recruitment_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        return original::code(scratch.vm,1,captures);
    };
    const auto p=compile("local quest_disabled_phrases;return function(fs,ss,dn,ppi,pi)"+*condition,1);
    const auto n=compile("return function(first_speaker,second_speaker)"+*who,0);
    const auto a=compile("return function(fs,ss,dn,pi)"+*action,0);
    if(!p||!n||!a)return {};
    return Expected{*p,*n,*a};
}
struct Proof{const Expected* expected{};const CScriptGameObject* actor{};const CScriptGameObject* npc_object{};u16 npc{};std::string_view topic;
    bool ordinary_disabled{},quest_disabled{},ok{};};
inline bool code_is(lua_State* vm,int fn,const Bytes& bytes,unsigned captures,const char* owner){
    const auto actual=original::code(vm,fn,captures);return actual&&*actual==bytes&&original::environment(vm,fn,owner);
}
inline std::optional<bool> disabled(lua_State* vm,int table,u16 npc,std::string_view topic){
    if(!original::plain(vm,table))return {};
    lua_rawgeti(vm,table,npc);
    if(lua_isnil(vm,-1)){lua_pop(vm,1);return false;}
    if(!original::plain(vm,lua_gettop(vm)))return {};
    lua_pushlstring(vm,topic.data(),topic.size());lua_rawget(vm,-2);
    if(!lua_isnil(vm,-1)&&!lua_isboolean(vm,-1))return {};
    const bool answer=lua_toboolean(vm,-1)!=0;lua_pop(vm,2);return answer;
}
inline int inspect(lua_State* vm){
    auto* out=static_cast<Proof*>(lua_touserdata(vm,1));if(!out||!out->expected||!out->actor||!out->npc_object||!topic(out->topic)||!lua_checkstack(vm,180))return 0;
    const auto& expected=*out->expected;using namespace original;
    if(!module(vm,"dialog_manager"))return 0;const int stock=lua_gettop(vm);
    if(!raw_member(vm,stock,"precondition_is_phrase_disabled"))return 0;const int fn=lua_gettop(vm);
    if(!code_is(vm,fn,expected.predicate,1,"dialog_manager"))return 0;
    // CPhraseDialog::Precondition receives empty phrase ID for the topic.
    // The pinned original script substitutes the *actual* topic key.
    if(!resolve(vm,fn,"disabled_phrases"))return 0;const int ordinary=lua_gettop(vm);
    if(!raw_member(vm,stock,"disabled_phrases")||!lua_rawequal(vm,ordinary,-1)||!plain(vm,ordinary))return 0;
    const auto* up=lua_getupvalue(vm,fn,1);if(!up||std::strcmp(up,"quest_disabled_phrases")||!plain(vm,lua_gettop(vm)))return 0;
    const int quest=lua_gettop(vm);if(lua_rawequal(vm,ordinary,quest)||lua_getupvalue(vm,fn,2))return 0;
    if(!resolve(vm,fn,"dialogs"))return 0;const int dialogs=lua_gettop(vm);
    if(!module(vm,"dialogs")||!lua_rawequal(vm,dialogs,-1)||!raw_member(vm,dialogs,"who_is_npc"))return 0;
    const int selector=lua_gettop(vm);if(!code_is(vm,selector,expected.npc,0,"dialogs")||!resolve(vm,selector,"db"))return 0;
    const int db=lua_gettop(vm);if(!module(vm,"db")||!lua_rawequal(vm,db,-1)||!raw_member(vm,db,"actor")||
       !binding::exact_id(vm,lua_gettop(vm),out->actor))return 0;
    if(!raw_member(vm,db,"storage")||!plain(vm,lua_gettop(vm)))return 0;
    lua_rawgeti(vm,-1,out->npc);
    if(!plain(vm,lua_gettop(vm))||!raw_member(vm,lua_gettop(vm),"object")||!binding::exact_id(vm,lua_gettop(vm),out->npc_object))return 0;
    if(out->topic==monolith){
        // Original top-level action is part of the loaded source identity,
        // not an event: stock CPhraseDialog only invokes Action on the
        // spoken phrase helper. Never execute this dormant topic action.
        if(!raw_member(vm,stock,"action_disable_phrase")||!code_is(vm,lua_gettop(vm),expected.action,0,"dialog_manager"))return 0;
    }
    const auto a=disabled(vm,ordinary,out->npc,out->topic),b=disabled(vm,quest,out->npc,out->topic);
    if(!a||!b)return 0;
    out->ordinary_disabled=*a;out->quest_disabled=*b;out->ok=true;return 0;
}
inline bool actual(CActor& actor,CAI_Stalker& npc,std::string_view topic_id){
    const auto& owner=static_cast<const CInventoryOwner&>(npc);
    const auto specific=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto community=owner.CharacterInfo().Community().id();
    return actor.ID()==0&&actor.getReady()&&!actor.getDestroy()&&actor.g_Alive()&&npc.ID()!=0&&npc.ID()!=UINT16_MAX&&npc.getReady()&&!npc.getDestroy()&&npc.g_Alive()&&
        specific.c_str()&&community.c_str()&&contact(topic_id,specific.c_str(),community.c_str())&&g_pGameLevel&&
        Level().Objects.net_Find(actor.ID())==&actor&&Level().Objects.net_Find(npc.ID())==&npc;
}
}
struct Read{bool passed{};std::string identity;};
inline std::optional<Read> review(lua_State* vm,std::string_view callback,std::string_view topic_id,std::string_view phrase,
    CActor& canonical,CGameObject& contact)noexcept{
    try{
        auto* npc=dynamic_cast<CAI_Stalker*>(&contact);
        if(!allowed(callback,topic_id,phrase)||!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(canonical)!=typeid(CActor)||
           !vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm)||
           !detail::actual(canonical,*npc,topic_id))return {};
        const auto expected=detail::installed();if(!expected)return {};
        const auto* actor=canonical.OXRMP_ExistingLuaGameObject();const auto* speaker=npc->OXRMP_ExistingLuaGameObject();if(!actor||!speaker)return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Proof proof{&*expected,actor,speaker,npc->ID(),topic_id};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok||npc->OXRMP_ExistingLuaGameObject()!=speaker||canonical.OXRMP_ExistingLuaGameObject()!=actor||!detail::actual(canonical,*npc,topic_id))return {};
        return Read{available(proof.ordinary_disabled,proof.quest_disabled),"original_topic_disabled:"+std::to_string(npc->ID())+":"+std::to_string(proof.ordinary_disabled)+":"+std::to_string(proof.quest_disabled)};
    }catch(...){return {};}
}
}

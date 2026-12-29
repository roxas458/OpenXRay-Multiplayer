#pragma once
#include "stock_faction_dialogue_rules.hpp"
#include "stock_faction_dialogue_binding_native.hpp"
#include "stock_alife_condition_native.hpp"
#include "ai/stalker/ai_stalker.h"
#include "Actor.h"
#include "Level.h"

namespace oxrmp::stock_faction_dialogue {
namespace detail {
namespace original=ground_native::cop_supply;
using original::Bytes;
inline constexpr original::Pin relation_pin{"game_relations.script",10777,UINT64_C(0x790b0601e4524dff),
    {{0x7f,0x2f,0x91,0xc5,0xeb,0xb8,0x56,0x94,0xe3,0x41,0x59,0x7a,0x8f,0x85,0x82,0xa8,0xd9,0xe3,0xb3,0xc6}}};
struct Expected{Bytes body,helper;std::optional<Bytes> delegate;};
inline std::optional<Expected> installed(const Rule& rule){
    if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto body=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[1],rule.begin,rule.end);
    const auto helper=stock_alife_condition::detail::mounted_slice(relation_pin,2799,2852);
    if(!body||!helper)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    auto compile=[&](const std::string& code)->std::optional<Bytes>{
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_story_relation_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        return original::code(scratch.vm,1,0);
    };
    const auto predicate=compile("return function(first_speaker,second_speaker)"+*body);
    const auto relation=compile("return function(npc1,npc2)"+*helper);
    if(!predicate||!relation)return {};
    Expected result{*predicate,*relation,{}};
    if(!rule.delegate.empty()){
        const auto* target=find(rule.delegate);
        if(rule.test!=Test::not_enemy||!target||target->test!=Test::enemy||target->duty!=rule.duty||!target->delegate.empty())return {};
        const auto slice=stock_alife_condition::detail::mounted_slice(stock_alife_condition::detail::inputs[1],target->begin,target->end);if(!slice)return {};
        result.delegate=compile("return function(first_speaker,second_speaker)"+*slice);
        if(!result.delegate)return {};
    }return result;
}
struct Proof{const Rule* rule{};const Expected* expected{};const CScriptGameObject* actor{};const CScriptGameObject* contact{};u16 npc{};bool ok{};};
inline bool code_is(lua_State* vm,int fn,const Bytes& expected,const char* module){
    const auto actual=original::code(vm,fn,0);return actual&&*actual==expected&&original::environment(vm,fn,module);
}
inline int inspect(lua_State* vm){
    auto* out=static_cast<Proof*>(lua_touserdata(vm,1));
    if(!out||!out->rule||!out->expected||!out->actor||!out->contact||!lua_checkstack(vm,180))return 0;
    using namespace original;
    const auto& rule=*out->rule;const auto& expected=*out->expected;
    if(!module(vm,"dialogs_jupiter"))return 0;const int stock=lua_gettop(vm);
    const auto name=rule.callback.substr(16);lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,stock);
    int fn=lua_gettop(vm);if(!code_is(vm,fn,expected.body,"dialogs_jupiter"))return 0;
    if(expected.delegate){
        const auto delegate=rule.delegate.substr(16);
        if(!resolve(vm,fn,delegate.data()))return 0;const int target=lua_gettop(vm);
        lua_pushlstring(vm,delegate.data(),delegate.size());lua_rawget(vm,stock);
        if(!lua_rawequal(vm,target,-1)||!code_is(vm,target,*expected.delegate,"dialogs_jupiter"))return 0;fn=target;
    }
    // Prove the exact original pure directional relation helper and native
    // registered enum/method. Never invoke a story predicate, __index or Lua action.
    if(!resolve(vm,fn,"game_relations"))return 0;const int relations=lua_gettop(vm);
    if(!module(vm,"game_relations")||!lua_rawequal(vm,relations,-1)||!raw_member(vm,relations,"get_npcs_relation")||
       !code_is(vm,lua_gettop(vm),expected.helper,"game_relations"))return 0;
    if(!resolve(vm,fn,"game_object")||!binding::exact_constants(vm,lua_gettop(vm)))return 0;
    // Both native game-object receivers must still be the original actual
    // bound objects. db.storage is only used to read the NPC's existing Lua
    // object, not as evidence of its identity or relationship.
    if(!module(vm,"db"))return 0;const int db=lua_gettop(vm);
    if(!raw_member(vm,db,"actor")||!binding::exact_binding(vm,lua_gettop(vm),out->actor))return 0;
    if(!raw_member(vm,db,"storage")||!plain(vm,lua_gettop(vm)))return 0;
    lua_rawgeti(vm,-1,out->npc);
    if(!plain(vm,lua_gettop(vm))||!raw_member(vm,lua_gettop(vm),"object")||
       !binding::exact_binding(vm,lua_gettop(vm),out->contact))return 0;
    out->ok=true;return 0;
}
inline std::optional<Relation> observed(CActor& actor,CAI_Stalker& npc,bool duty){
    // Exact original leader and real story faction; no generic
    // actor substitution, guessed reputation or mutation of relation tables.
    const CInventoryOwner& owner=static_cast<const CInventoryOwner&>(npc);
    const auto id=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto group=owner.CharacterInfo().Community().id();
    if(g_actor!=&actor||actor.ID()!=0||!actor.getReady()||!actor.g_Alive()||actor.getDestroy()||
       !npc.getReady()||!npc.g_Alive()||npc.getDestroy()||
       !id.c_str()||std::string_view(id.c_str())!=leader(duty)||!group.c_str()||std::string_view(group.c_str())!=community(duty)||
       actor.Community()==NO_COMMUNITY_INDEX||actor.Rank()==NO_RANK||actor.Reputation()==NO_REPUTATION||
       !g_pGameLevel||!Level().name().c_str()||std::string_view(Level().name().c_str())!="jupiter"||
       Level().Objects.net_Find(actor.ID())!=&actor||Level().Objects.net_Find(npc.ID())!=&npc)return {};
    // In the actual original recruitment graph these are NPC utterances;
    // stock PhraseDialog passes that NPC FIRST. The canonical actor0 is the
    // shared campaign's story-relation target. The requesting player's
    // independently solved contact and nonhostile state are checked earlier.
    switch(npc.tfGetRelationType(&actor)){
    case ALife::eRelationTypeFriend:return Relation::friend_;
    case ALife::eRelationTypeNeutral:return Relation::neutral;
    case ALife::eRelationTypeEnemy:return Relation::enemy;
    default:return {}; // unknown relation is not "not enemy"
    }
}
}
struct Read{bool passed{};std::string identity;};
inline std::optional<Read> review(lua_State* vm,std::string_view callback,std::string_view topic_id,std::string_view phrase,
    CActor& canonical,CGameObject& contact)noexcept{
    try{
        const auto* rule=find(callback);
        auto* npc=dynamic_cast<CAI_Stalker*>(&contact);
        if(!rule||(!allows(*rule,topic_id,phrase,true)&&!allows_start(*rule,topic_id,phrase))||!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(canonical)!=typeid(CActor)||
           !vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
        const auto before=detail::observed(canonical,*npc,rule->duty);if(!before)return {};
        const auto expected=detail::installed(*rule);if(!expected)return {};
        const auto* actor=canonical.OXRMP_ExistingLuaGameObject();const auto* speaker=npc->OXRMP_ExistingLuaGameObject();
        if(!actor||!speaker)return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Proof proof{rule,&*expected,actor,speaker,npc->ID()};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok||npc->OXRMP_ExistingLuaGameObject()!=speaker||canonical.OXRMP_ExistingLuaGameObject()!=actor||
           detail::observed(canonical,*npc,rule->duty)!=before)return {};
        return Read{evaluate(*rule,*before),"stock_relation:"+std::string(callback)+":npc="+std::to_string(npc->ID())+":canonical="+std::to_string(unsigned(*before))};
    }catch(...){return {};}
}
}

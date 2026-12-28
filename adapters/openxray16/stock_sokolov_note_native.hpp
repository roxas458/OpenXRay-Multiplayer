#pragma once
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "Actor.h"
#include "ai/stalker/ai_stalker.h"
#include "character_info.h"
#include "Level.h"

namespace oxrmp::stock_sokolov_note {
inline constexpr char topic[]="pri_a15_sokolov_evacuation_point", callback[]="dialogs_jupiter.pri_a15_sokolov_actor_has_not_note";
inline constexpr char section[]="jup_b205_sokolov_note";
namespace detail {
namespace installed=stock_alife_condition::detail;
namespace orig=ground_native::cop_supply;
namespace binding=stock_actor_wallet_condition::binding;
// Resolve the two active original leaf prototypes in a scratch state. No
// game callback is called, and no commercial script text is redistributed.
struct Shapes{orig::Bytes yes,no;};
inline std::optional<Shapes> shapes(){
    if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto& file=installed::inputs[1];
    const auto yes=installed::mounted_slice(file,47628,47690),no=installed::mounted_slice(file,47768,47848);
    if(!yes||!no)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    const auto compile=[&](const std::string& leaf)->std::optional<orig::Bytes>{
        const auto src="return function(first_speaker,second_speaker)"+leaf;
        lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,src.data(),src.size(),"=oxrmp_sokolov_evacuation")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,0);
    };
    const auto a=compile(*yes),b=compile(*no);if(!a||!b)return {};return Shapes{*a,*b};
}
struct Call{const CScriptGameObject* actor;const Shapes* shape;bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Call*>(lua_touserdata(vm,1));if(!out||!out->actor||!out->shape||!lua_checkstack(vm,128))return 0;
    constexpr char mod[]="dialogs_jupiter",pos[]="pri_a15_sokolov_actor_has_note";
    if(!orig::module(vm,mod))return 0;
    const int table=lua_gettop(vm);if(!orig::raw_member(vm,table,"pri_a15_sokolov_actor_has_not_note"))return 0;
    const int neg=lua_gettop(vm);
    const auto same=[&](int at,const orig::Bytes& expected){const auto bytes=orig::code(vm,at,0);return bytes&&*bytes==expected;};
    if(!same(neg,out->shape->no)||!orig::environment(vm,neg,mod)||!orig::resolve(vm,neg,pos))return 0;
    const int fn=lua_gettop(vm);if(!orig::raw_member(vm,table,pos)||!lua_rawequal(vm,fn,-1)||
       !same(fn,out->shape->yes)||!orig::environment(vm,fn,mod)||!orig::resolve(vm,fn,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||!binding::exact_object(vm,lua_gettop(vm),out->actor))return 0;
    out->ok=true;return 0;
}
inline bool actual(CActor& a,CGameObject& c){
    auto* npc=dynamic_cast<CAI_Stalker*>(&c);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(a)!=typeid(CActor)||g_actor!=&a||a.ID()!=0||
       !g_pGameLevel||!a.getReady()||a.getDestroy()||!a.g_Alive()||!npc->getReady()||npc->getDestroy()||!npc->g_Alive()||
       Level().Objects.net_Find(0)!=&a||Level().Objects.net_Find(npc->ID())!=npc)return false;
    const auto& owner=static_cast<const CInventoryOwner&>(*npc);
    const auto profile=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=owner.CharacterInfo().Community().id();
    return profile.c_str()&&!std::strcmp(profile.c_str(),"pri_a15_sokolov")&&faction.c_str()&&!std::strcmp(faction.c_str(),"army");
}
}
// Only the "ask about the evacuation point without the note" topic.
// Delivering the note and paying the army medkit are separate original
// effects: presence must NOT make those operations available via this path.
inline std::optional<bool> absent(lua_State* vm,CActor& actor,CGameObject& npc){
    if(!detail::actual(actor,npc)||!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
    const auto* wrapper=actor.OXRMP_ExistingLuaGameObject();if(!wrapper)return {};
    const auto shape=detail::shapes();if(!shape)return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);detail::Call call{wrapper,&*shape};const int rc=lua_cpcall(vm,detail::inspect,&call);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!call.ok||wrapper!=actor.OXRMP_ExistingLuaGameObject()||!detail::actual(actor,npc))return {};
    auto& inv=actor.inventory();if(inv.GetOwner()!=static_cast<CInventoryOwner*>(&actor)||inv.m_all.size()>512)return {};
    // The pinned CScriptGameObject::GetObjectByName delegates to this
    // m_all lookup. Validate every child before asking the native inventory,
    // so incomplete/moving replication is not accepted as a missing note.
    CInventoryItem* exact=nullptr;
    for(auto* item:inv.m_all){
        if(!item||item->m_pInventory!=&inv)return {};
        auto& obj=item->object();if(!obj.cNameSect().c_str()||obj.H_Parent()!=&actor||obj.getDestroy()||Level().Objects.net_Find(obj.ID())!=&obj)return {};
        if(!std::strcmp(obj.cNameSect().c_str(),section)){if(exact)return {};exact=item;}
    }
    if(inv.GetItemFromInventory(section)!=exact)return {};
    return exact==nullptr;
}
}

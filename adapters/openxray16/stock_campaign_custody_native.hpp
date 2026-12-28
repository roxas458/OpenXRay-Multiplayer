#pragma once
#include "stock_campaign_custody_rules.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "Actor.h"
#include "ai/stalker/ai_stalker.h"
#include "character_info.h"
#include "Level.h"
namespace oxrmp::stock_campaign_custody {
namespace detail {
namespace installed=stock_alife_condition::detail;
namespace orig=ground_native::cop_supply;
namespace binding=stock_actor_wallet_condition::binding;
struct Shapes{orig::Bytes condition;std::optional<orig::Bytes> delegate;};
inline std::optional<Shapes> shapes(const Rule& r){
    if(r.file>=std::size(installed::inputs)||!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
    const auto& file=installed::inputs[r.file];
    const auto leaf=installed::mounted_slice(file,r.begin,r.end);if(!leaf)return {};
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};
    const auto compile=[&](const std::string& code)->std::optional<orig::Bytes>{
        const auto text="return function(first_speaker,second_speaker)"+code;lua_settop(scratch.vm,0);
        if(luaL_loadbuffer(scratch.vm,text.data(),text.size(),"=oxrmp_campaign_custody")||lua_pcall(scratch.vm,0,1,0))return {};
        return orig::code(scratch.vm,1,0);
    };
    const auto primary=compile(*leaf);if(!primary)return {};
    Shapes out{*primary,{}};
    if(!r.delegate.empty()){
        const auto source=installed::mounted_slice(file,r.delegate_begin,r.delegate_end);
        if(!source)return {};out.delegate=compile(*source);if(!out.delegate)return {};
    }
    return out;
}
struct Call{const CScriptGameObject* actor;const Rule* rule;const Shapes* shape;bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Call*>(lua_touserdata(vm,1));if(!out||!out->actor||!out->rule||!out->shape||!lua_checkstack(vm,128))return 0;
    const auto& r=*out->rule;const char* mod=r.file==1?"dialogs_jupiter":"dialogs_zaton";
    if(!orig::module(vm,mod))return 0;
    const int table=lua_gettop(vm);if(!orig::raw_member(vm,table,r.function.data()))return 0;
    const auto same=[&](int at,const orig::Bytes& expected){const auto bytes=orig::code(vm,at,0);return bytes&&*bytes==expected&&orig::environment(vm,at,mod);};
    int fn=lua_gettop(vm);if(!same(fn,out->shape->condition))return 0;
    if(!r.delegate.empty()){
        if(!out->shape->delegate||!orig::resolve(vm,fn,r.delegate.data()))return 0;
        fn=lua_gettop(vm);
        if(!orig::raw_member(vm,table,r.delegate.data())||!lua_rawequal(vm,fn,-1)||!same(fn,*out->shape->delegate))return 0;
    }
    if(!orig::resolve(vm,fn,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||!binding::exact_object(vm,lua_gettop(vm),out->actor))return 0;
    out->ok=true;return 0;
}
inline bool actual(CActor& a,CGameObject& c,const Rule& r){
    auto* npc=dynamic_cast<CAI_Stalker*>(&c);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(a)!=typeid(CActor)||g_actor!=&a||a.ID()!=0||
       !g_pGameLevel||!Level().name().c_str()||std::strcmp(Level().name().c_str(),"zaton")||
       !a.getReady()||a.getDestroy()||!a.g_Alive()||!npc->getReady()||npc->getDestroy()||!npc->g_Alive()||
       Level().Objects.net_Find(0)!=&a||Level().Objects.net_Find(npc->ID())!=npc)return false;
    const auto& owner=static_cast<const CInventoryOwner&>(*npc);
    const auto profile=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=owner.CharacterInfo().Community().id();
    return profile.c_str()&&r.profile==profile.c_str()&&faction.c_str()&&!std::strcmp(faction.c_str(),"stalker");
}
}
struct Read{bool passed{};std::string identity;};
inline std::optional<Read> review(lua_State* vm,const Rule& rule,CActor& actor,CGameObject& npc){
    if(!detail::actual(actor,npc,rule)||!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
    const auto* wrapper=actor.OXRMP_ExistingLuaGameObject();if(!wrapper)return {};
    const auto shape=detail::shapes(rule);if(!shape)return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);detail::Call call{wrapper,&rule,&*shape};const int rc=lua_cpcall(vm,detail::inspect,&call);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!call.ok||wrapper!=actor.OXRMP_ExistingLuaGameObject()||!detail::actual(actor,npc,rule))return {};
    auto& inv=actor.inventory();if(inv.GetOwner()!=static_cast<CInventoryOwner*>(&actor)||inv.m_all.size()>512)return {};
    // All children checked on the current quiescent actor0. Every original
    // test records the actual object identity, including masked OR operands.
    std::string identity="stock_campaign_custody:"+std::to_string(npc.ID())+":";
    const auto passed=evaluate(rule,[&](std::string_view section)->std::optional<bool>{
        CInventoryItem* exact=nullptr;
        for(auto* item:inv.m_all){
            if(!item||item->m_pInventory!=&inv)return {};
            auto& obj=item->object();if(!obj.cNameSect().c_str()||obj.H_Parent()!=&actor||obj.getDestroy()||Level().Objects.net_Find(obj.ID())!=&obj)return {};
            if(section==obj.cNameSect().c_str()){if(exact)return {};exact=item;}
        }
        if(inv.GetItemFromInventory(section.data())!=exact)return {};
        identity+=(exact?std::to_string(exact->object().ID()):"none")+std::string(":");
        return exact!=nullptr;
    });
    if(!passed)return {};return Read{*passed,std::move(identity)};
}
}

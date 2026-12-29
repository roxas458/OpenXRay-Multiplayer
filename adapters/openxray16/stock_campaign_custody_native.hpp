#pragma once
#include "stock_campaign_custody_rules.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "Actor.h"
#include "ai/stalker/ai_stalker.h"
#include "character_info.h"
#include "Level.h"
#include "inventory_item.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "ai_space.h"
#include "xrServer.h"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "stock_story_life_native.hpp"
#include <iterator>
#include <algorithm>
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
    // The newly reviewed first-speaker prototypes do NOT reference db.
    // They are exact one-object reads. Cooperative story custody belongs
    // to the real actor-zero, so independently prove its original object
    // binding; never call the callback on a substituted Lua speaker.
    if(r.shared_speaker){
        if(!orig::module(vm,"db")||!orig::raw_member(vm,lua_gettop(vm),"actor")||!binding::exact_object(vm,lua_gettop(vm),out->actor))return 0;
    }else{
        if(!orig::resolve(vm,fn,"db"))return 0;
        const int db=lua_gettop(vm);
        if(!orig::module(vm,"db")||!lua_rawequal(vm,db,-1)||!orig::raw_member(vm,db,"actor")||!binding::exact_object(vm,lua_gettop(vm),out->actor))return 0;
    }
    out->ok=true;return 0;
}
// Original mounted quest-class definitions, owner-provided metadata only.
inline constexpr original_surge_task::cop::Pin quest_artefacts{43925,{{0x22,0xa2,0x56,0xff,0xf7,0x2e,0x02,0xe5,0x35,0x09,0x2e,0x24,0x9e,0x30,0x98,0xbd,0xe9,0x7b,0x5f,0x14}},UINT64_C(0xd9f50b186fb6574b)};
inline constexpr original_surge_task::cop::Pin product62{9163,{{0x49,0x3d,0x18,0xde,0x92,0x5a,0xe2,0x35,0xbc,0xce,0x86,0x23,0xf8,0x66,0x85,0x92,0xad,0x56,0xd8,0x89}},UINT64_C(0x487d9cb93d2e8506)};
inline bool protected_story_item(const Rule& r,CActor& actor,CInventoryItem& item){
    const auto section=r.sections[0];auto& object=item.object();
    if(!r.shared_speaker||section.empty()||!pSettings||!pSettings->section_exist(section.data())||
       !pSettings->line_exist(section.data(),"quest_item")||!pSettings->r_bool(section.data(),"quest_item")||
       !item.IsQuestItem()||item.CanTrade()||item.is_helper_item()||item.GetDropManual()||!object.Local()||!object.getReady()||!object.is_spawned()||
       !object.cNameSect().c_str()||section!=object.cNameSect().c_str()||object.getDestroy()||object.object_removed()||
       !Level().Server||!g_ai_space||!ai().get_alife()||actor.ID()!=0)return false;
    const bool gauss=section=="pri_a17_gauss_rifle";
    if(!original_surge_task::cop_resource("$game_config$",gauss?"weapons\\w_gauss.ltx":"misc\\artefacts.ltx",gauss?product62:quest_artefacts))return false;
    if(gauss){
        // The real original shock animation, sleep and two-game-hour
        // awakening are still performed by stock NPC logic. No card or
        // later workshop/mission flag is minted by this read.
        constexpr original_surge_task::cop::Pin mechanic{5490,{{0xa4,0x63,0x74,0xac,0x62,0x7d,0xe4,0x9e,0xba,0x6f,0x28,0x97,0x8a,0x8c,0x79,0x93,0xc0,0xb4,0x01,0xb0}},UINT64_C(0x01aa8f620991ed96)};
        constexpr original_surge_task::cop::Pin sleep{1145,{{0xb6,0xcd,0x8b,0x52,0xa4,0xa6,0x9f,0x4e,0xbf,0xe7,0x7d,0xd1,0xa4,0x64,0x1e,0x55,0x24,0x2e,0xd5,0x3b}},UINT64_C(0x7d28793bc2abcd36)};
        if(!original_surge_task::cop_resource("$game_config$","scripts\\zaton\\zat_a2_stalker_mechanic.ltx",mechanic)||
           !original_surge_task::cop_resource("$game_config$","scripts\\zaton\\zat_b3_tech_drunk_control.ltx",sleep))return false;
    }
    const auto& sim=ai().alife();const auto* host=Level().Server->GetServerClient();const auto* a=sim.graph().actor();
    const auto* entity=Level().Server->ID_to_entity(object.ID());
    const auto* stock=dynamic_cast<const CSE_ALifeInventoryItem*>(entity);const auto* dynamic=dynamic_cast<const CSE_ALifeDynamicObject*>(entity);
    if(!host||!host->flags.bLocal||!host->flags.bConnected||!a||a!=Level().Server->ID_to_entity(0)||a->owner!=host||
       !stock||stock->base()!=entity||!dynamic||entity->ID!=object.ID()||entity->owner!=host||entity->ID_Parent!=0||entity->ID_Phantom!=UINT16_MAX||
       entity->m_tClassID!=object.GetClassId()||!entity->s_name.c_str()||section!=entity->s_name.c_str()||!entity->children.empty()||
       dynamic->m_alife_simulator!=&sim||!dynamic->m_bOnline||!dynamic->m_bALifeControl||sim.objects().object(entity->ID,true)!=dynamic||
       std::count(a->children.begin(),a->children.end(),entity->ID)!=1)return false;
    // Protect the one physical quest stock instance against duplicate section
    // records or another parent, including offline ALife entities.
    unsigned copies=0,parents=0;const auto& all=sim.objects().objects();if(all.size()>UINT16_MAX)return false;
    for(const auto& [id,row]:all){
        if(!row||row->ID!=id)return false;
        if(row->s_name.c_str()&&section==row->s_name.c_str()&&(row!=dynamic||++copies!=1))return false;
        const auto count=std::count(row->children.begin(),row->children.end(),entity->ID);
        if(count&&(row!=a||count!=1||++parents!=1))return false;
    }
    if(copies!=1||parents!=1)return false;
    if(!r.story_key.empty()){
        namespace trace=stock_story_life_condition::contact_trace;
        if(!GEnv.ScriptEngine||!pSettings->line_exist(section.data(),"story_id"))return false;
        const auto* key=pSettings->r_string(section.data(),"story_id");
        if(!key||r.story_key!=key||trace::observe_registered_pair(GEnv.ScriptEngine->lua(),key,entity->ID,true)!=trace::Pair::matched)return false;
    }
    return true;
}
inline bool actual(CActor& a,CGameObject& c,const Rule& r){
    auto* npc=dynamic_cast<CAI_Stalker*>(&c);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||typeid(a)!=typeid(CActor)||g_actor!=&a||a.ID()!=0||
       !g_pGameLevel||!Level().name().c_str()||r.level!=Level().name().c_str()||
       !a.getReady()||a.getDestroy()||!a.g_Alive()||!npc->getReady()||npc->getDestroy()||!npc->g_Alive()||
       Level().Objects.net_Find(0)!=&a||Level().Objects.net_Find(npc->ID())!=npc)return false;
    const auto& owner=static_cast<const CInventoryOwner&>(*npc);
    const auto profile=owner.CharacterInfo().OXRMP_SpecificCharacterId();const auto faction=owner.CharacterInfo().Community().id();
    return profile.c_str()&&r.profile==profile.c_str()&&faction.c_str()&&r.community==faction.c_str();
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
        if(exact&&rule.shared_speaker&&!detail::protected_story_item(rule,actor,*exact))return {};
        identity+=(exact?std::to_string(exact->object().ID()):"none")+std::string(":");
        return exact!=nullptr;
    });
    if(!passed)return {};return Read{*passed,std::move(identity)};
}
}

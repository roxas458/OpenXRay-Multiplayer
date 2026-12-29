#pragma once
#include "stock_dialogue_money_rules.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "stock_script_shape_lua.hpp"
// The original helper references host-global db.actor; invoking it with a
// managed guest would pay the wrong actor. Review the complete original leaf
// and dependencies, then the native one-shot wallet Gate adapts its exact
// personal economic effect. Original diagnostic logging and UI news are not
// run on actor zero for another player.
namespace oxrmp::stock_dialogue_money {
namespace detail {
namespace original=ground_native::cop_supply;
using original::Bytes;using original::Pin;
inline constexpr const char* modules[]{"dialogs_zaton","dialogs_jupiter","dialogs_pripyat"};
inline constexpr Pin stats_pin{"game_stats.script",5231,UINT64_C(0xa900303b0de4028e),
    {{0x2c,0x20,0x82,0x3d,0x97,0x84,0x97,0xee,0xf9,0x6b,0xeb,0xc9,0x5e,0x6b,0x4f,0x90,0xd0,0xfb,0x28,0x29}}};
inline constexpr Pin news_pin{"news_manager.script",9814,UINT64_C(0xb7b9a9f145471a35),
    {{0xb0,0xc6,0xac,0x22,0xa5,0xc3,0x41,0x96,0x49,0x7e,0xc2,0x9b,0x7b,0x69,0x38,0x65,0x8e,0x03,0xda,0x38}}};
struct Expected{Bytes wrapper,helper,npc,stats,news;unsigned stats_captures{};};
inline std::optional<Expected> installed(const Rule& rule)noexcept{
    try{
        if(rule.file>=std::size(modules)||!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        using stock_alife_condition::detail::mounted_slice;
        const auto& inputs=stock_alife_condition::detail::inputs;
        const auto wrapper=mounted_slice(inputs[rule.file==0?2:rule.file==1?1:3],rule.begin,rule.end);
        const auto helper=rule.payment?mounted_slice(inputs[0],14794,15063):mounted_slice(inputs[0],14599,14722);
        const auto npc=mounted_slice(inputs[0],17223,17337);
        const auto stats=mounted_slice(stats_pin,4645,5171,768),news=mounted_slice(news_pin,8930,9814,1024);
        if(!wrapper||!helper||!npc||!stats||!news)return {};
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        const auto load=[&](const std::string& code){lua_settop(scratch.vm,0);return !luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_stock_money_shape")&&!lua_pcall(scratch.vm,0,1,0);};
        const auto compile=[&](const std::string& code)->std::optional<Bytes>{if(!load(code))return {};return original::code(scratch.vm,1,0);};
        const auto w=compile("return function(first_speaker,second_speaker)"+*wrapper);
        const auto h=compile("return function(first_speaker,second_speaker,num)"+*helper);
        const auto n=compile("return function(first_speaker,second_speaker)"+*npc);
        const auto ui=compile("return function(actor,type,amount)"+*news);
        if(!w||!h||!n||!ui||!load("local stats={};local actor_money_quest=6;local actor_money_total=7;return function(money_i)"+*stats))return {};
        unsigned captures=0;while(lua_getupvalue(scratch.vm,1,int(captures+1))){lua_pop(scratch.vm,1);if(++captures>3)return {};}
        const auto log=original::code(scratch.vm,1,captures);if(!log||!captures)return {};
        return Expected{*w,*h,*n,*log,*ui,captures};
    }catch(...){return {};}
}
struct Proof{const Rule* rule{};const Expected* expected{};const CScriptGameObject* canonical{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Proof*>(lua_touserdata(vm,1));if(!out||!out->rule||!out->expected||!out->canonical||!lua_checkstack(vm,180))return 0;
    using namespace original;const auto& rule=*out->rule;const auto& expected=*out->expected;
    const auto* name=modules[rule.file];const auto key=rule.callback.substr(std::strlen(name)+1);
    if(!module(vm,name))return 0;const int stock=lua_gettop(vm);
    lua_pushlstring(vm,key.data(),key.size());lua_rawget(vm,stock);const int wrapper=lua_gettop(vm);
    const auto w=code(vm,wrapper,0);if(!w||!(*w==expected.wrapper)||!environment(vm,wrapper,name))return 0;
    // Verify the exact global module paths and leaf function resolution,
    // never run the original helper with the host's db.actor.
    if(!resolve(vm,wrapper,"dialogs"))return 0;const int dialogs=lua_gettop(vm);
    if(!module(vm,"dialogs")||!lua_rawequal(vm,dialogs,-1)||!raw_member(vm,dialogs,rule.payment?"relocate_money_from_actor":"relocate_money_to_actor"))return 0;
    const int helper=lua_gettop(vm);const auto h=code(vm,helper,0);
    if(!h||!(*h==expected.helper)||!environment(vm,helper,"dialogs"))return 0;
    if(rule.payment){
        if(!resolve(vm,helper,"who_is_npc"))return 0;const int npc=lua_gettop(vm);const auto n=code(vm,npc,0);
        if(!n||!(*n==expected.npc)||!environment(vm,npc,"dialogs")||!raw_member(vm,dialogs,"who_is_npc")||!lua_rawequal(vm,npc,-1))return 0;
    }
    if(!resolve(vm,helper,"db"))return 0;const int db=lua_gettop(vm);
    if(!module(vm,"db")||!lua_rawequal(vm,db,-1)||!raw_member(vm,db,"actor")||
       !stock_actor_wallet_condition::binding::exact_binding(vm,lua_gettop(vm),out->canonical))return 0;
    if(!resolve(vm,helper,"game_stats"))return 0;const int stats=lua_gettop(vm);
    if(!module(vm,"game_stats")||!lua_rawequal(vm,stats,-1)||!raw_member(vm,stats,"money_quest_update"))return 0;
    const int log_fn=lua_gettop(vm);const auto log=code(vm,log_fn,expected.stats_captures);
    if(!log||!(*log==expected.stats)||!environment(vm,log_fn,"game_stats"))return 0;
    // Stock game_stats only keeps diagnostic records; prove actual original
    // captures remain that table and the original diagnostic event constants.
    for(unsigned i=1;i<=expected.stats_captures;++i){const auto* up=lua_getupvalue(vm,log_fn,int(i));if(!up)return 0;
        const bool ok=(!std::strcmp(up,"stats")&&lua_istable(vm,-1))||(!std::strcmp(up,"actor_money_quest")&&lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==6)||
            (!std::strcmp(up,"actor_money_total")&&lua_type(vm,-1)==LUA_TNUMBER&&lua_tonumber(vm,-1)==7);
        lua_pop(vm,1);if(!ok)return 0;}
    if(lua_getupvalue(vm,log_fn,int(expected.stats_captures+1)))return 0;
    if(!resolve(vm,helper,"news_manager"))return 0;const int news=lua_gettop(vm);
    if(!module(vm,"news_manager")||!lua_rawequal(vm,news,-1)||!raw_member(vm,news,"relocate_money"))return 0;
    const int display=lua_gettop(vm);const auto ui=code(vm,display,0);
    if(!ui||!(*ui==expected.news)||!environment(vm,display,"news_manager"))return 0;
    out->ok=true;return 0;
}
}
inline const Rule* review(lua_State* vm,std::string_view callback,const CScriptGameObject* canonical)noexcept{
    try{
        const auto* rule=find(callback);
        if(!rule||!canonical||!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return nullptr;
        // A second reusable exact template check ties the literal amount,
        // direction and speaker ordering to the actually loaded wrapper.
        const auto actual=stock_script_shape::detail::actual(vm,callback);stock_script_shape::detail::Scratch scratch;
        const auto body=std::string("dialogs.relocate_money_")+(rule->payment?"from_actor(":"to_actor(")+
            (rule->reversed?"b,a,":"a,b,")+std::to_string(rule->amount)+")";
        if(!actual||actual->params!=2||!stock_script_shape::detail::matches(scratch.vm,*actual,body))return nullptr;
        const auto expected=detail::installed(*rule);if(!expected)return nullptr;
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Proof proof{rule,&*expected,canonical};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&proof.ok?rule:nullptr;
    }catch(...){return nullptr;}
}
}

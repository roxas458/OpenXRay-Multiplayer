#pragma once
#include "stock_actor_wallet_condition_rules.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "stock_alife_condition_native.hpp"
#include <utility>
namespace oxrmp::stock_actor_wallet_condition {
namespace detail {
namespace lua_source=ground_native::cop_supply;
using lua_source::Bytes;
inline constexpr const char* modules[]{"dialogs_jupiter","dialogs_zaton"};
struct Expected{Bytes body;std::optional<Bytes> delegate;};
inline std::optional<Expected> installed(const Rule& rule)noexcept{
    try{
        if(rule.file>=std::size(modules)||!xr_FS||!FS.path_exist("$game_scripts$")||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        // Both actual original modules already have exact private source
        // hash/length pins in the A-Life predicate reviewer. Reuse its
        // original mounted leaf proof without executing or copying scripts.
        const auto& source=stock_alife_condition::detail::inputs[rule.file+1];
        const auto body=stock_alife_condition::detail::mounted_slice(source,rule.begin,rule.end);
        if(!body)return {};
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        auto compile=[&](const std::string& slice)->std::optional<Bytes>{
            const auto code=std::string("return function(first_speaker,second_speaker)")+slice;
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_wallet_condition_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            return lua_source::code(scratch.vm,1,0);
        };
        const auto shape=compile(*body);if(!shape)return {};
        Expected result{*shape,{}};
        if(!rule.delegate.empty()){
            const auto* delegate=find(rule.delegate);
            if(!delegate||!delegate->delegate.empty()||delegate->file!=rule.file||
               !delegate->at_least||rule.at_least||delegate->threshold!=rule.threshold)return {};
            const auto original=stock_alife_condition::detail::mounted_slice(source,delegate->begin,delegate->end);
            if(!original)return {};
            result.delegate=compile(*original);if(!result.delegate)return {};
        }
        return result;
    }catch(...){return {};}
}
struct Read{const Rule* rule{};const Expected* expected{};const CScriptGameObject* canonical{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));
    if(!out||!out->rule||!out->expected||!out->canonical||!lua_checkstack(vm,96))return 0;
    using namespace lua_source;
    const auto& rule=*out->rule;const auto* module_name=modules[rule.file];
    const auto name=rule.callback.substr(std::strlen(module_name)+1);
    if(!module(vm,module_name))return 0;
    const int stock_module=lua_gettop(vm);lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,stock_module);
    int fn=lua_gettop(vm);const auto actual=code(vm,fn,0);
    if(!actual||!(*actual==out->expected->body)||!environment(vm,fn,module_name))return 0;
    if(out->expected->delegate){
        const auto delegate_name=rule.delegate.substr(std::strlen(module_name)+1);
        if(!resolve(vm,fn,delegate_name.data()))return 0;
        const int target=lua_gettop(vm);
        lua_pushlstring(vm,delegate_name.data(),delegate_name.size());lua_rawget(vm,stock_module);
        const auto checked=code(vm,target,0);
        if(!lua_rawequal(vm,target,-1)||!checked||!(*checked==*out->expected->delegate)||!environment(vm,target,module_name))return 0;
        fn=target;
    }
    // The original global actor alias must still name the genuine stock
    // canonical actor instance and its real registered C++ money method.
    // Replacing db, actor, method, metatable or binding denies the predicate.
    // We do NOT invoke Money or the Lua callback (nor create a lazy stock
    // Lua wrapper). Only the requesting participant's verified private
    // wallet is read by the native caller after this proof.
    if(!resolve(vm,fn,"db"))return 0;
    const int db=lua_gettop(vm);
    if(!module(vm,"db")||!lua_rawequal(vm,db,-1)||!raw_member(vm,db,"actor")||
       !binding::exact_binding(vm,lua_gettop(vm),out->canonical))return 0;
    out->ok=true;return 0;
}
}
template<class Read>std::optional<bool> review(lua_State* vm,std::string_view callback,const CScriptGameObject* canonical,Read&& read)noexcept{
    try{
        const auto* rule=find(callback);
        if(!rule||!canonical||!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
        const auto expected=detail::installed(*rule);if(!expected)return {};
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Read proof{rule,&*expected,canonical};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok)return {};
        return evaluate(*rule,std::forward<Read>(read));
    }catch(...){return {};}
}
}

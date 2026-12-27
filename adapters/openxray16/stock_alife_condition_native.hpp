#pragma once
#include "stock_alife_condition_rules.hpp"
#include "stock_alife_info_binding_native.hpp"
#include "cop_world_supply_script.hpp"
#include "ai_space.h"
#include <iterator>
#include <utility>

namespace oxrmp::stock_alife_condition {
namespace detail {
namespace lua_source=ground_native::cop_supply;
using lua_source::Pin;using lua_source::Bytes;
inline constexpr Pin inputs[]{
    {"dialogs.script",31661,UINT64_C(0xa88d984bff058820),{{0x6d,0x88,0xb4,0x15,0xb9,0x36,0xa0,0x4d,0xa9,0x56,0x73,0xa4,0x95,0x62,0xdb,0x77,0x66,0x70,0x31,0xe5}}},
    {"dialogs_jupiter.script",49095,UINT64_C(0x4ff6ffde257b67d3),{{0x96,0x65,0x2d,0x1a,0xf7,0xaf,0xe6,0x2a,0x96,0x46,0x4b,0x9d,0x28,0x7c,0x64,0x59,0x99,0x59,0x05,0xf9}}},
    {"dialogs_zaton.script",57501,UINT64_C(0xc4ac19bfd7408cc8),{{0x04,0xff,0x0e,0x31,0xd4,0x2e,0xa2,0xcd,0x20,0x86,0xbd,0x2b,0x23,0x04,0xc0,0x7e,0xd6,0x7b,0xae,0xf6}}},
    {"dialogs_pripyat.script",9056,UINT64_C(0x263e037699dbaaf0),{{0x1a,0xd0,0x4a,0x9b,0xd0,0x71,0x39,0x2b,0x26,0x39,0xb6,0x68,0x84,0xd9,0x4e,0x1b,0x1d,0xe3,0x11,0x18}}}
};
inline constexpr const char* modules[]{"dialogs","dialogs_jupiter","dialogs_zaton","dialogs_pripyat"};
inline constexpr unsigned getter_begin=4703,getter_end=4783;
struct Expected{Bytes helper,predicate;std::optional<Bytes> delegate;};
inline std::optional<std::string> mounted_slice(const Pin& pin,unsigned begin,unsigned end,unsigned bound=512){
    if(begin>=end||end>pin.length||bound>1024||end-begin>bound)return {};
    string_path file{};if(!FS.update_path(file,"$game_scripts$",pin.name,false))return {};
    const auto* desc=FS.GetFileDesc(file);if(!desc||desc->size_real!=pin.length||!desc->size_compressed)return {};
    struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.length||!in.p->pointer())return {};
    const auto* bytes=static_cast<const u8*>(in.p->pointer());std::uint64_t digest=UINT64_C(14695981039346656037);
    for(std::size_t i=0;i<pin.length;++i){digest^=bytes[i];digest*=UINT64_C(1099511628211);}
    if(digest!=pin.stamp||crypto::xr_sha1::calculate(bytes,static_cast<u32>(pin.length))!=pin.sha)return {};
    return std::string(reinterpret_cast<const char*>(bytes+begin),end-begin);
}
inline std::optional<Expected> installed(const Rule& rule)noexcept{
    try{
        if(rule.file>=std::size(inputs)||!xr_FS||!FS.path_exist("$game_scripts$")||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan))return {};
        // Compile only the original local leaf ranges, never run either
        // original callback or the original _g module initialization.
        const auto helper=mounted_slice(lua_source::inputs[3],getter_begin,getter_end);
        const auto predicate=mounted_slice(inputs[rule.file],rule.begin,rule.end,768);
        if(!helper||!predicate)return {};
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        auto compile=[&](const std::string& code,unsigned captures)->std::optional<Bytes>{
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_alife_condition_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            return lua_source::code(scratch.vm,1,captures);
        };
        const auto h=compile("local aa;return function(info_id)"+*helper,1);
        const auto p=compile("return function(first_speaker,second_speaker)"+*predicate,0);
        if(!h||!p)return {};
        Expected expected{*h,*p,{}};
        if(!rule.delegate.empty()){
            // The one original negating wrapper may reference ONLY its
            // independently pinned positive peer in the same stock module.
            // No general script delegation or recursive helper path.
            const auto* delegate=find(rule.delegate);
            if(!delegate||!delegate->delegate.empty()||delegate->file!=rule.file||
               delegate->logic!=Logic::scientists_ready||rule.logic!=Logic::scientists_unavailable||
               delegate->count!=rule.count||delegate->flags!=rule.flags)return {};
            const auto body=mounted_slice(inputs[delegate->file],delegate->begin,delegate->end);
            if(!body)return {};
            expected.delegate=compile("return function(first_speaker,second_speaker)"+*body,0);
            if(!expected.delegate)return {};
        }
        return expected;
    }catch(...){return {};}
}
struct Read{const Rule* rule{};const Expected* expected{};const CALifeSimulator* current{};bool ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));
    if(!out||!out->rule||!out->expected||!out->current||!lua_checkstack(vm,96))return 0;
    using namespace lua_source;
    const auto& rule=*out->rule;const auto* module_name=modules[rule.file];
    const auto name=rule.callback.substr(std::strlen(module_name)+1);
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    if(!module(vm,module_name))return 0;
    const int stock_module=lua_gettop(vm);
    lua_pushlstring(vm,name.data(),name.size());lua_rawget(vm,stock_module);
    int fn=lua_gettop(vm);const auto predicate=code(vm,fn,0);
    if(!predicate||!(*predicate==out->expected->predicate)||!environment(vm,fn,module_name))return 0;
    if(out->expected->delegate){
        // Original jup_b6_actor_can_not_start calls the positive predicate
        // by module name. Compare its entire loaded body and exact raw
        // module target before following its own verified A-Life helper.
        const auto delegate_name=rule.delegate.substr(std::strlen(module_name)+1);
        if(delegate_name!="jup_b6_actor_can_start"||!resolve(vm,fn,delegate_name.data()))return 0;
        const int target=lua_gettop(vm);
        lua_pushlstring(vm,delegate_name.data(),delegate_name.size());lua_rawget(vm,stock_module);
        const auto delegated=code(vm,target,0);
        if(!lua_rawequal(vm,target,-1)||!delegated||!(*delegated==*out->expected->delegate)||
           !environment(vm,target,module_name))return 0;
        fn=target;
    }
    if(!resolve(vm,fn,"has_alife_info"))return 0;
    const int helper=lua_gettop(vm);const auto actual=code(vm,helper,1);
    if(!actual||!(*actual==out->expected->helper)||!environment(vm,helper,nullptr)||
       !raw_member(vm,globals,"has_alife_info")||!lua_rawequal(vm,helper,-1))return 0;
    // The genuine helper captures local aa, assigned by stock start_game_callback.
    // Nil, another simulator, replaced method, or shadowed native instance
    // are not equivalent to the canonical actor-zero registry. Do not query
    // the other owner or call the stock helper, even if it would return false.
    lua_settop(vm,helper);const auto* up=lua_getupvalue(vm,helper,1);
    if(!up||std::strcmp(up,"aa")||!binding::exact_binding(vm,lua_gettop(vm),out->current)||
       lua_getupvalue(vm,helper,2))return 0;
    out->ok=true;return 0;
}
}
// Exact original closure and native canonical info helper proof. Separate
// typed story-object predicates reuse this, then independently prove each
// additional original helper and actual native life observation.
inline bool loaded(lua_State* vm,const Rule& rule)noexcept{
    try{
        if(!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm)||!g_ai_space||!ai().get_alife())return false;
        const auto* current=ai().get_alife();const auto expected=detail::installed(rule);if(!expected)return false;
        const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Read proof{&rule,&*expected,current};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
        return !rc&&proof.ok&&ai().get_alife()==current;
    }catch(...){return false;}
}
// Caller must supply the already verified canonical actor-zero InfoFlags.
// The binding proof only authorizes this exact finite pure Boolean read.
template<class Read> std::optional<bool> review(lua_State* vm,std::string_view callback,Read&& read)noexcept{
    try{
        const auto* rule=find(callback);
        if(!rule||!loaded(vm,*rule))return {};
        return evaluate(*rule,std::forward<Read>(read));
    }catch(...){return {};}
}
}

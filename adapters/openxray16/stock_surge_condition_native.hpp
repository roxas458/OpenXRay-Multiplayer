#pragma once
#include "cop_world_supply_script.hpp"
#include "original_surge_task_adapter_native.hpp"

// Original CoP dialogue predicates read the actual stock surge manager's
// Boolean fields. WFX, a replicated visual phase and the host's shelter
// status are not interchangeable with these script-owned fields.
namespace oxrmp::stock_surge_condition {
namespace detail {
namespace lua_source=ground_native::cop_supply;
namespace cop=original_surge_task::cop;
using lua_source::Bytes;
inline constexpr std::size_t getter_begin=21488,getter_end=21586;
struct Expected{Bytes getter,predicate;bool running{};};
inline std::optional<Expected> installed(bool running)noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_scripts$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
           !original_surge_task::cop_resource("$game_config$","misc\\surge_manager.ltx",cop::config))return {};
        string_path file{};if(!FS.update_path(file,"$game_scripts$","surge_manager.script",false))return {};
        const auto* desc=FS.GetFileDesc(file);
        if(!desc||desc->size_real!=cop::manager.size||!desc->size_compressed)return {};
        struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
        if(!in.p||in.p->length()!=cop::manager.size||!in.p->pointer())return {};
        const std::string_view source(static_cast<const char*>(in.p->pointer()),cop::manager.size);
        if(!cop::matches(cop::manager,source,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(source.data()),static_cast<u32>(source.size())))||
           getter_begin>=getter_end||getter_end>source.size())return {};
        // Compile only the exact pinned local getter body in an isolated
        // closure factory. Its body/constructor is NEVER executed.
        const std::string getter=std::string("local surge_manager; return function()\n")+
            std::string(source.substr(getter_begin,getter_end-getter_begin));
        const std::string predicate=std::string("return function(a,b) return surge_manager.get_surge_manager().")+
            (running?"started":"finished")+" == true end";
        struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
        if(!scratch.vm)return {};
        auto compile=[&](const std::string& code,unsigned captures)->std::optional<Bytes>{
            lua_settop(scratch.vm,0);
            if(luaL_loadbuffer(scratch.vm,code.data(),code.size(),"=oxrmp_surge_condition_shape")||lua_pcall(scratch.vm,0,1,0))return {};
            return lua_source::code(scratch.vm,1,captures);
        };
        const auto g=compile(getter,1),p=compile(predicate,0);
        return g&&p?std::optional<Expected>(Expected{*g,*p,running}):std::nullopt;
    }catch(...){return {};}
}
struct Read{const Expected* expected{};bool started{},finished{},ok{};};
inline int inspect(lua_State* vm){
    auto* out=static_cast<Read*>(lua_touserdata(vm,1));
    if(!out||!out->expected||!lua_checkstack(vm,96))return 0;
    const auto& expected=*out->expected;
    using namespace lua_source;
    if(!module(vm,"dialogs")||!raw_member(vm,lua_gettop(vm),expected.running?"is_surge_running":"is_surge_not_running"))return 0;
    const int fn=lua_gettop(vm);const auto predicate=code(vm,fn,0);
    if(!predicate||!(*predicate==expected.predicate)||!environment(vm,fn,"dialogs")||!resolve(vm,fn,"surge_manager"))return 0;
    const int resolved=lua_gettop(vm);
    if(!module(vm,"surge_manager")||!lua_rawequal(vm,resolved,-1)||!raw_member(vm,lua_gettop(vm),"get_surge_manager"))return 0;
    const int getter=lua_gettop(vm);const auto actual=code(vm,getter,1);
    if(!actual||!(*actual==expected.getter)||!environment(vm,getter,"surge_manager"))return 0;
    const auto* cls=klass(vm,"surge_manager","CSurgeManager");
    if(!cls||!resolve(vm,getter,"CSurgeManager")||lua_touserdata(vm,-1)!=cls)return 0;
    // The getter lazily constructs the manager when nil. Inspect the
    // existing captured instance only; never invoke a function/metamethod
    // or create a missing manager as a side effect of dialogue review.
    lua_settop(vm,getter);const auto* up=lua_getupvalue(vm,getter,1);
    if(!up||std::strcmp(up,"surge_manager")||!exact_instance(vm,lua_gettop(vm),cls,"CSurgeManager")||
       lua_getupvalue(vm,getter,2))return 0;
    lua_getfenv(vm,lua_gettop(vm));const int fields=lua_gettop(vm);
    if(!raw_member(vm,fields,"started")||!lua_isboolean(vm,-1))return 0;
    const bool started=lua_toboolean(vm,-1)!=0;lua_pop(vm,1);
    if(!raw_member(vm,fields,"finished")||!lua_isboolean(vm,-1))return 0;
    const bool finished=lua_toboolean(vm,-1)!=0;
    if(started==finished)return 0; // uninitialized/conflicting manager does not authorize either dialogue branch
    out->started=started;out->finished=finished;out->ok=true;return 0;
}
}
struct Result{std::string identity;bool passed{};};
inline std::optional<Result> review(lua_State* vm,std::string_view callback)noexcept{
    try{
        const bool running=callback=="dialogs.is_surge_running";
        if(!running&&callback!="dialogs.is_surge_not_running")return {};
        if(!vm||!GEnv.ScriptEngine||vm!=GEnv.ScriptEngine->lua()||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
        const auto expected=detail::installed(running);if(!expected)return {};
        const int top=lua_gettop(vm);const bool gc_running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
        lua_gc(vm,LUA_GCSTOP,0);detail::Read proof{&*expected};const auto rc=lua_cpcall(vm,detail::inspect,&proof);
        lua_settop(vm,top);if(gc_running)lua_gc(vm,LUA_GCRESTART,0);
        if(rc||!proof.ok)return {};
        return Result{std::string(running?"stock_surge_running:":"stock_surge_finished:")+
            (proof.started?"1":"0")+(proof.finished?"1":"0"),running?proof.started:proof.finished};
    }catch(...){return {};}
}
}

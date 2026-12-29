#pragma once
#include "stock_raid_rules.hpp"
#include "stock_task_completion_predicates_native.hpp"
namespace oxrmp::stock_raid {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
namespace detail {
namespace a=stock_alife_condition;
namespace orig=ground_native::cop_supply;
struct Probe{const Rule* rule;const a::detail::Expected* shape;bool ok{};};
inline int inspect(lua_State* vm){
    auto* p=static_cast<Probe*>(lua_touserdata(vm,1));
    if(!p||!p->rule||!p->shape||!lua_checkstack(vm,128)||!orig::module(vm,"dialogs_zaton"))return 0;
    const auto field=p->rule->callback.substr(sizeof("dialogs_zaton.")-1);
    if(!orig::raw_member(vm,lua_gettop(vm),field.data()))return 0;
    const int fn=lua_gettop(vm);const auto bytes=orig::code(vm,fn,0);
    if(!bytes||!(*bytes==p->shape->predicate)||!orig::environment(vm,fn,"dialogs_zaton")||!orig::resolve(vm,fn,"xr_conditions"))return 0;
    const int resolved=lua_gettop(vm);
    // read() below proves the loaded squad_exist on this same table,
    // the original story registry helper and the canonical simulator.
    p->ok=orig::module(vm,"xr_conditions")&&lua_rawequal(vm,resolved,-1);
    return 0;
}
}
inline std::optional<unsigned> squad_identity(lua_State* vm,const Rule& rule){
    namespace a=stock_alife_condition;namespace p=stock_task_completion_predicates;
    if(!g_actor||g_actor->ID()!=0||!g_pGameLevel||!Level().name().c_str()||std::string_view(Level().name().c_str())!="zaton"||
       !GEnv.ScriptEngine||!vm||GEnv.ScriptEngine->lua()!=vm||GEnv.ScriptEngine->current_thread()||lua_gethook(vm))return {};
    const a::Rule leaf{rule.callback,2,rule.begin,rule.end,0,a::Logic::both,{}};
    // For the compound leaf also prove its captured has_alife_info binding.
    if(rule.absent&&!a::loaded(vm,leaf))return {};
    const auto shape=a::detail::installed(leaf);if(!shape)return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    detail::Probe probe{&rule,&*shape};lua_gc(vm,LUA_GCSTOP,0);const int rc=lua_cpcall(vm,detail::inspect,&probe);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);if(rc||!probe.ok)return {};
    unsigned id=0;
    const auto found=p::read_observed({"squad_exist",true,stock_task_completion::Condition::squad_exist,squad},&id);
    if(!found||*found!=(id!=0))return {};
    return id; // 0 is *proved* absence; unknown is nullopt.
}
#endif
}

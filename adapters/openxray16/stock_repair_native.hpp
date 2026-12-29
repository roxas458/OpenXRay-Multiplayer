#pragma once
#include "oxrmp/native_repair.hpp"
#include "stock_alife_condition_native.hpp"
#include "stock_actor_wallet_binding_native.hpp"
#include "stock_registered_contact_native.hpp"
#include "cop_box_script.hpp"
#include "xrServerEntities/script_ini_file.h"

namespace oxrmp::stock_repair_native {
namespace src=ground_native::cop_supply;
using Provider=native_repair::Provider;
struct Mechanic{const char* section;Provider provider;unsigned bytes;std::uint64_t digest;};
inline constexpr Mechanic mechanics[]{
    {"zat_a2_stalker_mechanic",Provider::cardan,168,UINT64_C(0x49c4d9229a6b173a)},
    {"jup_b19_freedom_yar",Provider::yar,44,UINT64_C(0xbec5a6394d4d635a)},
    {"pri_a22_army_signaller",Provider::signaller,44,UINT64_C(0xbec5a6394d4d635a)}
};
inline const Mechanic* mechanic_at(std::string_view level,std::string_view section){
    for(const auto& row:mechanics)if(section==row.section){
        if(row.provider==Provider::cardan)return level=="zaton"?&row:nullptr;
        if(row.provider==Provider::yar)return (level=="jupiter"||level=="pripyat")?&row:nullptr;
        if(row.provider==Provider::signaller)return level=="pripyat"?&row:nullptr;
    }
    return nullptr;
}
inline constexpr src::Pin script{"inventory_upgrades.script",8308,UINT64_C(0x284da699ab49053f),
    {{0xd4,0x66,0x6e,0xb5,0x90,0xfc,0x7a,0xc9,0x3f,0x51,0x12,0x21,0xd7,0x8b,0xe4,0xde,0x7b,0x39,0x65,0x74}}};
inline constexpr src::Pin effect{"xr_effects.script",92841,UINT64_C(0x67fd981c414a29b0),
    {{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}}};
inline constexpr original_surge_task::cop::NamedPin config{R"(misc\stalkers_upgrade_info.ltx)",{182969,
    {{0x11,0x6d,0xb7,0x4a,0x4b,0x71,0x5e,0xa7,0x29,0x88,0xa3,0xb1,0xf2,0x05,0x29,0xf9,0x70,0xf0,0x52,0x19}},UINT64_C(0xdfcd42912efc4c33)}};
inline constexpr const char* flags[]{"zat_a23_actor_has_access_card_to_testing_workshop","zat_b3_tech_discount_2","zat_b3_tech_discount_1"};
struct Expected{std::array<src::Bytes,6> code;};
inline std::optional<Expected> installed(){
    using stock_alife_condition::detail::mounted_slice;
    if(!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!original_surge_task::cop_resource("$game_config$",config.name,config.pin)||
       !mounted_slice(ground_native::cop_box::inputs[1],0,1)||!mounted_slice(effect,80104,80185))return {};
    struct Range{unsigned start,end,count;const char* prefix;};
    constexpr Range ranges[]{
        {6318,6530,1,"local cur_price_percent;return function(item_name,item_condition)"},
        {6625,6828,1,"local how_much_repair;return function(item_name,item_condition,mechanic)"},
        {7491,7641,2,"local mechanic_name,how_much_repair;return function(item_name,item_condition)"},
        {7693,7922,2,"local mechanic_name,param_ini;return function(item_name,mechanic)"},
        {7952,8242,2,"local mechanic_name,param_ini;return function()"},
        {8274,8306,1,"local cur_price_percent;return function(perc)"}
    };
    struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}} scratch;
    if(!scratch.vm)return {};Expected out{};
    for(unsigned n=0;n<std::size(ranges);++n){
        const auto& range=ranges[n];const auto body=mounted_slice(script,range.start,range.end);if(!body)return {};
        lua_settop(scratch.vm,0);const auto wrapper=std::string(range.prefix)+*body;
        if(luaL_loadbuffer(scratch.vm,wrapper.data(),wrapper.size(),"=oxrmp_repair_shape")||lua_pcall(scratch.vm,0,1,0))return {};
        const auto code=src::code(scratch.vm,1,range.count);if(!code)return {};out.code[n]=*code;
    }
    return out;
}
inline int capture(lua_State* vm,int fn,const char* key,unsigned count){
    for(unsigned n=1;n<=count;++n){
        const auto* name=lua_getupvalue(vm,fn,int(n));if(!name)return 0;
        if(!std::strcmp(name,key))return lua_gettop(vm);lua_pop(vm,1);
    }
    return 0;
}
inline bool expected_condlist(lua_State* vm,int at,const Mechanic& which){
    if(lua_type(vm,at)!=LUA_TUSERDATA||lua_objlen(vm,at)!=sizeof(luabind::detail::object_rep))return false;
    const auto* rep=luabind::detail::get_instance(vm,at);
    auto* cfg=rep?static_cast<CScriptIniFile*>(rep->get_instance(luabind::detail::registered_class<CScriptIniFile>::id).first):nullptr;
    const auto mechanic=which.section;
    if(!cfg||!cfg->line_exist(mechanic,"discount_condlist")||cfg->line_exist(mechanic,"he_upgrade_nothing"))return false;
    const char* text=cfg->r_string(mechanic,"discount_condlist");if(!text||std::strlen(text)>512)return false;
    std::uint64_t digest=UINT64_C(14695981039346656037);unsigned n=0;
    for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text);*p;++p)if(*p!=' '&&*p!='\t'&&*p!='\r'&&*p!='\n'){
        digest^=*p;digest*=UINT64_C(1099511628211);++n;
    }
    return n==which.bytes&&digest==which.digest;
}
struct Query{const Expected* expected{};const CScriptGameObject* canonical{};const Mechanic* mechanic{};std::optional<double> percent;};
inline int inspect(lua_State* vm){
    auto* q=static_cast<Query*>(lua_touserdata(vm,1));if(!q||!q->expected||!q->canonical||!q->mechanic||!lua_checkstack(vm,180)||!src::module(vm,"inventory_upgrades"))return 0;
    const int module=lua_gettop(vm);int fn[6]{};
    constexpr const char* names[]{"","can_repair_item","effect_repair_item","can_upgrade_item","setup_discounts","mech_discount"};
    constexpr unsigned counts[]{1,1,2,2,2,1};
    for(unsigned n=1;n<6;++n){
        if(!src::raw_member(vm,module,names[n]))return 0;fn[n]=lua_gettop(vm);
        const auto body=src::code(vm,fn[n],counts[n]);
        if(!body||!(*body==q->expected->code[n])||!src::environment(vm,fn[n],"inventory_upgrades"))return 0;
    }
    fn[0]=capture(vm,fn[1],"how_much_repair",1);const int payment=capture(vm,fn[2],"how_much_repair",2);
    if(!fn[0]||!payment||!lua_rawequal(vm,fn[0],payment))return 0;
    const auto price=src::code(vm,fn[0],1);
    if(!price||!(*price==q->expected->code[0])||!src::environment(vm,fn[0],"inventory_upgrades"))return 0;
    const int percent=capture(vm,fn[0],"cur_price_percent",1),write_percent=capture(vm,fn[5],"cur_price_percent",1);
    const int config=capture(vm,fn[3],"param_ini",2),discount_config=capture(vm,fn[4],"param_ini",2);
    const int mech=capture(vm,fn[2],"mechanic_name",2),setup_mech=capture(vm,fn[4],"mechanic_name",2),select_mech=capture(vm,fn[3],"mechanic_name",2);
    if(!percent||!write_percent||lua_type(vm,percent)!=LUA_TNUMBER||!lua_rawequal(vm,percent,write_percent)||
       !config||!discount_config||!lua_rawequal(vm,config,discount_config)||!expected_condlist(vm,config,*q->mechanic)||
       !mech||!setup_mech||!select_mech||lua_type(vm,mech)!=LUA_TSTRING||!lua_rawequal(vm,mech,setup_mech)||!lua_rawequal(vm,mech,select_mech))return 0;
    // Do NOT execute the live Lua repair functions: their db.actor is the
    // canonical actor zero. Confirm it is the real original actor, then
    // apply the two exact original economic effects to the guest privately.
    if(!src::resolve(vm,fn[2],"db"))return 0;const int db=lua_gettop(vm);
    if(!src::module(vm,"db")||!lua_rawequal(vm,db,-1)||!src::raw_member(vm,db,"actor")||
       !stock_actor_wallet_condition::binding::exact_binding(vm,lua_gettop(vm),q->canonical))return 0;
    q->percent=double(lua_tonumber(vm,percent));return 0;
}
inline std::optional<double> current_discount(CActor& story,const Mechanic& which){
    if(&story!=g_actor||!story.g_Alive()||!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return {};
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return {};
    const auto expected=installed();if(!expected)return {};
    const auto* canonical=story.OXRMP_ExistingLuaGameObject();if(!canonical)return {};
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);Query q{&*expected,canonical,&which};const auto rc=lua_cpcall(vm,inspect,&q);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(rc||!q.percent||!std::isfinite(*q.percent))return {};
    if(native_repair::story_provider(which.provider))
        return native_repair::story_discount(which.provider,story.HasInfo("pri_a25_free_repair"),*q.percent);
    if(which.provider!=Provider::cardan)return {};
    unsigned mask=0;for(unsigned n=0;n<3;++n)if(story.HasInfo(flags[n]))mask|=1u<<n;
    return native_repair::discount(mask,*q.percent);
}
struct Contact{
    const CGameObject* object{};const CSE_Abstract* entity{};std::uint64_t identity{};u16 id{};u32 spawned{};Provider provider{};double discount{};
    bool operator==(const Contact& b)const noexcept{return object==b.object&&entity==b.entity&&identity==b.identity&&id==b.id&&spawned==b.spawned&&provider==b.provider&&discount==b.discount;}
};
struct Offer{Contact contact;native_repair::Quote quote;
    bool operator==(const Offer& b)const noexcept{return contact==b.contact&&quote==b.quote;}
};
}

#pragma once
#include "stock_task_reward_source.hpp"
#include "stock_story_zone_native.hpp"
// Original effects are only verified here. The unchanged native task
// manager and loaded task_objects CGeneralTask invoke the actual callbacks.
namespace oxrmp::stock_task_shared_effect {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace source=stock_dynamic_reward::source;
namespace detail=stock_story_zone::detail;
inline bool callbacks(const std::vector<source::Effect>& done,const std::vector<source::Effect>& world){
    using P=original_surge_task::cop::Pin;
    const P effects_pin{92841,{{0xac,0x7e,0x43,0xd9,0xd2,0x90,0xe4,0xcd,0x3c,0x7a,0xf1,0x31,0xeb,0x66,0xb0,0xf8,0xf9,0xa9,0xaa,0x63}},UINT64_C(0x67fd981c414a29b0)};
    const P relations_pin{10777,{{0x7f,0x2f,0x91,0xc5,0xeb,0xb8,0x56,0x94,0xe3,0x41,0x59,0x7a,0x8f,0x85,0x82,0xa8,0xd9,0xe3,0xb3,0xc6}},UINT64_C(0x790b0601e4524dff)};
    const P treasure_pin{9216,{{0xc3,0x33,0x0d,0x34,0xf6,0xfc,0x9e,0x4d,0x15,0xb1,0x07,0xc8,0xba,0x00,0xd4,0x36,0xaa,0xe8,0x4d,0x4c}},UINT64_C(0xbe6768282aacf28d)};
    using original_surge_task::cop_resource;using managed_shelter_native::cop_cover_callback;
    if(!cop_resource("$game_scripts$","xr_effects.script",effects_pin)||
       !cop_cover_callback("xr_logic","pick_section_from_condlist","xr_logic.script",567,678))return false;
    const auto current=[&](const source::Effect& effect){
        if(effect.flag)return true;
        if(effect.name=="inc_faction_goodwill_to_actor"||effect.name=="dec_faction_goodwill_to_actor"){
            const bool increase=effect.name=="inc_faction_goodwill_to_actor";
            return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",increase?1737:1747,increase?1745:1755)&&
            cop_resource("$game_scripts$","game_relations.script",relations_pin)&&cop_cover_callback("game_relations","change_factions_community_num","game_relations.script",38,44);
        }
        if(effect.name=="inc_counter")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",780,789);
        if(effect.name=="give_treasure")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",1784,1791)&&
            cop_resource("$game_scripts$","treasure_manager.script",treasure_pin);
        if(effect.name=="set_squad_goodwill")return cop_cover_callback("xr_effects",effect.name.c_str(),"xr_effects.script",1725,1729)&&
            cop_resource("$game_scripts$","game_relations.script",relations_pin)&&cop_cover_callback("game_relations","set_squad_goodwill","game_relations.script",108,124);
        return false;
    };
    return std::all_of(done.begin(),done.end(),current)&&std::all_of(world.begin(),world.end(),current);
}
inline bool exact_shape(lua_State* vm,int row,const std::vector<source::Effect>& expected){
    const auto top=lua_gettop(vm);bool ok=false;
    const auto check=[&]{
        if(!detail::raw(vm,row,"infop_set")||!detail::plain(vm,lua_gettop(vm),unsigned(expected.size())))return false;
        const int list=lua_gettop(vm);
        for(unsigned n=0;n<expected.size();++n){
            const auto& e=expected[n];lua_rawgeti(vm,list,int(n+1));const int at=lua_gettop(vm);
            if(e.flag){
                if(!detail::plain(vm,at,2)||!detail::field(vm,at,"name",e.name)||!detail::raw(vm,at,"required")||
                   !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1))return false;
            }else{
                if(!detail::plain(vm,at,3)||!detail::field(vm,at,"func",e.name)||!detail::raw(vm,at,"expected")||
                   !lua_isboolean(vm,-1)||!lua_toboolean(vm,-1)||!detail::raw(vm,at,"params")||
                   !detail::plain(vm,lua_gettop(vm),unsigned(e.params.size())))return false;
                const int args=lua_gettop(vm);
                for(unsigned j=0;j<e.params.size();++j){
                    lua_rawgeti(vm,args,int(j+1));const auto numeric=source::number(e.params[j]);
                    if(numeric?(lua_type(vm,-1)!=LUA_TNUMBER||lua_tonumber(vm,-1)!=*numeric):!detail::text(vm,-1,e.params[j]))return false;
                    lua_pop(vm,1);
                }
            }
            lua_settop(vm,list);
        }
        return true;
    };
    ok=check();lua_settop(vm,top);return ok;
}
#endif
}

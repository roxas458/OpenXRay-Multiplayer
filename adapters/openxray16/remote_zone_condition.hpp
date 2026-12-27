#pragma once
#include "managed_zone_damage.hpp"
#include "oxrmp/personal_profile.hpp"

namespace oxrmp::remote_zone_condition {
using Kind=managed_zone_damage::Kind;
// Actual native no-wound receiver permits only these specific personal
// condition words to change. Its stock calculation independently proves
// each delta; this value check protects the complete private Handoff.
inline bool durable(const personal::State& state)noexcept{
    return state.health&&state.health<=1000&&state.wounds&&managed_wound::valid(*state.wounds)&&state.metabolism&&
        managed_metabolism::valid(*state.metabolism)&&state.psy_health_bits&&managed_metabolism::valid_psy(*state.psy_health_bits)&&
        state.survival&&managed_survival::valid(*state.survival)&&!state.survival->anabiotic&&
        !state.outfit&&!state.native_worn; // exact active Echo slot is unchanged by stock condition effects
}
inline bool settled(const personal::State& before,const personal::State& after,Kind kind){
    if(!durable(before)||!durable(after)||kind<Kind::burn||kind>Kind::strike)return false;
    auto expected=before;
    if(kind==Kind::radiation){
        if(after.metabolism->radiation_bits<before.metabolism->radiation_bits)return false;
        expected.metabolism->radiation_bits=after.metabolism->radiation_bits;
    }else{
        if(after.health>before.health||after.metabolism->power_bits>before.metabolism->power_bits)return false;
        expected.health=after.health;expected.metabolism->power_bits=after.metabolism->power_bits;
        if(kind==Kind::telepatic){
            if(*after.psy_health_bits>*before.psy_health_bits)return false;
            expected.psy_health_bits=after.psy_health_bits;
        }
    }
    return after==expected; // no changed ruck/slot/items, wound, flag, money or unrelated physiology
}
}

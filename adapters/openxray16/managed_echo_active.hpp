#pragma once
#include "managed_pm_reload.hpp"
#include "managed_echo_recipe.hpp"
namespace oxrmp::managed_supply::echo_active {
using reload::Status;using reload::Outcome;
// One actual already-owned Echo. The bounded private lane uses the real
// separate stock detector slot only while the main weapon is holstered.
inline std::optional<personal::State> project(const personal::State& before,bool equip){
    if(!pending_inventory::managed_state(before)||before.hand)return {};
    const personal::Item* echo=nullptr;
    for(const auto& item:before.items)if(item.kind==personal::Kind::echo){if(echo)return {};echo=&item;}
    if(!echo||!echo_recipe::item(*echo)||(equip?bool(before.detector):before.detector!=echo->id))return {};
    auto after=before;after.detector=equip?echo->id:0;
    return pending_inventory::managed_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
}

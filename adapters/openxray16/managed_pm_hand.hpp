#pragma once
#include "managed_pm_reload.hpp"
namespace oxrmp::managed_supply::hand {
using reload::Status;using reload::Outcome;
// One actual owned PM only. Equipping/holstering changes exactly the hand
// field; no gear is created and neither ammo, wear nor currency changes.
inline std::optional<personal::State> project(const personal::State& before,bool equip){
    if(!pending_inventory::managed_state(before))return {};
    const personal::Item* pm=nullptr;
    for(const auto& row:before.items)if(row.kind==personal::Kind::pm){if(pm)return {};pm=&row;}
    if(!pm||!pm_recipe::item(*pm)||(equip?bool(before.hand):before.hand!=pm->id))return {};
    auto after=before;after.hand=equip?pm->id:0;
    return pending_inventory::managed_state(after)?std::optional<personal::State>(std::move(after)):std::nullopt;
}
}

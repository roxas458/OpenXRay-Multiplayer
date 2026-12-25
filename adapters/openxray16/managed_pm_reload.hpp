#pragma once
#include "pending_inventory_activation.hpp"
#include "managed_pm_recipe.hpp"

namespace oxrmp::managed_supply::reload {
// Value-only conservation oracle for one already-owned real PM and FMJ box.
// This is neither an action permission nor a source of native ammunition.
struct Plan {
    personal::State before,after;
    personal::Item pm_before,pm_after,ammo_before;
    std::optional<personal::Item> ammo_after;
    std::uint8_t moved{};
};
enum class Status {denied,applied,recovery};
struct Outcome {Status status=Status::denied;std::optional<personal::State> state;};
inline std::optional<Plan> project(const personal::State& before){
    if(!pending_inventory::managed_state(before)||before.hand)return {};
    const personal::Item* pm=nullptr;const personal::Item* ammo=nullptr;
    for(const auto& row:before.items){
        if(row.kind==personal::Kind::pm){if(pm)return {};pm=&row;}
        else if(row.kind==personal::Kind::ammo9x18){if(ammo)return {};ammo=&row;}
    }
    if(!pm||!ammo||!pm_recipe::item(*pm)||pm->rounds>=pm_recipe::magazine_size||!ammo->count)return {};
    const auto n=std::min<unsigned>(pm_recipe::magazine_size-pm->rounds,ammo->count);
    if(!n)return {};
    Plan plan{before,before,*pm,*pm,*ammo,*ammo,static_cast<std::uint8_t>(n)};
    plan.pm_after.rounds=static_cast<std::uint8_t>(pm->rounds+n);
    plan.ammo_after->count=static_cast<std::uint16_t>(ammo->count-n);
    if(!plan.ammo_after->count)plan.ammo_after.reset();
    for(auto at=plan.after.items.begin();at!=plan.after.items.end();){
        if(at->id==pm->id)*at=plan.pm_after;
        if(at->id==ammo->id){if(plan.ammo_after)*at=*plan.ammo_after;else {at=plan.after.items.erase(at);continue;}}
        ++at;
    }
    if(!pending_inventory::managed_state(plan.after)||
       unsigned(plan.pm_before.rounds)+plan.ammo_before.count!=unsigned(plan.pm_after.rounds)+(plan.ammo_after?plan.ammo_after->count:0))return {};
    return plan;
}
}

#pragma once
#include "managed_pm_reload.hpp"
namespace oxrmp::managed_supply::hand {
using reload::Status;using reload::Outcome;
// One actual owned PM only. Equipping/holstering changes exactly the hand
// field; no gear is created and neither ammo, wear nor currency changes.
inline std::optional<personal::State> project(const personal::State& before,bool equip){
    if(!pending_inventory::managed_state(before))return {};
    const personal::Item* pm=nullptr;
    for(const auto& row:before.items)if(personal::weapon_kind(row.kind)&&(equip?!pm:row.id==before.hand))pm=&row;
    if(!pm||!pm_recipe::item(*pm)||(equip?bool(before.hand):before.hand!=pm->id))return {};
    auto after=before;after.hand=equip?pm->id:0;
    return pending_inventory::managed_state(after)?std::optional<personal::State>(std::move(after)):std::nullopt;
}
// Deterministic next real carried sidearm. This is a targetless action;
// stable private logical IDs never escape the owner as native object IDs.
inline std::optional<personal::State> project_cycle(const personal::State& before){
    if(!pending_inventory::managed_state(before)||!before.hand||before.detector)return {};
    const personal::Item* first=nullptr;const personal::Item* next=nullptr;bool held=false;
    unsigned n=0;
    for(const auto& row:before.items)if(personal::weapon_kind(row.kind)){
        if(!pm_recipe::item(row))return {};if(!first)first=&row;++n;
        if(row.id==before.hand)held=true;else if(held&&!next)next=&row;
    }
    if(n<2||!held||!first)return {};
    auto after=before;after.hand=(next?next:first)->id;
    return after.hand!=before.hand&&pending_inventory::managed_state(after)?std::optional<personal::State>{after}:std::nullopt;
}
// One targetless next authored stock mode on the exact held row. This is
// NOT a shot, magazine transfer, timer, queue start or new weapon. Only the
// native transaction may commit this projected mutable field.
inline std::optional<personal::State> project_mode(const personal::State& before,bool forward=true){
    if(!pending_inventory::managed_state(before)||!before.hand||before.detector||before.native_worn)return {};
    auto after=before;
    auto row=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.id==before.hand;});
    if(row==after.items.end()||!pm_recipe::item(*row)||!row->native_weapon)return {};
    const auto next=native_weapon::next_private_mode(*row->native_weapon,forward);if(!next)return {};
    row->native_weapon->fire_mode=*next;
    return pending_inventory::managed_state(after)?std::optional<personal::State>(std::move(after)):std::nullopt;
}
// A known native armor descriptor and the independent actual PM slot may
// coexist. This permits exactly idle hand/holster, not reload, fire, detector
// activation or replacement of any previously owned item.
inline std::optional<personal::State> project_worn(const personal::State& before,bool equip){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||before.detector)return {};
    auto passive=before;passive.outfit=0;passive.native_worn.reset();passive.belt=0;
    const auto hand=project(passive,equip);if(!hand)return {};
    auto after=before;after.hand=hand->hand;
    return pending_inventory::managed_worn_checkpoint_state(after)?std::optional<personal::State>{after}:std::nullopt;
}
// Checkpoint restoration is NOT the targetless gameplay equip action. The
// actual prior outfit/physiology/belt/inventory proof must equal the exact
// immutable saved member except for its deliberately passive hand. Select
// that saved logical weapon, not whichever owned row happens to sort first.
inline std::optional<personal::State> project_worn_restore(const personal::State& before,const personal::State& saved){
    if(!pending_inventory::managed_worn_checkpoint_state(before)||!pending_inventory::managed_worn_checkpoint_state(saved)||
       before.hand||!saved.hand||before.detector||saved.detector)return {};
    auto passive=saved;passive.hand=0;
    if(!(before==passive))return {};
    const auto row=std::find_if(before.items.begin(),before.items.end(),[&](const auto& item){return item.id==saved.hand;});
    if(row==before.items.end()||!personal::weapon_kind(row->kind)||!pm_recipe::item(*row))return {};
    auto restored=before;restored.hand=row->id;
    return restored==saved?std::optional<personal::State>{std::move(restored)}:std::nullopt;
}
}

#pragma once
#include "pending_inventory_activation.hpp"
#include "managed_pm_recipe.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <mutex>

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
// A synchronous owner-frame refill still needs a durable fault boundary.
// A mismatched/uncertain native result blocks all shared writes and actions
// until actual world replacement, not simply until a second request.
class Journal final {
    enum class Phase {idle,active,fault};
    mutable std::mutex mutex_;Phase phase_=Phase::idle;lifetime::Mark owner_,role_;
public:
    bool begin(lifetime::Mark owner)noexcept{return begin(owner,owner);}
    // The mirror source may have a separate exact synchronous transaction
    // mark. Keep its actual native role distinct for retirement witnessing.
    bool begin(lifetime::Mark owner,lifetime::Mark role)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle||!owner.alive()||!role.alive())return false;owner_=owner;role_=role;phase_=Phase::active;return true;}catch(...){return false;}
    }
    std::optional<bool> retirement_activity(lifetime::Mark role)const noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_==Phase::idle)return false;
            if(phase_==Phase::active&&role_.same(role)&&owner_.alive())return true;
            return {};}catch(...){return {};}
    }
    bool owns(const lifetime::Mark& owner)const noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);return phase_==Phase::active&&owner_.same(owner);}catch(...){return false;}
    }
    bool finish(const lifetime::Mark& owner)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::active||!owner_.same(owner))return false;owner_={};role_={};phase_=Phase::idle;return true;}catch(...){return false;}
    }
    // Trusted current-owner final local verification may fail AFTER finish
    // released the synchronous journal. Preserve the fault across idle too;
    // Runtime checks exact custody and scope before invoking this method.
    // A stale/dead or different owner cannot affect a pending/new owner.
    bool fault_after(lifetime::Mark owner)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(!owner.alive()||(phase_!=Phase::idle&&!owner_.same(owner)))return false;
            if(phase_==Phase::idle)role_=owner;owner_=owner;phase_=Phase::fault;return true;
        }catch(...){return false;}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(mutex_);return phase_!=Phase::idle;}catch(...){return true;}}
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(mutex_);owner_={};role_={};phase_=Phase::idle;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}

inline std::optional<Plan> project(const personal::State& before){
    if(!pending_inventory::managed_state(before))return {};
    const personal::Item* pm=nullptr;const personal::Item* ammo=nullptr;
    for(const auto& row:before.items){
        if(personal::weapon_kind(row.kind)&&(!before.hand?!pm:row.id==before.hand)){pm=&row;}
    }
    if(!pm||!pm_recipe::item(*pm))return {};
    for(const auto& row:before.items)if(personal::ammo_kind(row.kind)&&personal::ammo_type(row)==pm_recipe::loaded_ammo(*pm)){
        if(ammo)return {};ammo=&row;}
    if(!ammo||pm->rounds>=pm_recipe::capacity_for(*pm)||!ammo->count)return {};
    const auto n=std::min<unsigned>(pm_recipe::capacity_for(*pm)-pm->rounds,ammo->count);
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

#pragma once
#include "remote_native_owner_group.hpp"

// Explicit pre-admission plan for the actual private stock ruck. A new
// invitation can trial the existing standard stock kit ONLY when the
// protected campaign namespace was independently proved entirely pristine.
// This is an excluded native allocation, not Store::join, an enrollment,
// durability receipt, or permission to expose the bag to gameplay.
namespace oxrmp::remote_prepared_ruck {
struct Plan{
    personal::Binding member;
    remote_native_owner_startup::Origin origin;
    std::uint32_t expected_revision{};
    personal::State state;
    bool returning()const noexcept{return origin==remote_native_owner_startup::Origin::returning_checkpoint;}
};
inline std::optional<Plan> plan(const personal::Binding& member,const remote_native_owner_startup::Custody& custody){
    using remote_native_owner_startup::Origin;
    if(custody.origin==Origin::pristine_first||custody.origin==Origin::supplemental_trial){
        if(custody.restored)return {};
        auto trial=personal::managed_armed_starter(); // actual standard kit, not a new persistent profile
        if(!pending_inventory::managed_state(trial))return {};
        return Plan{member,custody.origin,0,std::move(trial)};
    }
    if(custody.origin!=Origin::returning_checkpoint||!custody.restored||
       !pending_inventory::same(custody.restored->key,member)||!custody.restored->expected_revision||
       !pending_inventory::managed_checkpoint_state(custody.restored->state))return {};
    return Plan{member,custody.origin,custody.restored->expected_revision,custody.restored->state};
}
// Wound, clock, psyche and script-survival fields must be restored by the
// genuine active solver/controller owner, after CActor::LoadCondition.
// They are retained intact in Plan::state; never overwritten on disk by a
// pre-body inventory-only read or treated as a known freshly cleared state.
inline personal::State inventory_only(const Plan& plan){
    auto stock=plan.state;
    // V9 skin/slot witness is retained in Plan and reproduced only on
    // the actual active body. Never install a held PM on the departing rig.
    if(stock.native_worn){stock.outfit=0;stock.hand=0;stock.native_worn.reset();}
    stock.wounds.reset();stock.metabolism.reset();stock.psy_health_bits.reset();stock.survival.reset();stock.belt=0;stock.medusa_clock.reset();
    return stock;
}
}

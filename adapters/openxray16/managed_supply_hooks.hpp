#pragma once
#include "managed_supply_checkpoint.hpp"
#include "managed_supply_debit.hpp"
#include "managed_world_drop.hpp"
#include "oxrmp/observer_control.hpp"
#include "guest_story_scope.hpp"
namespace oxrmp::pending_inventory {
using ManagedView=std::function<std::optional<personal::State>(const guest_story::Scope*)>;
bool bind_managed_view(lifetime::Mark,const guest_story::Scope&,ManagedView) noexcept;
using DebitPlan=managed_supply::debit::Plan;
using DebitRead=std::function<std::optional<DebitPlan>(const guest_story::Scope&,const personal::State&,personal::Kind,std::uint16_t)>;
using DebitApply=std::function<bool(const guest_story::Scope&,const DebitPlan&)>;
// Only a matched native owner may install this alongside the same actual
// custody view. A plan is read-only. Commit is private to the typed stock
// effect window, after the separately proved original consuming action.
bool bind_managed_debit(lifetime::Mark,DebitRead,DebitApply) noexcept;
std::optional<DebitPlan> managed_debit_plan(const guest_story::Scope&,const personal::State&,personal::Kind,std::uint16_t) noexcept;
bool managed_debit_commit(const guest_story::Scope&,const DebitPlan&) noexcept;
using WorldPromotion=managed_supply::world_drop::Promotion;
using WorldBegin=std::function<std::optional<WorldPromotion>(const guest_story::Scope&,const personal::State&)>;
using WorldPoll=std::function<managed_supply::world_drop::Status(const guest_story::Scope&,const managed_supply::world_drop::Key&)>;
bool bind_managed_world_drop(lifetime::Mark,WorldBegin,WorldPoll) noexcept;
// Only the managed typed host action owner calls these with an exact current
// role/body ACK. Begin consumes at most one known medkit into the real ALife
// registry; pending MUST NOT be sent as applied or replayed as a new request.
managed_supply::world_drop::Outcome begin_managed_world_drop(const guest_story::Scope&) noexcept;
managed_supply::world_drop::Outcome poll_managed_world_drop(const guest_story::Scope&) noexcept;
bool managed_world_drop_blocked() noexcept; // both pending world custody actions
using PickupKey=managed_supply::world_pickup::Key;
using PickupBegin=std::function<std::optional<PickupKey>(const guest_story::Scope&,const personal::State&)>;
using PickupPoll=std::function<managed_supply::world_drop::Status(const guest_story::Scope&,const PickupKey&,const personal::State&)>;
bool bind_managed_world_pickup(lifetime::Mark,PickupBegin,PickupPoll) noexcept;
bool managed_world_pickup_available(const guest_story::Scope&) noexcept;
managed_supply::world_drop::Outcome begin_managed_world_pickup(const guest_story::Scope&) noexcept;


// Read-only actual host custody. Only an independently current acknowledged motion scope
// can request a predicate view. It is not a debit, gift or action capability.
std::optional<personal::State> sample_managed(const guest_story::Scope&) noexcept;
bool managed_requested() noexcept;
std::optional<personal::State> acquire_managed(const observer_control::Lease&,const personal::Binding&,lifetime::Mark) noexcept;
void abandon_managed(lifetime::Mark) noexcept;
bool retire_managed(lifetime::Mark,const personal::State&) noexcept;
}

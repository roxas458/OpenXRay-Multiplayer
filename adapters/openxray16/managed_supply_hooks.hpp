#pragma once
#include "managed_supply_checkpoint.hpp"
#include "managed_supply_debit.hpp"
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

// Read-only actual host custody. Only an independently current acknowledged motion scope
// can request a predicate view. It is not a debit, gift or action capability.
std::optional<personal::State> sample_managed(const guest_story::Scope&) noexcept;
bool managed_requested() noexcept;
std::optional<personal::State> acquire_managed(const observer_control::Lease&,const personal::Binding&,lifetime::Mark) noexcept;
void abandon_managed(lifetime::Mark) noexcept;
bool retire_managed(lifetime::Mark,const personal::State&) noexcept;
}

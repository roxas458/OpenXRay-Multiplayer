#pragma once
#include "managed_supply_checkpoint.hpp"
#include "oxrmp/observer_control.hpp"
#include "guest_story_scope.hpp"
namespace oxrmp::pending_inventory {
using ManagedView=std::function<std::optional<personal::State>(const guest_story::Scope*)>;
bool bind_managed_view(lifetime::Mark,ManagedView) noexcept;
// Read-only actual host custody. Only an independently current acknowledged motion scope
// can request a predicate view. It is not a debit, gift or action capability.
std::optional<personal::State> sample_managed(const guest_story::Scope&) noexcept;
bool managed_requested() noexcept;
std::optional<personal::State> acquire_managed(const observer_control::Lease&,const personal::Binding&,lifetime::Mark) noexcept;
void abandon_managed(lifetime::Mark) noexcept;
bool retire_managed(lifetime::Mark,const personal::State&) noexcept;
}

#pragma once
#include "oxrmp/observer_action.hpp"
#include "private_route_run.hpp"
namespace oxrmp::pending_inventory {
// No common save/travel while an adopted stock world item is awaiting
// public native confirmation (or requires exact old-checkpoint recovery).
bool managed_world_drop_blocked() noexcept;
// Actual failed managed custody persists through endpoint/role replacement
// until the next completed stock ALife load/new game, not a new save.
bool managed_checkpoint_faulted() noexcept;

// Called once for an exact currently paired action from the private host body
// owner frame. No target IDs, paths, local CActor inventory or Lua calls.
observer_action::Outcome handle(const observer_control::Lease&,const personal::Binding&,observer_action::Kind) noexcept;
// Native level shutdown, NOT every pending observer socket/body revocation.
void native_shutdown() noexcept;
// Native host save pre-hook, before the old package/leases are fenced.
// Installs the provider even before the first paired inventory action.
bool prepare_save_provider() noexcept;
// Native writer must verify frozen group custody after exact role retirement.
bool checkpoint_capture_current() noexcept;
// Single-pair current private runtime only. Capture and freeze BEFORE the
// native travel gate revokes the exact source package/observer links.
bool route_enabled() noexcept;
private_route_run::Source prepare_route_source() noexcept;
bool route_source_current(const private_route_run::Source&) noexcept;
bool route_source_frozen(const private_route_run::Source&) noexcept;
// Source may thaw only before writer with separately verified unchanged
// native route. A failed fenced transition retains prior durable checkpoints.
bool finish_route_source(const private_route_run::Source&,bool sealed,bool unchanged) noexcept;
}

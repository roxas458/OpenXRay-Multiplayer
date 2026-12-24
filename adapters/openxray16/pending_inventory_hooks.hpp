#pragma once
#include "oxrmp/observer_action.hpp"
namespace oxrmp::pending_inventory {
// Called once for an exact currently paired action from the private host body
// owner frame. No target IDs, paths, local CActor inventory or Lua calls.
observer_action::Outcome handle(const observer_control::Lease&,const personal::Binding&,observer_action::Kind) noexcept;
// Native level shutdown, NOT every pending observer socket/body revocation.
void native_shutdown() noexcept;
// Native host save pre-hook, before the old package/leases are fenced.
// Installs the provider even before the first paired inventory action.
bool prepare_save_provider() noexcept;
}

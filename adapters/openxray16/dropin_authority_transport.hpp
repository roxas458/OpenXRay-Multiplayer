#pragma once
#include "oxrmp/dropin_bootstrap.hpp"
namespace oxrmp::native {
// Trusted game thread only; no paths or save data. Only an independently
// verified native save may stage an offer. No API admits/installs a guest.
void stage_dropin_base(const Profile&,party_profile::Guid,const bootstrap::BaselineId&) noexcept;
void fence_dropin_base() noexcept;
}

#pragma once
#include "oxrmp/observer_control.hpp"
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::resident { struct NpcContact; }
namespace oxrmp::observer_action { enum class Result:std::uint8_t; }
namespace oxrmp::runtime {
// Called by the host-only targetless E dispatcher after real body contact.
// This creates a local consent prompt, not a quest or stock actor action.
observer_action::Result pending_observer_talk_request(const observer_control::Lease&,const personal::Binding&,const resident::NpcContact&) noexcept;
bool pending_observer_confirm_talk(); // explicit host Alt+Enter ONLY; arm for next owner frame
void pending_observer_update_talk();
void pending_observer_clear_talk() noexcept;
}

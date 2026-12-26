#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::echo_recipe {
// Actual stock Echo: one pristine passive carried detector. No stored
// active slot, fabricated signal, hidden artefact reveal or HUD authority.
inline constexpr char section[]="detector_simple";
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::echo&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
}

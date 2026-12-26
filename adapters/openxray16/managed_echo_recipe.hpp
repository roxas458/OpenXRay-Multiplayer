#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::echo_recipe {
// Actual stock Echo: one pristine owned detector. This item recipe alone
// grants no active slot, signal, reveal or HUD authority; the independently
// verified native working slot is stored separately in State.detector.
inline constexpr char section[]="detector_simple";
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::echo&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
}

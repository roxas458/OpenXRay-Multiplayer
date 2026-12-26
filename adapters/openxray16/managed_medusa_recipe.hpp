#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::medusa_recipe {
// One pristine, actual ordinary loose native Jellyfish. No belt, slot,
// activation, scripted/quest object, arbitrary section or public drop.
inline constexpr char section[]="af_medusa";
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::medusa&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
}

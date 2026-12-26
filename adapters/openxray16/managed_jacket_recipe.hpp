#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::jacket_recipe {
// CoP's exact novice outfit. First custody lane is a single pristine
// carried stock object, not equipped or a substitute costume/armor rating.
inline constexpr char section[]="novice_outfit";
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::jacket&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
}

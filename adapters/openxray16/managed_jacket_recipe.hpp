#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::jacket_recipe {
// CoP's exact novice outfit. Public transfer remains one pristine stock
// object. Owned native rows may additionally retain actual exact wear.
inline constexpr char section[]="novice_outfit";
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::jacket&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits;
}
inline bool owned_item(const personal::Item& row)noexcept{
    return item(row)||(row.id&&row.kind==personal::Kind::jacket&&row.count==1&&!row.rounds&&personal::condition_value(row).has_value());
}
}

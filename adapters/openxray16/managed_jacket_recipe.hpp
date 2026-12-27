#pragma once
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply::jacket_recipe {
// CoP's exact novice outfit. Public transfer remains one pristine stock
// object. Owned native rows may additionally retain actual exact wear.
inline constexpr char section[]="novice_outfit";
inline constexpr char sunrise_section[]="stalker_outfit";
inline const char* section_for(std::optional<personal::OutfitSection> value)noexcept{
    return !value?section:*value==personal::OutfitSection::sunrise?sunrise_section:nullptr;
}
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::jacket&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits&&!row.native_outfit;
}
inline bool owned_item(const personal::Item& row)noexcept{
    return item(row)||(row.id&&row.kind==personal::Kind::jacket&&row.count==1&&!row.rounds&&section_for(row.native_outfit)&&personal::condition_value(row).has_value());
}
}

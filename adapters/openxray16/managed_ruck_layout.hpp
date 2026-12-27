#pragma once
#include <cstddef>
#include <optional>
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::managed_supply {
// Value-only ordered projection of the native private unit roster. m_all
// and CSE children omit only escrow; m_ruck also omits the independently
// owned held item and outfit slots. These offsets are used only after exact
// actual slot/roster proof, never to authorize equipment.
struct RuckLayout {
    std::size_t units{};std::optional<std::size_t> held,escrow,outfit,belt;
    bool valid()const noexcept{return units<=personal::capacity&&(!held||*held<units)&&(!escrow||*escrow<units)&&(!outfit||*outfit<units)&&
        (!held||!escrow||*held!=*escrow)&&(!outfit||!held||*outfit!=*held)&&(!outfit||!escrow||*outfit!=*escrow)&&
        (!belt||(*belt<units&&outfit&&*belt!=*outfit&&(!held||*belt!=*held)&&(!escrow||*belt!=*escrow)));}
    std::size_t all_before(std::size_t n)const noexcept{return n-(escrow&&*escrow<n?1u:0u);}
    std::size_t ruck_before(std::size_t n)const noexcept{return all_before(n)-(held&&*held<n?1u:0u)-(outfit&&*outfit<n?1u:0u)-(belt&&*belt<n?1u:0u);}
    std::size_t all_count()const noexcept{return all_before(units);}
    std::size_t ruck_count()const noexcept{return ruck_before(units);}
};
}

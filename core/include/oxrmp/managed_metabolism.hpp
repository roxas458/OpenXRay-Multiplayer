#pragma once
#include "oxrmp/managed_wound.hpp"
#include <optional>

namespace oxrmp::managed_metabolism {
// Exact actual stock condition words. Small changes survive a save and
// restore; neither an absent old profile nor a UI value initializes them.
struct Snapshot {
    std::uint32_t satiety_bits{},radiation_bits{},power_bits{},max_power_bits{};
    bool operator==(const Snapshot& x)const noexcept{
        return satiety_bits==x.satiety_bits&&radiation_bits==x.radiation_bits&&power_bits==x.power_bits&&max_power_bits==x.max_power_bits;
    }
    bool operator!=(const Snapshot& x)const noexcept{return !(*this==x);}
};
constexpr std::uint32_t one=0x3f800000u,min_power_max=0x3dcccccdu; // pinned stock SetMaxPower clamps 0.1..1
// Independent exact native psyche word; deliberately NOT part of the four
// V5 metabolism words (their existing OV11 action representation is fixed).
inline bool valid_psy(std::uint32_t word)noexcept{return word<=one;}
inline std::optional<std::uint32_t> capture_psy(float actual)noexcept{
    const auto word=managed_wound::bits(actual);return valid_psy(word)?std::optional<std::uint32_t>{word}:std::nullopt;
}
inline bool valid(const Snapshot& m)noexcept{
    return m.satiety_bits<=one&&m.radiation_bits<=one&&m.max_power_bits>=min_power_max&&m.max_power_bits<=one&&
        m.power_bits<=m.max_power_bits; // canonical nonnegative binary32 ordering
}
inline std::optional<Snapshot> capture(float satiety,float radiation,float power,float max_power)noexcept{
    Snapshot m{managed_wound::bits(satiety),managed_wound::bits(radiation),managed_wound::bits(power),managed_wound::bits(max_power)};
    return valid(m)?std::optional<Snapshot>{m}:std::nullopt;
}
// A local expected effect is compared to the exact actual native result
// before the corresponding paid item transaction can report success.
struct SupplyEffect {
    Snapshot metabolism;
    managed_wound::Snapshot wounds;
    std::uint32_t health_bits{};
    bool operator==(const SupplyEffect& x)const noexcept{
        return metabolism==x.metabolism&&wounds==x.wounds&&health_bits==x.health_bits;
    }
};

}

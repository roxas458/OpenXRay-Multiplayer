#pragma once
#include <array>
#include <cstdint>
class CCustomZone;
namespace oxrmp::managed_zone_native {
// Actual phase recipe read from a single stock AffectObjects invocation.
// Local numeric values only, never a peer-reported alert/damage amount.
struct StockPulse {
    std::uint32_t previous{},current{},explosion{};
    std::uint16_t type{};
    bool ignore_small{};
    std::array<float,4> config{};
    bool operator==(const StockPulse& b)const noexcept{return previous==b.previous&&current==b.current&&explosion==b.explosion&&
        type==b.type&&ignore_small==b.ignore_small&&config==b.config;}
};
void pulse(CCustomZone&) noexcept;
void stock_destroyed() noexcept;
void clear() noexcept;
void begin_owner_frame() noexcept;
void refresh_owner_frame() noexcept;
bool checkpoint_clear() noexcept;
}

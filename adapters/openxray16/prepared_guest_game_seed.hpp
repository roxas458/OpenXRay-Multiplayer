#pragma once
#include "oxrmp/native_guest_clock.hpp"
#include <cstdint>

namespace oxrmp::guest_game {
// Entirely local construction input, NOT transport evidence or native
// admission. The actual owner must prove sampled host clock and exact
// current NPSB owner (no clock-of-day fallback, no host processor tick).
using ClockSample=native_guest_actor::GameClock;
struct Seed {
    std::uint16_t actor=UINT16_MAX;
    std::uint32_t client{};
    ClockSample clock;
    bool operator==(const Seed& b)const noexcept{return actor==b.actor&&client==b.client&&clock==b.clock;}
};
// Reviewed stock CoP phase constant (asserted again in the pinned native TU).
constexpr std::uint16_t running_campaign_phase=1;
inline bool valid(const Seed& s)noexcept {
    return s.actor!=UINT16_MAX&&s.client&&native_guest_actor::valid(s.clock);
}
}

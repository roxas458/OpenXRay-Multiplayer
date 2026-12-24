#pragma once
#include <cmath>
#include <cstdint>

namespace oxrmp::guest_game {
// This is an entirely local construction input, NOT transport evidence or
// native admission. Eventual live callers must independently prove a sampled
// host clock and exact current NPSB owner (no clock-of-day fallback). No live
// producer/consumer exists at this stage.
struct ClockSample {
    std::uint64_t campaign_start_ms{},game_ms{},environment_ms{};
    float game_factor{},environment_factor{};
    std::uint16_t phase{};
    std::int32_t round{};
    std::uint32_t phase_started{}; // raw host server tick, never local elapsed time
    bool operator==(const ClockSample& b)const noexcept {
        return campaign_start_ms==b.campaign_start_ms&&game_ms==b.game_ms&&environment_ms==b.environment_ms&&
            game_factor==b.game_factor&&environment_factor==b.environment_factor&&phase==b.phase&&
            round==b.round&&phase_started==b.phase_started;
    }
};
struct Seed {
    std::uint16_t actor=UINT16_MAX;
    std::uint32_t client{};
    ClockSample clock;
    bool operator==(const Seed& b)const noexcept{return actor==b.actor&&client==b.client&&clock==b.clock;}
};
// Reviewed stock CoP phase constant (asserted again in the pinned native TU).
constexpr std::uint16_t running_campaign_phase=1;
// Calendar milliseconds up to the supported four-digit-year range. The
// presentation snapshot's day-wrapped clock is not a campaign start time.
constexpr std::uint64_t max_calendar_ms=316000000000000ULL;
inline bool valid(const Seed& s)noexcept {
    const auto& c=s.clock;
    auto factor=[](float v){return std::isfinite(v)&&v>0.0f&&v<=1000.0f;};
    return s.actor!=UINT16_MAX&&s.client&&c.phase==running_campaign_phase&&
        c.campaign_start_ms&&c.game_ms>=c.campaign_start_ms&&c.game_ms<=max_calendar_ms&&
        c.environment_ms&&c.environment_ms<=max_calendar_ms&&factor(c.game_factor)&&factor(c.environment_factor);
}
}

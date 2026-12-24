#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <tuple>

namespace oxrmp::native_guest_actor {
// Full actual stock SP context, never a modulo-of-day weather clock or a
// guessed local processor epoch. A default/incomplete value is invalid.
struct GameClock {
    std::uint64_t campaign_start_ms{},game_ms{},environment_ms{};
    float game_factor{},environment_factor{};
    std::uint32_t phase_elapsed_ms{};
    std::int32_t round{};
    std::uint16_t phase{};
    std::uint8_t game_type{},difficulty{};
    bool paused{};
};
inline bool operator==(const GameClock& a,const GameClock& b){
    return std::tie(a.campaign_start_ms,a.game_ms,a.environment_ms,a.game_factor,a.environment_factor,a.phase_elapsed_ms,a.round,a.phase,a.game_type,a.difficulty,a.paused)==
        std::tie(b.campaign_start_ms,b.game_ms,b.environment_ms,b.game_factor,b.environment_factor,b.phase_elapsed_ms,b.round,b.phase,b.game_type,b.difficulty,b.paused);
}
constexpr std::uint64_t game_clock_max_ms=316000000000000ULL;
inline bool valid(const GameClock& c){
    const auto factor=[](float f){return std::isfinite(f)&&f>0.f&&f<=1000.f;};
    return c.campaign_start_ms&&c.game_ms>=c.campaign_start_ms&&c.game_ms<=game_clock_max_ms&&
        c.environment_ms&&c.environment_ms<=game_clock_max_ms&&factor(c.game_factor)&&factor(c.environment_factor)&&
        c.game_type==1&&c.phase==1&&c.round==-1&&c.difficulty<=3&&c.phase_elapsed_ms<=std::uint32_t(INT32_MAX);
}
// StartTime and the sample tick are host-local u32 stock counters, not a
// recipient's boot epoch. Only the bounded relative elapsed time is sent.
inline std::optional<std::uint32_t> phase_elapsed(std::uint32_t sample,std::uint32_t start){
    const auto elapsed=std::uint32_t(sample-start);
    if(elapsed>std::uint32_t(INT32_MAX))return {};
    return elapsed;
}
inline bool follows(const GameClock& older,const GameClock& newer){
    return valid(older)&&valid(newer)&&older.campaign_start_ms==newer.campaign_start_ms&&
        newer.game_ms>=older.game_ms&&newer.environment_ms>=older.environment_ms&&newer.phase_elapsed_ms>=older.phase_elapsed_ms&&
        newer.phase==older.phase&&newer.game_type==older.game_type&&newer.round==older.round;
}
}

#pragma once
#include "oxrmp/managed_wound.hpp"
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp::managed_medusa_belt {
// State of the actual per-owner stock CActor::UpdateArtefactsOnBeltAndOutfit
// clock. Stock consumes the previous accumulated interval (not the current
// interval) at 0.1s, and contributes a signed ChangeRadiation delta to the
// next actual condition update. Preserve both exact native float words.
constexpr float threshold=.100f,max_elapsed=5.1f,stock_rate=-.002f;
struct Clock{
    std::uint32_t elapsed_bits{},pending_bits{};
    bool operator==(const Clock& other)const noexcept{return elapsed_bits==other.elapsed_bits&&pending_bits==other.pending_bits;}
    bool operator!=(const Clock& other)const noexcept{return !(*this==other);}
};
inline bool valid(const Clock& clock)noexcept{
    const float elapsed=managed_wound::value(clock.elapsed_bits),pending=managed_wound::value(clock.pending_bits);
    return std::isfinite(elapsed)&&elapsed>=0.f&&elapsed<=max_elapsed&&(elapsed!=0.f||!clock.elapsed_bits)&&
        std::isfinite(pending)&&pending<=0.f&&pending>=stock_rate*max_elapsed&&(pending!=0.f||!clock.pending_bits);
}
struct Tick{Clock next;float due{};};
inline std::optional<Tick> advance(const Clock& before,float seconds,float native_rate)noexcept{
    if(!valid(before)||!std::isfinite(seconds)||seconds<=0.f||seconds>5.f||
       (native_rate!=0.f&&native_rate!=stock_rate))return {};
    const auto age=managed_wound::value(before.elapsed_bits);
    // Exact prior pending artifact delta belongs to this real owner tick.
    // The currently measured artifact coefficient affects the NEXT tick.
    Tick tick{{},managed_wound::value(before.pending_bits)};
    if(age<threshold)tick.next.elapsed_bits=managed_wound::bits(age+seconds);
    else if(native_rate!=0.f)tick.next.pending_bits=managed_wound::bits(native_rate*age);
    return valid(tick.next)?std::optional<Tick>(tick):std::nullopt;
}
}

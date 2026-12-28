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
inline bool valid_short(const Clock& clock)noexcept{
    const float elapsed=managed_wound::value(clock.elapsed_bits),pending=managed_wound::value(clock.pending_bits);
    return std::isfinite(elapsed)&&elapsed>=0.f&&elapsed<=max_elapsed&&(elapsed!=0.f||!clock.elapsed_bits)&&
        std::isfinite(pending)&&pending<=0.f&&pending>=stock_rate*max_elapsed&&(pending!=0.f||!clock.pending_bits);
}
// V13's two ordinary float words remain exactly as before. The separate
// V14 domain admits only an intact, single outstanding *original sleep*
// accumulation OR its queued stock product. No arbitrary long tick.
inline bool sleep_window(float value,float scale)noexcept{
    if(!std::isfinite(value)||(scale>0.f?value<3600.f:value>stock_rate*3600.f))return false;
    for(unsigned h=1;h<=24;++h){
        const float base=float(h*3600u),upper=(base+10.f)+threshold;
        const float lo=scale>0.f?scale*base:scale*upper,hi=scale>0.f?scale*upper:scale*base;
        if(value>=lo&&value<=hi)return true;
    }
    return false;
}
inline bool long_clock(const Clock& c)noexcept{
    return (!c.pending_bits&&sleep_window(managed_wound::value(c.elapsed_bits),1.f))||
        (!c.elapsed_bits&&sleep_window(managed_wound::value(c.pending_bits),stock_rate));
}
inline bool valid(const Clock& c)noexcept{return valid_short(c)||long_clock(c);}
inline bool valid_due(float value)noexcept{
    return std::isfinite(value)&&value<=0.f&&(value>=stock_rate*max_elapsed||sleep_window(value,stock_rate));
}
struct Tick{Clock next;float due{};};
namespace detail {
inline std::optional<Tick> stock_tick(const Clock& before,float seconds,float native_rate)noexcept{
    if(!valid(before)||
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
inline std::optional<Tick> advance(const Clock& before,float seconds,float native_rate)noexcept{
    if(!std::isfinite(seconds)||seconds<=0.f||seconds>5.f)return {};
    return detail::stock_tick(before,seconds,native_rate);
}
inline std::optional<Tick> advance_sleep(const Clock& before,float seconds,unsigned hours,float native_rate)noexcept{
    if(!hours||hours>24||!std::isfinite(seconds))return {};
    const float base=float(hours*3600u);
    if(seconds<base||seconds>base+10.f)return {}; // two separately verified 5s clock-read drifts
    return detail::stock_tick(before,seconds,native_rate);
}
}

#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_stamina {
// Stock actor condition movement uses elapsed Level game time in seconds,
// not network ping or guessed client frame time. Never accumulate a gap,
// duplicate physical step, unsupported time jump or pre-admission interval.
class Clock final {
    std::uint64_t step_{},time_{};bool eligible_{};
public:
    // Authority may disappear on a frame without a new solved step.
    void gap()noexcept{eligible_=false;}
    std::optional<float> advance(std::uint64_t step,std::uint64_t game_ms,float factor,bool eligible)noexcept{
        if(!step||step<=step_)return {};
        const auto old=time_;const bool prior=eligible_&&step_;
        step_=step;time_=game_ms;eligible_=eligible&&game_ms&&std::isfinite(factor)&&factor>=.01f&&factor<=1000.f;
        if(!eligible_||!prior||!old||game_ms<=old)return {};
        const double seconds=double(game_ms-old)*.001;
        if(seconds>5.0||seconds/double(factor)>.5)return {};
        return static_cast<float>(seconds);
    }
};
}

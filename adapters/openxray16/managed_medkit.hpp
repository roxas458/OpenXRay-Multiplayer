#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_medkit {
// Values are read only from the actual local stock CMedkit recipe. They are
// never a wire field. Only positive health restoration is supported; other
// nonzero medicine/booster effects need their own real condition providers.
struct Recipe {float immediate,rate,seconds;};
inline bool valid(const Recipe& r) noexcept {
    auto in=[](float x,float a,float b){return std::isfinite(x)&&x>=a&&x<=b;};
    return in(r.immediate,0,1)&&in(r.rate,0,1)&&in(r.seconds,0,120)&&
        ((r.rate>0)==(r.seconds>0))&&(r.immediate>0||r.rate>0);
}
inline bool can_use(const Recipe& r,float hp,float max_hp) noexcept {
    return valid(r)&&std::isfinite(hp)&&std::isfinite(max_hp)&&max_hp==1.f&&hp>0&&hp<max_hp;
}
// One native owned timer, cleared with the exact native role. Stock
// UpdateBoosters reduces duration by game_delta/time_factor; stock health
// restoration adds game_delta*rate. Preserve that dimensional distinction.
// This pure clock helper cannot look up, create, or heal an actor.
class Restore final {
    double remaining_{};float rate_{};std::uint64_t clock_{};
public:
    bool active()const noexcept{return remaining_>0;}
    void cancel()noexcept{remaining_=0;rate_=0;clock_=0;}
    bool begin(const Recipe& r,std::uint64_t game_clock)noexcept{
        if(active()||!valid(r)||!game_clock)return false;
        remaining_=r.seconds;rate_=r.rate;clock_=game_clock;return true;
    }
    std::optional<float> advance(std::uint64_t game_clock,float time_factor)noexcept{
        if(!active())return {};
        if(game_clock<clock_||!std::isfinite(time_factor)||time_factor<.01f||time_factor>1000.f){cancel();return {};}
        const double game_seconds=double(game_clock-clock_)*.001;
        const double elapsed=game_seconds/double(time_factor);
        // Cannot treat a discontinuous travel/sleep/time jump as elapsed
        // gameplay. Stop this local effect rather than replay it later.
        if(elapsed>5.0){cancel();return {};}
        clock_=game_clock;
        const double used=(std::min)(remaining_,elapsed);
        const float delta=float(used*double(time_factor)*rate_);
        remaining_=(std::max)(remaining_-used,0.0);
        if(remaining_<=1.e-7)cancel();
        return delta;
    }
};
}

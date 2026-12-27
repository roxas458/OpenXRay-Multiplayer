#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_medkit {
// Native private medicine/food recipe, never a wire field. The paid
// timer tracks only the verified HP, wound and radiation restore rates.
struct Recipe {float immediate,rate,seconds;float wounds{},bleeding_rate{},bleeding_seconds{},radiation_rate{},radiation_seconds{};};
inline bool valid(const Recipe& r) noexcept {
    auto in=[](float x,float a,float b){return std::isfinite(x)&&x>=a&&x<=b;};
    return in(r.immediate,0,1)&&in(r.rate,0,1)&&in(r.seconds,0,120)&&
        ((r.rate>0)==(r.seconds>0))&&in(r.wounds,0,1)&&in(r.bleeding_rate,0,100)&&in(r.bleeding_seconds,0,120)&&
        ((r.bleeding_rate>0)==(r.bleeding_seconds>0))&&in(r.radiation_rate,0,1)&&in(r.radiation_seconds,0,120)&&
        ((r.radiation_rate>0)==(r.radiation_seconds>0))&&(r.immediate>0||r.rate>0||r.wounds>0||r.bleeding_rate>0||r.radiation_rate>0);
}
inline bool can_use(const Recipe& r,float hp,float max_hp,bool actual_wounds=false) noexcept {
    return valid(r)&&std::isfinite(hp)&&std::isfinite(max_hp)&&max_hp==1.f&&hp>0&&hp<=max_hp&&
        ((hp<max_hp&&(r.immediate>0||r.rate>0))||(actual_wounds&&(r.wounds>0||r.bleeding_rate>0)));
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
// Actual stock UpdateBoosters expires *before* UpdateHealth. A crossing
// step does not get a fictional partial wound bonus. Only the exact native
// owner drives this local paid timer from its already checked game clock.
struct Rates {float hp{},bleeding{},radiation{};};
class WoundRestore final {
    float hp_left_{},bleeding_left_{},radiation_left_{};Rates rates_;
public:
    bool active()const noexcept{return hp_left_>0.f||bleeding_left_>0.f||radiation_left_>0.f;}
    bool bleeding_active()const noexcept{return bleeding_left_>0.f;}
    bool radiation_active()const noexcept{return radiation_left_>0.f;}
    void cancel()noexcept{hp_left_=bleeding_left_=radiation_left_=0.f;rates_={};}
    // Stock CActorCondition::ApplyBooster replaces only a positive booster
    // of the same type; a zero value neither disables nor extends another
    // already paid type. Validate the entire recipe before changing any.
    bool apply_stock(const Recipe& r)noexcept{
        if(!valid(r))return false;
        if(r.rate>0.f){hp_left_=r.seconds;rates_.hp=r.rate;}
        if(r.bleeding_rate>0.f){bleeding_left_=r.bleeding_seconds;rates_.bleeding=r.bleeding_rate;}
        if(r.radiation_rate>0.f){radiation_left_=r.radiation_seconds;rates_.radiation=r.radiation_rate;}
        return true;
    }
    bool begin(const Recipe& r)noexcept{
        if(active())return false;
        return apply_stock(r);
    }
    std::optional<Rates> advance(float game_seconds,float factor,bool tick)noexcept{
        if(!active())return Rates{};
        if(!std::isfinite(game_seconds)||game_seconds<=0.f||game_seconds>5.f||!std::isfinite(factor)||factor<.01f||factor>1000.f)return {};
        if(tick){const auto elapsed=game_seconds/factor;
            if(hp_left_>0.f){hp_left_-=elapsed;if(hp_left_<=0.f){hp_left_=0.f;rates_.hp=0.f;}}
            if(radiation_left_>0.f){radiation_left_-=elapsed;if(radiation_left_<=0.f){radiation_left_=0.f;rates_.radiation=0.f;}}
            if(bleeding_left_>0.f){bleeding_left_-=elapsed;if(bleeding_left_<=0.f){bleeding_left_=0.f;rates_.bleeding=0.f;}}
        }
        return rates_;
    }
};
}

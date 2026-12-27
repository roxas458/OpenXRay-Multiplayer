#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
namespace oxrmp::managed_material_radiation {
// Value-only audit of the actual CActorCondition material clock. It does
// not observe contacts or mint an effect. Unlike CRadioactiveZone::Affect,
// the stock actor clock advances even if no influence exceeds EPS, and
// tests the already scaled 0.1s dose rather than the raw material rate.
struct Plan {
    float affected{},dose{};std::uint8_t count{};
    bool operator==(const Plan& x)const noexcept{return affected==x.affected&&dose==x.dose&&count==x.count;}
};
inline std::optional<Plan> plan(float affected,float now,float speed,float eps)noexcept{
    constexpr float one=.1f;
    if(!std::isfinite(affected)||!std::isfinite(now)||affected<0.f||now<affected||
       !std::isfinite(speed)||speed<0.f||speed>1000.f||!std::isfinite(eps)||eps<=0.f)return {};
    const float dose=speed*one;if(!std::isfinite(dose))return {};
    if(affected+one>now)return Plan{affected,dose,0};
    const float earliest=now-(one*3);
    if(affected<earliest)affected=earliest;
    if(affected>now)affected=now;
    std::uint8_t ticks=0;
    while(affected+one<now){
        const float next=affected+one;if(ticks==3||next<=affected)return {};
        ++ticks;affected=next;
    }
    return Plan{affected,dose,std::uint8_t(dose>eps?ticks:0)};
}
}

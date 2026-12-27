#pragma once
#include "oxrmp/managed_metabolism.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace oxrmp::managed_sleep_condition {
// Values sampled only from the actual loaded private CActorCondition and
// its real inventory at the standing sleep boundary. These are transient
// local evidence, not a new network/save source.
struct Source {
    managed_metabolism::Snapshot metabolism;
    float health{},weight{},carry{},stand{},leak{},satiety_decay{},satiety_critical{},
        satiety_health{},satiety_power{},health_restore{},alcohol_rate{},psy_rate{};
    std::uint32_t psy_health_bits=managed_metabolism::one;
    bool operator==(const Source& x)const noexcept{
        return metabolism==x.metabolism&&health==x.health&&weight==x.weight&&carry==x.carry&&
            stand==x.stand&&leak==x.leak&&satiety_decay==x.satiety_decay&&satiety_critical==x.satiety_critical&&
            satiety_health==x.satiety_health&&satiety_power==x.satiety_power&&health_restore==x.health_restore&&
            alcohol_rate==x.alcohol_rate&&psy_rate==x.psy_rate&&psy_health_bits==x.psy_health_bits;
    }
};
struct Result {
    managed_metabolism::Snapshot metabolism;
    std::uint32_t health{},psy_health_bits=managed_metabolism::one;
    bool operator==(const Result& x)const noexcept{return metabolism==x.metabolism&&health==x.health&&psy_health_bits==x.psy_health_bits;}
};
inline constexpr std::uint64_t hour_ms=3600000,drift_ms=5000;
inline bool jump(unsigned hours,std::uint64_t before,std::uint64_t after)noexcept{
    return hours>=1&&hours<=24&&after>=before&&after-before>=hour_ms*hours&&after-before-hour_ms*hours<=drift_ms;
}
inline bool valid(const Source& s)noexcept{
    const auto bounded=[](float v){return std::isfinite(v)&&std::abs(v)<=100.f;};
    return managed_metabolism::valid(s.metabolism)&&managed_metabolism::valid_psy(s.psy_health_bits)&&!s.metabolism.radiation_bits&&std::isfinite(s.health)&&s.health>=.05f&&s.health<=1.f&&
        std::isfinite(s.weight)&&s.weight>=0.f&&s.weight<=1000.f&&std::isfinite(s.carry)&&s.carry>0.f&&s.carry<=1000.f&&
        bounded(s.stand)&&bounded(s.leak)&&s.leak>=0.f&&bounded(s.satiety_decay)&&s.satiety_decay>=0.f&&
        std::isfinite(s.satiety_critical)&&s.satiety_critical>0.f&&s.satiety_critical<1.f&&bounded(s.satiety_health)&&bounded(s.satiety_power)&&
        bounded(s.health_restore)&&bounded(s.alcohol_rate)&&s.alcohol_rate<=0.f&&bounded(s.psy_rate)&&s.psy_rate>=0.f;
}
// One exact stock elapsed condition calculation. Stock does not subdivide a
// time skip into synthetic solver ticks. The original dream_callback's Lua
// power=1 is a queued ChangePower(+1), NOT an absolute SetPower(1).
inline std::optional<Result> project(const Source& s,std::uint64_t elapsed)noexcept{
    if(!valid(s)||elapsed<hour_ms||elapsed>24*hour_ms+2*drift_ms)return {};
    namespace mw=managed_wound;
    const float seconds=float(elapsed)/1000.f;
    float power=mw::value(s.metabolism.power_bits);
    float stand=s.stand;stand*=seconds;power-=stand;
    const float weight_factor=1.f+(std::min)(s.weight,s.carry)/s.carry+(std::max)(0.f,(s.weight-s.carry)/10.f);
    float maximum=mw::value(s.metabolism.max_power_bits)-s.leak*seconds*weight_factor;
    if(!std::isfinite(maximum)||!std::isfinite(power))return {};
    maximum=(std::max)(.1f,(std::min)(1.f,maximum));
    float satiety=mw::value(s.metabolism.satiety_bits);
    if(satiety>0.f){satiety-=s.satiety_decay*seconds;satiety=(std::max)(0.f,(std::min)(1.f,satiety));}
    const float coefficient=(satiety-s.satiety_critical)/(satiety>=s.satiety_critical?1.f-s.satiety_critical:s.satiety_critical);
    float delta_health=0.f;delta_health+=s.satiety_health*coefficient*seconds;
    float delta_power=1.f;delta_power+=s.satiety_power*satiety*seconds;
    // Stock CEntityCondition::UpdateHealth with exactly zero BleedingSpeed.
    // Refuse the critical health branches and death effector rather than
    // invoke the private actor's unsupported stock death/script lifecycle.
    if(!std::isfinite(delta_health)||s.health+delta_health<=0.f)return {};
    delta_health-=0.f;delta_health+=seconds*s.health_restore;
    const float hp=s.health+delta_health;power+=delta_power;
    if(!std::isfinite(hp)||hp<.05f||!std::isfinite(power))return {};
    power=(std::max)(0.f,(std::min)(maximum,power));
    // Stock CEntityCondition::UpdatePsyHealth adds the actual loaded
    // m_change_v.m_fV_PsyHealth * the SAME elapsed stock tick, then the
    // original condition commit clamps its own native word. No new clock
    // or unconditional full-heal. Original sleep only rejects bleeding/rad.
    float psyche=mw::value(s.psy_health_bits);
    float delta_psy=0.f;delta_psy+=s.psy_rate*seconds;psyche+=delta_psy;
    if(!std::isfinite(psyche))return {};
    psyche=(std::max)(0.f,(std::min)(1.f,psyche));
    const auto psyche_word=managed_metabolism::capture_psy(psyche);
    const auto metabolism=managed_metabolism::capture(satiety,0.f,power,maximum);
    if(!metabolism||!psyche_word)return {};
    return Result{*metabolism,mw::bits((std::min)(1.f,hp)),*psyche_word};
}
}

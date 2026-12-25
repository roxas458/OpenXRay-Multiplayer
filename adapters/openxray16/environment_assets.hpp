#pragma once
#include "xrEngine/Environment.h"
#include "xrEngine/xr_efflensflare.h"
#include "xrEngine/thunderbolt.h"
#include "oxrmp/environment.hpp"
#include <cmath>
namespace oxrmp::environment_assets {
// Only an identity for locally installed presentation material, not a filepath
// or a resource loader. Exclude runtime timings and native pointer addresses:
// stock WeatherFX copies transition keyframes from the preceding cycle.
struct Fingerprint{
    std::uint64_t h=14695981039346656037ull;bool valid_number=true;
    void byte(unsigned v){h^=static_cast<std::uint8_t>(v);h*=1099511628211ull;}
    void str(const shared_str& s){if(auto p=s.c_str())while(*p)byte(static_cast<unsigned char>(*p++));byte(0);}
    void number(float v){
        // Native parsers may differ by an ulp; canonicalize ordinary cfg input.
        if(!std::isfinite(v)||std::abs(v)>1.e8f){valid_number=false;return;}
        auto n=static_cast<std::uint64_t>(static_cast<std::int64_t>(std::llround(double(v)*1000.)));
        for(unsigned i=0;i<8;++i){byte(static_cast<unsigned>(n&255));n>>=8;}
    }
    void vec(const Fvector& v){number(v.x);number(v.y);number(v.z);}
    void vec(const Fvector4& v){number(v.x);number(v.y);number(v.z);number(v.w);}
};
inline std::uint64_t key(CEnvDescriptor* d){
    if(!d||!d->m_pDescriptor||d->m_identifier.empty()||d->sky_texture_name.empty())return 0;
    Fingerprint h;h.str(d->m_identifier);h.str(d->sky_texture_name);h.str(d->sky_texture_env_name);h.str(d->clouds_texture_name);
    h.vec(d->clouds_color);h.vec(d->sky_color);h.vec(d->fog_color);h.vec(d->rain_color);
    h.vec(d->ambient);h.vec(d->hemi_color);h.vec(d->sun_color);h.vec(d->sun_dir);h.vec(d->m_fTreeWave);
    for(float v:{d->clouds_rotation,d->sky_rotation,d->far_plane,d->fog_density,d->fog_distance,
        d->rain_density,d->bolt_period,d->bolt_duration,d->wind_velocity,d->wind_direction,d->sun_azimuth,
        d->m_fSunShaftsIntensity,d->m_fWaterIntensity,d->m_fTreeAmplitude,d->m_fTreeSpeed,d->m_fTreeRotation})h.number(v);
    h.byte(d->use_dynamic_sun_dir?1:0);
    h.str(d->lens_flare?d->lens_flare->section:shared_str{});h.str(d->thunderbolt?d->thunderbolt->section:shared_str{});
    h.str(d->env_ambient?d->env_ambient->name():shared_str{});return h.valid_number?h.h:0;
}
inline std::optional<std::uint32_t> day_ms(float sec){
    if(!std::isfinite(sec)||sec<0.f||sec>86400.f)return {};
    return static_cast<std::uint32_t>(std::llround(double(sec)*1000.))%environment_day;
}
inline std::optional<std::uint32_t> factor(float v){
    if(!std::isfinite(v)||v<0.f||v>1000.f)return {};
    return static_cast<std::uint32_t>(std::llround(double(v)*1000.));
}
}

#pragma once
#include "oxrmp/shelter.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace oxrmp {
// Host-only presentation. IDs look up already loaded descriptors; never pass
// packet strings to the filesystem, console or Lua. All times are milliseconds.
constexpr std::uint32_t environment_day=86400000, environment_ttl=2500;
struct EnvironmentState {
    std::uint64_t level{};
    std::uint32_t revision{},sky_ms{},clock_ms{},factor_milli{},clock_factor_milli{},remaining_ms{};
    std::array<std::uint64_t,2> frame_key{};
    std::array<std::uint32_t,2> frame_ms{};
    bool soc_style=false;
    std::string cycle,effect; // active effect empty during an ordinary cycle
    ShelterGuide shelter{};
    bool operator==(const EnvironmentState& b)const{
        return std::tie(level,revision,sky_ms,clock_ms,factor_milli,clock_factor_milli,remaining_ms,frame_key,frame_ms,soc_style,cycle,effect,shelter)==
               std::tie(b.level,b.revision,b.sky_ms,b.clock_ms,b.factor_milli,b.clock_factor_milli,b.remaining_ms,b.frame_key,b.frame_ms,b.soc_style,b.cycle,b.effect,b.shelter);
    }
};
// Negative renderer lookup only: a new clock sample of the same installed
// materials cannot suddenly make a missing descriptor available. Keep only
// value identities (never catalog/renderer pointers), scoped to this map.
struct EnvironmentCatalogMiss {
    static constexpr std::uint64_t retry_ms=1000;
    std::uint64_t since{},level{};
    std::array<std::uint64_t,2> frame_key{};
    std::string cycle,effect;
    static EnvironmentCatalogMiss record(const EnvironmentState& s,std::uint64_t now){
        return {now,s.level,s.frame_key,s.cycle,s.effect};
    }
    bool matches(const EnvironmentState& s,std::uint64_t now)const noexcept{
        return now>=since&&now-since<retry_ms&&level==s.level&&
            frame_key==s.frame_key&&cycle==s.cycle&&effect==s.effect;
    }
};
// Only discrete observations of actual stock selectors/phase. Ordinary
// countdown decay/clock progression stays on the slow periodic lane. A
// new countdown with the same effect name is a real restart/re-time edge.
inline bool environment_phase_edge(const EnvironmentState& b,const EnvironmentState& a)noexcept{
    return a.level!=b.level||a.cycle!=b.cycle||a.effect!=b.effect||a.frame_key!=b.frame_key||a.frame_ms!=b.frame_ms||
        a.soc_style!=b.soc_style||a.factor_milli!=b.factor_milli||a.clock_factor_milli!=b.clock_factor_milli||!(a.shelter==b.shelter)||
        (!a.effect.empty()&&(a.remaining_ms>b.remaining_ms||(!a.remaining_ms&&b.remaining_ms)));
}
// Within the regular host publish window, distinguish a script/sleep clock
// jump from natural ticks. Either stock clock may update first. Progress from
// zero (same engine frame) up to its own rate is normal, including midnight.
// A small backward rounding error is not an excursion to the next day.
inline bool environment_clock_jump(const EnvironmentState& b,const EnvironmentState& a,std::uint64_t elapsed_ms)noexcept{
    if(elapsed_ms>=400)return false; // regular snapshot already due; bounds all arithmetic below
    const auto changed=[elapsed_ms](std::uint32_t before,std::uint32_t after,std::uint32_t factor){
        if(before>=environment_day||after>=environment_day)return false;
        const auto forward=(after+environment_day-before)%environment_day;
        // Allow one 100ms observation tick of skew at the stock rate, and
        // at least one game second for renderer rounding and clock skew.
        const auto slack=(std::max)(std::uint64_t{1000},std::uint64_t(factor)/10);
        return forward>elapsed_ms*factor/1000+slack&&environment_day-forward>slack;
    };
    return changed(b.sky_ms,a.sky_ms,b.factor_milli)||changed(b.clock_ms,a.clock_ms,b.clock_factor_milli);
}
inline bool environment_label(const std::string& v){
    if(v.empty()||v.size()>48)return false;
    for(char c:v)if(!(c>='a'&&c<='z')&&!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&c!='_'&&c!='-')return false;
    return true;
}
inline bool valid_environment(const EnvironmentState& s){
    return s.level&&s.revision&&s.sky_ms<environment_day&&s.clock_ms<environment_day&&
        s.factor_milli<=1000000&&s.clock_factor_milli<=1000000&&s.frame_key[0]&&s.frame_key[1]&&
        s.frame_ms[0]<environment_day&&s.frame_ms[1]<environment_day&&s.remaining_ms<=environment_day&&
        valid_shelter(s.shelter)&&environment_label(s.cycle)&&(s.effect.empty()?!s.remaining_ms:environment_label(s.effect));
}
inline bool encode_environment(std::vector<std::uint8_t>& b,const EnvironmentState& s){
    if(!valid_environment(s))return false;
    const auto put=[&](std::uint64_t v,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(v));v>>=8;}};
    put(s.level,8);put(s.revision,4);put(s.sky_ms,4);put(s.clock_ms,4);
    put(s.factor_milli,4);put(s.clock_factor_milli,4);put(s.remaining_ms,4);
    for(auto k:s.frame_key)put(k,8);
    for(auto t:s.frame_ms)put(t,4);
    put(s.soc_style?1:0,1);
    for(auto p:{&s.cycle,&s.effect}){put(p->size(),1);b.insert(b.end(),p->begin(),p->end());}
    put(static_cast<std::uint8_t>(s.shelter.phase),1);
    if(s.shelter.phase==ShelterPhase::target)for(auto x:s.shelter.point)put(static_cast<std::uint32_t>(x+shelter_coord_limit),4);
    return true;
}
// Fixed fields 57 + two lengths + nonempty cycle + shelter state.
constexpr std::size_t environment_payload_min=61, environment_payload_max=168;
inline bool decode_environment(const std::uint8_t* b,std::size_t n,EnvironmentState& dst){
    if(!b||n<environment_payload_min||n>environment_payload_max)return false;
    std::size_t i=0;
    const auto get=[&](unsigned bytes){std::uint64_t v=0;for(unsigned k=0;k<bytes;++k)v|=std::uint64_t(b[i++])<<(8*k);return v;};
    const auto u32=[&](){return static_cast<std::uint32_t>(get(4));};
    EnvironmentState s;s.level=get(8);s.revision=u32();s.sky_ms=u32();s.clock_ms=u32();
    s.factor_milli=u32();s.clock_factor_milli=u32();s.remaining_ms=u32();
    for(auto& k:s.frame_key)k=get(8);
    for(auto& t:s.frame_ms)t=u32();
    auto style=get(1);if(style>1)return false;s.soc_style=style!=0;
    for(auto p:{&s.cycle,&s.effect}){
        if(i==n)return false;
        auto len=b[i++];if(len>48||len>n-i)return false;
        p->assign(reinterpret_cast<const char*>(b+i),len);i+=len;
    }
    if(i==n)return false;
    s.shelter.phase=static_cast<ShelterPhase>(b[i++]);
    if(s.shelter.phase==ShelterPhase::target){
        if(n-i!=12)return false;
        for(auto& x:s.shelter.point){
            const auto v=u32();if(v>2u*static_cast<std::uint32_t>(shelter_coord_limit))return false;
            x=static_cast<std::int32_t>(v)-shelter_coord_limit;
        }
    }
    if(i!=n||!valid_environment(s))return false;
    dst=std::move(s);return true;
}
inline std::uint32_t environment_delta(std::uint32_t a,std::uint32_t b){
    return (b+environment_day-a)%environment_day;
}
// Freeze on the closest endpoint if the host bracket has ended but a new
// observation has not arrived. Cyclic intervals include the midnight edge.
inline std::uint32_t bracket_clock(std::uint32_t a,std::uint32_t b,std::uint32_t t){
    if(environment_delta(a,t)<=environment_delta(a,b))return t;
    return environment_delta(b,t)<environment_delta(t,a)?b:a;
}
struct EnvironmentView { std::uint32_t sky_ms,clock_ms,remaining_ms; };
inline bool environment_visual_current(const EnvironmentState& s,const EnvironmentView& timing)noexcept{
    // The WFX descriptors are no longer a current host sky after their
    // observed countdown ends. Keep the separate game clock/objective lease.
    return s.effect.empty()||timing.remaining_ms!=0;
}
class EnvironmentMirror{
    std::optional<EnvironmentState> state_;std::uint64_t epoch_=0,at_=0;
public:
    void clear(){state_.reset();epoch_=0;at_=0;}
    bool accept(std::uint64_t epoch,std::uint64_t level,const EnvironmentState& s,std::uint64_t now){
        if(!epoch||!valid_environment(s)||level!=s.level)return false;
        if(state_&&epoch_==epoch&&level==state_->level&&s.revision<=state_->revision)return false;
        state_=s;epoch_=epoch;at_=now;return true;
    }
    const EnvironmentState* state()const{return state_?&*state_:nullptr;}
    std::optional<EnvironmentView> sample(std::uint64_t epoch,std::uint64_t level,std::uint64_t now) const{
        if(!state_||epoch!=epoch_||level!=state_->level||now<at_||now-at_>environment_ttl)return {};
        const auto dt=now-at_;
        const auto sky=static_cast<std::uint32_t>(dt*state_->factor_milli/1000);
        const auto clock=static_cast<std::uint32_t>(dt*state_->clock_factor_milli/1000);
        return EnvironmentView{(sky+state_->sky_ms)%environment_day,(clock+state_->clock_ms)%environment_day,
                               state_->remaining_ms>sky?state_->remaining_ms-sky:0};
    }
};
}

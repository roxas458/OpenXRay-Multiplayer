#pragma once
#include "oxrmp/personal_profile.hpp"
#include <algorithm>
#include <cmath>
namespace oxrmp::native_repair {
// Exact CoP stock repair offer for one actual private equipment unit. The
// guest receives a host quote, never supplies its price, wear or NPC ID.
// Do not accept a generic zero-price quote in the original Cardan format.
// OV29 separately identifies the native mechanic and earned free service.
enum class Provider : std::uint8_t { cardan=1,yar=2,signaller=3 };
constexpr bool story_provider(Provider p)noexcept{return p==Provider::yar||p==Provider::signaller;}
struct Quote {
    std::uint16_t logical{};std::uint32_t wear{},price{},money{};Provider provider{Provider::cardan};bool story_free{};
    bool operator==(const Quote& b)const noexcept{return logical==b.logical&&wear==b.wear&&price==b.price&&money==b.money&&provider==b.provider&&story_free==b.story_free;}
};
inline bool valid(const Quote& q)noexcept{
    // Capacity limits the number of bag rows, not their stable 16-bit IDs.
    return q.logical&&q.wear<=personal::max_condition_bits&&
        managed_wound::value(q.wear)<=.99f&&(q.provider==Provider::cardan||story_provider(q.provider))&&
        (q.story_free?(story_provider(q.provider)&&!q.price):q.price!=0)&&q.price<=q.money;
}
inline bool supported(const personal::Item& row)noexcept{
    return (personal::weapon_kind(row.kind)||row.kind==personal::Kind::jacket)&&row.count==1&&
        row.condition_bits&&managed_wound::value(*row.condition_bits)<=.99f&&personal::condition_float(row);
}
// Original Cardan condlist: the three reviewed stock story conditions in
// their authored precedence. An empty condlist must not inherit another
// mechanic's stale modifier; native review requires the actual default.
inline std::optional<double> discount(unsigned flags,double actual)noexcept{
    if(flags&~7u)return {};
    if(flags&1)return .65;
    if(flags&2)return .8;
    if(flags&4)return .9;
    return actual==1.?std::optional<double>(1.):std::nullopt;
}
inline std::optional<double> story_discount(Provider provider,bool earned,double actual)noexcept{
    if(!story_provider(provider))return {};
    // The pinned condition list only assigns zero on this actual info.
    // No clause fired: only the verified original default is supported.
    if(earned)return 0.;
    return actual==1.?std::optional<double>(1.):std::nullopt;
}
inline std::optional<std::uint32_t> price(std::uint32_t cost,std::uint32_t condition,double percent,Provider provider=Provider::cardan)noexcept{
    if(!cost||condition>personal::max_condition_bits)return {};
    if(story_provider(provider)&&percent==0.&&managed_wound::value(condition)<=.99f)return 0u;
    if((story_provider(provider)?percent!=1.:provider!=Provider::cardan)||
       (percent!=1.&&percent!=.65&&percent!=.8&&percent!=.9))return {};
    const float wear=managed_wound::value(condition);if(wear>.99f)return {};
    // The pinned original Lua number expression uses double conversion of
    // the native binary32 condition, not displayed permille or loaded cost.
    const auto value=std::floor(double(cost)*(1.-double(wear))*.6*percent);
    return value>=1.&&value<=double(UINT32_MAX)?std::optional<std::uint32_t>(std::uint32_t(value)):std::nullopt;
}
inline bool matches(const Quote& q,const personal::Item& row,std::uint32_t money)noexcept{
    return valid(q)&&supported(row)&&row.id==q.logical&&row.condition_bits==std::optional<std::uint32_t>{q.wear}&&money==q.money;
}
inline std::optional<personal::State> project(const personal::State& prior,const Quote& q){
    if(!personal::valid(prior)||!prior.money||prior.detector||
       bool(prior.outfit)!=bool(prior.native_worn)||(prior.belt&&(!prior.native_worn||!prior.medusa_clock)))return {};
    auto next=prior;auto row=std::find_if(next.items.begin(),next.items.end(),[&](const auto& r){return r.id==q.logical;});
    if(row==next.items.end()||!matches(q,*row,*prior.money))return {};
    if(!(row->kind==personal::Kind::jacket?personal::exact_jacket_condition(*row,1.f):personal::exact_pm_condition(*row,1.f)))return {};
    // A verified, actively worn outfit stays in its native slot, and only
    // its actual condition word changes. The retained visual/rig/bone-table
    // identity, belt dose clock and every other personal value remain exact.
    if(next.native_worn&&next.outfit==q.logical){
        if(row->kind!=personal::Kind::jacket||!row->condition_bits)return {};
        next.native_worn->condition_bits=*row->condition_bits;
    }
    next.money=q.money-q.price;
    return personal::valid(next)?std::optional<personal::State>{std::move(next)}:std::nullopt;
}
}

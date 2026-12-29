#pragma once
#include "oxrmp/personal_profile.hpp"
#include <algorithm>
#include <cmath>
namespace oxrmp::native_repair {
// Exact CoP stock repair offer for one actual passive private unit. The
// guest receives a host quote, never supplies its price, wear or NPC ID.
struct Quote {
    std::uint16_t logical{};std::uint32_t wear{},price{},money{};
    bool operator==(const Quote& b)const noexcept{return logical==b.logical&&wear==b.wear&&price==b.price&&money==b.money;}
};
inline bool valid(const Quote& q)noexcept{
    return q.logical&&q.logical<=personal::capacity&&q.wear<=personal::max_condition_bits&&
        managed_wound::value(q.wear)<.99f&&q.price&&q.price<=q.money;
}
inline bool supported(const personal::Item& row)noexcept{
    return (personal::weapon_kind(row.kind)||row.kind==personal::Kind::jacket)&&row.count==1&&
        row.condition_bits&&managed_wound::value(*row.condition_bits)<.99f&&personal::condition_float(row);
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
inline std::optional<std::uint32_t> price(std::uint32_t cost,std::uint32_t condition,double percent)noexcept{
    if(!cost||condition>personal::max_condition_bits||
       (percent!=1.&&percent!=.65&&percent!=.8&&percent!=.9))return {};
    const float wear=managed_wound::value(condition);if(wear>=.99f)return {};
    // The pinned original Lua number expression uses double conversion of
    // the native binary32 condition, not displayed permille or loaded cost.
    const auto value=std::floor(double(cost)*(1.-double(wear))*.6*percent);
    return value>=1.&&value<=double(UINT32_MAX)?std::optional<std::uint32_t>(std::uint32_t(value)):std::nullopt;
}
inline bool matches(const Quote& q,const personal::Item& row,std::uint32_t money)noexcept{
    return valid(q)&&supported(row)&&row.id==q.logical&&row.condition_bits==std::optional<std::uint32_t>{q.wear}&&money==q.money;
}
inline std::optional<personal::State> project(const personal::State& prior,const Quote& q){
    if(!personal::valid(prior)||!prior.money||prior.outfit||prior.detector||prior.belt||prior.native_worn||prior.hand==q.logical)return {};
    auto next=prior;auto row=std::find_if(next.items.begin(),next.items.end(),[&](const auto& r){return r.id==q.logical;});
    if(row==next.items.end()||!matches(q,*row,*prior.money))return {};
    if(!(row->kind==personal::Kind::jacket?personal::exact_jacket_condition(*row,1.f):personal::exact_pm_condition(*row,1.f)))return {};
    next.money=q.money-q.price;
    return personal::valid(next)?std::optional<personal::State>{std::move(next)}:std::nullopt;
}
}

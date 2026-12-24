#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <vector>

namespace oxrmp::ground_target {
using Point=std::array<float,3>;
struct Row { std::uint64_t owner{};std::uint32_t token{};Point low{},high{}; };
struct Hit { std::size_t index{};float distance{}; };
// Slab intersection with the actual translated stock visual's bounds. Does
// not use a pickup radius or pretend a world CGameObject exists on this copy.
template<class Rows> std::optional<Hit> nearest(const Rows& rows,const Point& eye,const Point& ray,float stock_range) {
    if(!std::isfinite(stock_range)||stock_range<=.02f)return {};
    double n=0.;for(std::size_t k=0;k!=3;++k){
        if(!std::isfinite(eye[k])||!std::isfinite(ray[k]))return {};
        n+=double(ray[k])*ray[k];
    }
    if(std::abs(n-1.)>.001)return {};
    const double limit=(std::min)(4.,double(stock_range)-.02);
    std::optional<Hit> best;
    for(std::size_t i=0;i<rows.size();++i){
        const auto& r=rows[i];if(!r.owner||!r.token)continue;
        double lo=-1.,hi=limit;
        for(std::size_t k=0;k!=3;++k){
            const double a=r.low[k],b=r.high[k],o=eye[k],v=ray[k];
            if(!std::isfinite(a)||!std::isfinite(b)||b<=a||b-a>2.){hi=-2.;break;}
            if(v==0.){if(o<a||o>b){hi=-2.;break;}continue;}
            const double p=(a-o)/v,q=(b-o)/v;
            lo=(std::max)(lo,(std::min)(p,q));hi=(std::min)(hi,(std::max)(p,q));
            if(lo>hi)break;
        }
        if(lo<.02||lo>hi||lo>=limit)continue;
        const float t=static_cast<float>(lo);
        if(!best||t<best->distance||(t==best->distance&&std::tie(r.owner,r.token)<std::tie(rows[best->index].owner,rows[best->index].token)))best=Hit{i,t};
    }
    return best;
}
}

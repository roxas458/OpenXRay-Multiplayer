#pragma once
#include "oxrmp/actor_bounds.hpp"
#include <cstdint>
#include <optional>
#include <limits>
#include <algorithm>
namespace oxrmp::peer_aim {
using Point=std::array<float,3>;
struct Hit{std::uint64_t id{};double distance{};};
// Entry distance to the finite solid cylinder already used for the rendered
// peer's standing/crouching collision, not a dot-product test on its origin.
inline std::optional<double> entry(const Point& o,const Point& d,const ActorBounds& b){
    if(!b.valid())return {};
    double mag=0.;for(unsigned i=0;i<3;++i){if(!std::isfinite(o[i])||!std::isfinite(d[i]))return {};mag+=double(d[i])*d[i];}
    if(std::abs(mag-1.)>0.001)return {};
    const double x=double(o[0])-b.feet[0],z=double(o[2])-b.feet[2],y=double(o[1])-b.feet[1];
    const double A=double(d[0])*d[0]+double(d[2])*d[2],B=x*d[0]+z*d[2],C=x*x+z*z-double(b.radius)*b.radius;
    double lo=0.,hi=std::numeric_limits<double>::infinity();
    if(A<1.e-12){if(C>0.)return {};}
    else{const double disk=B*B-A*C;if(disk<0.)return {};
        const double t=std::sqrt(disk);lo=(std::max)(lo,(-B-t)/A);hi=(std::min)(hi,(-B+t)/A);}
    if(std::abs(d[1])<1.e-8){if(y<0.||y>b.height)return {};}
    else{double a=-y/d[1],e=(b.height-y)/d[1];if(a>e)std::swap(a,e);
        lo=(std::max)(lo,a);hi=(std::min)(hi,e);}
    return lo<=hi?std::optional<double>(lo):std::nullopt;
}
template<class Range> Hit nearest(const Range& peers,const Point& eye,const Point& dir,float stock_range){
    Hit best{};if(!std::isfinite(stock_range)||stock_range<=0.f)return best;
    const auto limit=(std::min)(double(stock_range)-0.02,50.);
    for(const auto& p:peers){if(!p.id)continue;const auto t=entry(eye,dir,p.bounds);
        if(!t||*t<0.05||*t>=limit)continue;
        if(!best.id||*t<best.distance||(*t==best.distance&&p.id<best.id))best={p.id,*t};}
    return best;
}
}

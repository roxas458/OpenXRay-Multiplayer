#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace oxrmp::guest_actor::sweep {
using Point=std::array<float,3>;
inline double distance(const Point& a,const Point& b)noexcept{
    const auto x=double(b[0])-a[0],y=double(b[1])-a[1],z=double(b[2])-a[2];
    return std::sqrt(x*x+y*y+z*z);
}
inline bool finite(const Point& p)noexcept{
    return std::all_of(p.begin(),p.end(),[](float v){return std::isfinite(v)&&std::abs(v)<=100000.f;});
}
// Do not simulate or choose a replacement position. This only inspects the
// straight segment between two host-approved native feet. Independent CDB
// checks at each subdivision must prove support and whole swept volume, not
// just an unblocked destination. Small vertical subdivisions keep the stock
// centimeter rounding slab conservative. If the true host path is curved
// around an obstruction, refusal is correct rather than inventing a route.
template<class FootClear,class SweepClear>
bool check(const Point& from,const Point& to,FootClear&& foot_clear,SweepClear&& sweep_clear){
    if(!finite(from)||!finite(to))return false;
    const double length=distance(from,to),height=std::abs(double(to[1])-from[1]);
    // Float conversion of already bounded whole-centimeter host coordinates
    // can round by a few millimeters at extreme engine boundaries. The exact
    // integer receipt transition is strictly <=2 m and <=1 m vertically.
    if(length>2.005||height>1.005)return false;
    if(!foot_clear(from))return false;
    if(from==to)return true;
    const auto count=static_cast<std::size_t>(std::ceil(std::max(length/.1,height/.01)));
    if(!count||count>101)return false;
    Point prior=from;
    for(std::size_t i=1;i<=count;++i){
        auto next=to;
        if(i!=count){
            const double t=double(i)/double(count);
            for(std::size_t n=0;n<next.size();++n)next[n]=static_cast<float>(double(from[n])+(double(to[n])-from[n])*t);
        }
        if(!foot_clear(next)||!sweep_clear(prior,next))return false;
        prior=next;
    }
    return true;
}
}

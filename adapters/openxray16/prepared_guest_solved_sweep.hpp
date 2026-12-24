#pragma once
#include "prepared_guest_sweep.hpp"
#include <optional>

namespace oxrmp::guest_actor::solved_pose {
using Point=guest_actor::sweep::Point;
struct Envelope{float radius,height;};
inline std::optional<Envelope> envelope(const Point& dim){
    if(!guest_actor::sweep::finite(dim)||dim[0]<.1f||dim[0]>2.f||dim[1]<.2f||dim[1]>3.2f||dim[2]<.1f||dim[2]>2.f)return {};
    const float r=std::min(dim[0],dim[2])*.5f;
    // Actual stock SetBox: negative cylinder height is clipped to .01.
    return Envelope{r,dim[1]<2.f*r?2.f*r+.01f:dim[1]};
}
// Pure geometry envelope planning. A shrink can happen before translation,
// expansion only at destination; mixed change uses conservative maximum.
// Dynamic/ground contact is native host evidence, not invented local support.
template<class Query>bool sweep(const Point& from,const Point& to,Envelope old,Envelope next,Query&& clear){
    if(!guest_actor::sweep::finite(from)||!guest_actor::sweep::finite(to)||
       !std::isfinite(old.radius)||!std::isfinite(next.radius)||!std::isfinite(old.height)||!std::isfinite(next.height)||
       old.radius<.05f||next.radius<.05f||old.radius>1.f||next.radius>1.f||old.height<.2f||next.height<.2f||old.height>3.21f||next.height>3.21f)return false;
    Envelope walking=old;
    if(next.radius<=old.radius&&next.height<=old.height)walking=next;
    else if(next.radius<old.radius||next.height<old.height)walking={std::max(old.radius,next.radius),std::max(old.height,next.height)};
    const double length=guest_actor::sweep::distance(from,to),vertical=std::abs(double(to[1])-from[1]);
    if(length>20.005||!clear(from,from,walking)||!clear(to,to,next))return false;
    const auto count=static_cast<unsigned>(std::ceil(std::max(length/.1,vertical/.01)));
    if(count>2001)return false;
    Point prev=from;
    for(unsigned i=1;i<=count;++i){
        Point point=to;if(i!=count)for(unsigned n=0;n<3;++n)point[n]=float(double(from[n])+(double(to[n])-from[n])*double(i)/count);
        if(!clear(prev,point,walking))return false;
        prev=point;
    }
    return true;
}
}

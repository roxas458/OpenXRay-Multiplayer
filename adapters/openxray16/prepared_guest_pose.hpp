#pragma once
#include "oxrmp/native_guest_actor.hpp"
#include <cstdint>

namespace oxrmp::guest_actor::pose {
// This compares two already locally checked host descriptors. It is not a
// source of admission, local input, or a permission to rewrite a native ID.
// A missing path is never reconstructed or extrapolated. The current bounded
// host walk (2 m/s, 750 ms receipt TTL) may have no more than 2 m between
// retained samples, with at most 1 m vertical difference. The native solver
// additionally proves continuous local clearance with the exact body size.
enum class Transition { reject, repeat, advance };
inline Transition transition(const native_guest_actor::View& prior,const native_guest_actor::View& next)noexcept{
    using native_guest_actor::valid;
    if(!valid(prior)||!valid(next)||!prior.id||!next.id||!prior.grant||!prior.sequence||
       prior.grant!=next.grant||next.sequence<prior.sequence||!native_guest_actor::same_identity(prior,next))return Transition::reject;
    if(next.sequence==prior.sequence)
        return next.body==prior.body&&next.pitch==prior.pitch?Transition::repeat:Transition::reject;
    std::int64_t distance2=0;
    for(std::size_t n=0;n<3;++n){
        const auto delta=std::int64_t(next.body.position[n])-prior.body.position[n];
        if(delta<-200||delta>200||(n==1&&(delta<-100||delta>100)))return Transition::reject;
        distance2+=delta*delta;
    }
    return distance2<=200LL*200?Transition::advance:Transition::reject;
}
inline bool advance(const native_guest_actor::View& prior,const native_guest_actor::View& next)noexcept{
    return transition(prior,next)!=Transition::reject;
}
}

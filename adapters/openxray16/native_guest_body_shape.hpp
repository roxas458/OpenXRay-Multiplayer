#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
namespace oxrmp::guest_motion::shape {
// Pinned CPHSimpleCharacter::CreateCore/SetBox geometry. This is only an
// expectation for the actual local ODE readback, not native body creation.
struct Expected{float wheel,cylinder,shell_radius,shell_height,hat,cap;};
inline std::optional<Expected> expected(const std::array<float,3>& d)noexcept{
    for(const auto v:d)if(!std::isfinite(v)||v<=0||v>3.f)return {};
    const float radius=std::min(d[0],d[2])*.5f;
    float cylinder=d[1]-2.f*radius;if(cylinder<0.f)cylinder=.01f;
    const float k=1.20f,doun=radius*std::sqrt(1.f-1.f/k/k)*.5f;
    if(!std::isfinite(cylinder)||radius<=0.f)return {};
    return Expected{radius,cylinder,radius/k,cylinder+doun,radius/k,radius*2.f};
}
// ODE bounds are min/max pairs. A taller/shorter upright same-radius
// actor can only change its vertical extent. Require a real centimetre
// of horizontal separation and reject malformed axes, even an unused Y.
template<class T>inline bool separate_xz(const std::array<T,6>& a,const std::array<T,6>& b)noexcept{
    bool separated=false;
    for(unsigned axis=0;axis<3;++axis){
        const auto i=axis*2;
        if(!std::isfinite(a[i])||!std::isfinite(a[i+1])||!std::isfinite(b[i])||!std::isfinite(b[i+1])||
            a[i]>=a[i+1]||b[i]>=b[i+1])return false;
        if(axis!=1&&(double(b[i])-double(a[i+1])>.01||double(a[i])-double(b[i+1])>.01))separated=true;
    }
    return separated;
}

}

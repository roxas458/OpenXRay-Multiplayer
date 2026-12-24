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
}

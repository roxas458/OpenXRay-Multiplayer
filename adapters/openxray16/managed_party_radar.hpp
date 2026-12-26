#pragma once
#include "oxrmp/native_guest_game.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace oxrmp::managed_party_radar {
// Relative horizontal party indicator, not a local map, path finder, collision
// query or new gameplay authority. Coordinates are observed in centimetres.
constexpr double range_m=40.;
struct Point {float x{},y{};double metres{};bool beyond{};};
inline Point project(const std::array<std::int32_t,3>& from,std::int16_t yaw,
                     const std::array<std::int32_t,3>& to) noexcept {
    constexpr double rad=3.14159265358979323846/18000.;
    const double dx=(double(to[0])-from[0])*.01,dz=(double(to[2])-from[2])*.01;
    const double angle=double(yaw)*rad,dist=std::hypot(dx,dz);
    const double divisor=std::max(range_m,dist);
    return {float((dx*std::cos(angle)-dz*std::sin(angle))/divisor),
            float(-(dx*std::sin(angle)+dz*std::cos(angle))/divisor),dist,dist>range_m};
}
}

#pragma once
#include "oxrmp/native_guest_game.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace oxrmp::managed_party_radar {
// Relative horizontal party indicator, not a local map, path finder, collision
// query or new gameplay authority. Coordinates are observed in centimetres.
constexpr double range_m=40.;
// A current visual serial rank includes our own grant even though its body
// is not rendered as a remote dot. Rank within the complete validated scene
// before clipping by world bounds, not packet arrival order or a nickname.
template<class Rows> unsigned companion_rank(std::uint64_t own,const Rows& others,std::uint64_t visual) noexcept {
    unsigned rank=1u+unsigned(own<visual);
    for(const auto& row:others)if(row.visual<visual)++rank;
    return rank;
}
// Horizontal range governs the 2D ring. The legend reports straight-line
// distance. Height hints mean relative elevation, not a guessed storey:
// suppress small steps on Zaton and retain the sign on stacked decks.
constexpr double elevation_hint_m=2.5;
struct Point {float x{},y{};double metres{};bool beyond{};double height_m{},distance_m{};};
inline const char* elevation_hint(const Point& point) noexcept {
    return point.height_m>=elevation_hint_m?"^":point.height_m<=-elevation_hint_m?"v":"";
}
// Truncate only the optional nickname. Preserve role, relative elevation and
// distance on crowded legends. Fit uses the installed font / encoding.
template<class Width,class Fit> std::string legend(std::string role,std::string_view nickname,
        const std::string& range,float pixels,Width measure,Fit fit) {
    const auto essentials=role+" "+range;
    if(measure(essentials)>pixels)return measure(role)<=pixels?role:std::string{};
    if(nickname.empty())return essentials;
    const auto budget=pixels-measure(role+"  "+range);
    if(budget<=0.f)return essentials;
    const auto shortened=fit(nickname,budget);
    if(shortened.empty()||shortened=="...")return essentials;
    auto full=role+" "+shortened+" "+range;
    return measure(full)<=pixels?full:essentials;
}
inline Point project(const std::array<std::int32_t,3>& from,std::int16_t yaw,
                     const std::array<std::int32_t,3>& to) noexcept {
    constexpr double rad=3.14159265358979323846/18000.;
    const double dx=(double(to[0])-from[0])*.01,dz=(double(to[2])-from[2])*.01;
    const double dy=(double(to[1])-from[1])*.01;
    const double angle=double(yaw)*rad,dist=std::hypot(dx,dz);
    const double divisor=std::max(range_m,dist);
    return {float((dx*std::cos(angle)-dz*std::sin(angle))/divisor),
            float(-(dx*std::sin(angle)+dz*std::cos(angle))/divisor),dist,dist>range_m,dy,std::hypot(dist,dy)};
}
}

#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp {
// An observation of the host's shelter TASK, never a global radiation or "safe" flag.
enum class ShelterPhase : std::uint8_t { none, unlocated, target };
struct ShelterGuide {
    ShelterPhase phase=ShelterPhase::none;
    std::array<std::int32_t,3> point{}; // centimeters, never a guest engine ID
    bool operator==(const ShelterGuide& other)const noexcept {return phase==other.phase&&point==other.point;}
};
constexpr std::int32_t shelter_coord_limit=100000000;
inline bool valid_shelter(const ShelterGuide& guide) noexcept {
    if(guide.phase==ShelterPhase::target){
        for(const auto x:guide.point)if(x < -shelter_coord_limit || x > shelter_coord_limit)return false;
        return true;
    }
    return (guide.phase==ShelterPhase::none||guide.phase==ShelterPhase::unlocated)&&
           guide.point==std::array<std::int32_t,3>{};
}
inline std::optional<std::array<std::int32_t,3>> shelter_position(float x,float y,float z) noexcept {
    std::array<std::int32_t,3> point{};unsigned i=0;
    for(const double m:{x,y,z}){
        if(!std::isfinite(m)||std::abs(m)>shelter_coord_limit/100.)return {};
        point[i++]=static_cast<std::int32_t>(std::llround(m*100.));
    }
    return point;
}
inline std::optional<unsigned> shelter_distance(const ShelterGuide& guide,float x,float y,float z) noexcept {
    if(guide.phase!=ShelterPhase::target||!valid_shelter(guide))return {};
    const auto actor=shelter_position(x,y,z);if(!actor)return {};
    double squared=0;
    for(unsigned i=0;i<3;++i){const double dx=(double((*actor)[i])-guide.point[i])*.01;squared+=dx*dx;}
    return static_cast<unsigned>(std::lround(std::sqrt(squared)));
}
}

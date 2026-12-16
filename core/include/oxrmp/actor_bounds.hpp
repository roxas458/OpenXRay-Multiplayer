#pragma once
#include "oxrmp/motion.hpp"
#include <array>
#include <cmath>
namespace oxrmp {
// A query-only upright cylinder; does not push, damage or move any game object.
struct ActorBounds {
    std::array<float,3> feet{};
    float radius=0.35f;
    float height=1.8f;
    bool valid() const noexcept {
        return std::isfinite(feet[0]) && std::isfinite(feet[1]) && std::isfinite(feet[2])
            && std::isfinite(radius) && std::isfinite(height) && radius>0 && height>=2.f*radius;
    }
    std::array<float,3> center() const noexcept { return {feet[0],feet[1]+height*0.5f,feet[2]}; }
    float enclosing_radius() const noexcept {
        return std::hypot(radius,height*0.5f);
    }
    bool overlaps(const ActorBounds& other) const noexcept {
        if(!valid() || !other.valid()) return false;
        const double dx=double(feet[0])-other.feet[0], dz=double(feet[2])-other.feet[2];
        const double sum=double(radius)+other.radius;
        return dx*dx+dz*dz<sum*sum && double(feet[1])<double(other.feet[1])+other.height
            && double(other.feet[1])<double(feet[1])+height;
    }
};
inline ActorBounds bounds_for(std::array<float,3> feet,Motion motion) noexcept {
    return {feet,0.35f,motion==Motion::crouch_idle||motion==Motion::crouch_walk?1.15f:1.8f};
}
}

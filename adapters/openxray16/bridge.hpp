#pragma once
#include <cstdint>
#include <vector>
#include <array>
#include "oxrmp/protocol.hpp"
namespace oxrmp::native {
using Logger=void(*)(const char*);
void tick(Logger,const char* level,const float* position,const float* look,float body_x,float body_z,Motion motion,Direction direction,bool moving,const char* model,const Equipment& equipment,float health) noexcept;
struct RemoteView {
    std::uint64_t id;
    std::array<float,3> position,look;
    bool moving;
    float body_yaw;
    Motion motion;
    Direction direction;
    std::uint64_t appearance;
    Equipment equipment;
    std::uint16_t health;
    Action action;
};
std::vector<RemoteView> visible();
void stop() noexcept;
}

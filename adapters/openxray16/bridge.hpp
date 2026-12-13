#pragma once
#include <cstdint>
#include <vector>
#include <array>
namespace oxrmp::native {
using Logger=void(*)(const char*);
void tick(Logger,const char* level,const float* position,const float* look) noexcept;
struct RemoteView {
    std::uint64_t id;
    std::array<float,3> position,look;
    bool moving;
};
std::vector<RemoteView> visible();
void stop() noexcept;
}

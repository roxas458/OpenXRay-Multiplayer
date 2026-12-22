#pragma once
#include <cstdint>
namespace oxrmp {
enum class Motion : std::uint8_t { idle, walk, run, sprint, crouch_idle, crouch_walk, jump, fall, landing, climb };
enum class Direction : std::uint8_t { forward, backward, left, right };
inline constexpr std::uint32_t wire_version=15;
inline constexpr double pi=3.14159265358979323846;
inline constexpr bool valid_motion(Motion motion,Direction direction) noexcept {
    return static_cast<unsigned>(motion)<=static_cast<unsigned>(Motion::climb)
        && static_cast<unsigned>(direction)<=static_cast<unsigned>(Direction::right);
}
}

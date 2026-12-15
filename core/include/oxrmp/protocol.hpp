#pragma once
#include "oxrmp/session.hpp"
#include "oxrmp/motion.hpp"
#include <vector>
#include <optional>
#include <array>
namespace oxrmp {
enum class Kind : std::uint8_t { hello=1, welcome=2, reject=3, joined=4, left=5, ready=6, pose=7 };
struct Pose {
    std::uint32_t sequence=0;
    std::array<std::int32_t,3> position{}; // centimeters
    std::array<std::int32_t,3> look{}; // direction, thousandths
    std::uint8_t moving=0;
    std::int16_t body_yaw=0; // signed centidegrees in [-18000,18000]
    Motion motion=Motion::idle;
    Direction direction=Direction::forward;
};
bool valid_pose(const Pose&);
struct Message {
    Kind kind;
    std::uint64_t id = 0;
    Profile profile{Game::custom,"","",1};
    Pose pose{};
};
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t max_packet = 280;
Bytes encode(const Message&);
std::optional<Message> decode(const std::uint8_t*, std::size_t);
}

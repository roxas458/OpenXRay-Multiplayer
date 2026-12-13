#pragma once
#include "oxrmp/session.hpp"
#include <vector>
#include <optional>
namespace oxrmp {
enum class Kind : std::uint8_t { hello=1, welcome=2, reject=3, joined=4, left=5, ready=6 };
struct Message {
    Kind kind;
    std::uint64_t id = 0;
    Profile profile{Game::custom,"","",1};
};
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t max_packet = 280;
Bytes encode(const Message&);
std::optional<Message> decode(const std::uint8_t*, std::size_t);
}

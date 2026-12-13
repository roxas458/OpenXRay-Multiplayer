#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_set>

namespace oxrmp {
enum class Game : std::uint8_t { shadow_of_chernobyl, clear_sky, call_of_pripyat, custom };
struct Profile {
    Game game;
    std::string adapter;
    std::string manifest;
    std::uint32_t protocol = 1;
};
enum class Admission { accepted, invalid, incompatible, duplicate, full };
class Session {
public:
    explicit Session(Profile profile, std::size_t capacity = 8);
    Admission join(std::uint64_t player, const Profile& profile);
    bool leave(std::uint64_t player);
    std::size_t size() const noexcept { return players_.size(); }
private:
    Profile profile_;
    std::size_t capacity_;
    std::unordered_set<std::uint64_t> players_;
};
}

#include "oxrmp/party_profile.hpp"
#include "oxrmp/session.hpp"
#include <stdexcept>
#include <utility>
namespace oxrmp {
namespace {
bool valid(const Profile& p) {
    return (!party_profile::reserved(p.manifest)||party_profile::is_campaign(p))
        && static_cast<unsigned>(p.game) <= static_cast<unsigned>(Game::custom)
        && p.protocol != 0 && !p.adapter.empty() && p.adapter.size() <= 128
        && !p.manifest.empty() && p.manifest.size() <= 128;
}
}
Session::Session(Profile profile, std::size_t capacity)
    : profile_(std::move(profile)), capacity_(capacity) {
    if (!valid(profile_) || capacity_ == 0 || capacity_ > 8)
        throw std::invalid_argument("invalid session configuration");
}
Admission Session::join(std::uint64_t player, const Profile& p) {
    if (player == 0 || !valid(p)) return Admission::invalid;
    if (p.game != profile_.game || p.adapter != profile_.adapter
        || p.manifest != profile_.manifest || p.protocol != profile_.protocol)
        return Admission::incompatible;
    if (players_.count(player)) return Admission::duplicate;
    if (players_.size() >= capacity_) return Admission::full;
    players_.insert(player);
    return Admission::accepted;
}
bool Session::leave(std::uint64_t player) { return players_.erase(player) != 0; }
}

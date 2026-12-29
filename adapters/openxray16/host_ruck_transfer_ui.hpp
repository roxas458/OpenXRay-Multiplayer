#pragma once
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include <cstdint>
#include <vector>
#include <string>
#include <optional>
class CInventoryItem;
namespace oxrmp::host_transfer_ui {
// Actual live native role and bag marks, retained only by the stock menu
// on this host's main thread. Numeric peer alone never selects a recipient.
// Slot and optional name are actual authenticated display metadata; the
// peer and two live native marks still identify the real mutation owner.
struct Target{std::uint64_t peer{};lifetime::Mark role,bag;personal::Kind kind{};std::uint8_t slot{};std::string nickname;std::optional<personal::OutfitSection> outfit{};std::optional<personal::Item> weapon{},ammo{};};
std::vector<Target> targets(CInventoryItem&)noexcept;
bool stage(CInventoryItem&,const Target&,std::uint64_t item_cookie,bool russian)noexcept;
}

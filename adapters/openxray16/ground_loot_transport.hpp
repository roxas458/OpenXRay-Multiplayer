#pragma once
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/native_ground_scene.hpp"
namespace oxrmp::native {
std::uint32_t ground_generation() noexcept; // zero outside ready shared campaign or during recovery
inline bool ground_enabled() noexcept { return ground_generation()!=0; }
bool ground_publish(const ground_loot::List& full_snapshot);
std::vector<std::array<std::int32_t,3>> native_ground_interests();
bool publish_native_ground_scene(const native_ground_scene::Rows& actual);
std::vector<ground_loot::OwnedDrop> ground_peers();
}

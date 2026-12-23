#pragma once
#include <cstdint>
// Small hook for stock inline registry code; carries no peer IDs or engine pointers beyond the call.
namespace oxrmp::origin {
void registry_gone(const void* registry) noexcept;
void scene_gone(std::uint16_t local_id) noexcept;
void removed(const void* registry,std::uint16_t local_id) noexcept;
}

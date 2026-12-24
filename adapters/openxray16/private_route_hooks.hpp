#pragma once
#include "private_route_run.hpp"
#include "pending_inventory_startup.hpp"
namespace oxrmp::private_route_native {
// Actual stock load/new writer hooks. Absent transaction is legacy/ordinary.
// A mismatched expected arrival refuses the loaded-key witness but does not
// claim to prevent an independently requested ordinary native load.
bool load_input(const char* slot,const void* bytes,std::size_t n,bool tagged) noexcept;
bool loaded_checkpoint(const std::optional<pending_inventory::LoadedCheckpoint>& actual,
    const char* level_name,std::uint32_t graph,std::uint32_t node) noexcept;
std::optional<personal_checkpoint_native::Capture> capture_for_writer() noexcept;
void invalidate() noexcept;
void scene_birth(const void* scene) noexcept;
void scene_teardown(const void* scene,bool retiring) noexcept;
}

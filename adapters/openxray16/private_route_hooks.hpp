#pragma once
#include "private_route_run.hpp"
#include "pending_inventory_startup.hpp"
namespace oxrmp::private_route_native {
// Actual stock load/new writer hooks. Absent transaction or unrelated slot
// is legacy/ordinary. One exact accepted replacement scene receives the
// existing verified exclusive writer allocation instead of reopening disk.
bool requires_arrival_pin(const char* slot) noexcept;
party_disk::Pinned loading_image(const char* slot) noexcept;
bool arrival_input_consumed(const char* slot) noexcept;
void abandon_arrival_input() noexcept; // actual failed reader or genuine new game
bool load_input(const char* slot,const void* bytes,std::size_t n,bool tagged) noexcept;
bool loaded_checkpoint(const std::optional<pending_inventory::LoadedCheckpoint>& actual,
    const char* level_name,std::uint32_t graph,std::uint32_t node) noexcept;
std::optional<personal_checkpoint_native::Capture> capture_for_writer() noexcept;
// The exact loaded destination scene can generate a single new common
// writer, after its private arrival group and native graph were verified.
bool arrival_rejoin_waiting() noexcept;
// Separate launcherless, no-physical-member route receipt and writer.
bool menu_rejoin_waiting() noexcept;
bool menu_rejoin_expired(std::uint64_t) noexcept;
std::optional<std::string> prepare_menu_rejoin(std::uint32_t) noexcept;
bool menu_rejoin_writing() noexcept;
bool enter_menu_rejoin_writer(const char*) noexcept;
bool menu_rejoin_entered() noexcept;
void finish_menu_rejoin() noexcept;
std::optional<std::string> prepare_arrival_rejoin(std::uint32_t generation) noexcept;
bool enter_arrival_rejoin_writer(const char* local_slot) noexcept;
bool arrival_rejoin_entered() noexcept;
void finish_arrival_rejoin() noexcept;
void invalidate() noexcept;
void scene_birth(const void* scene) noexcept;
std::uint64_t scene_serial(const void* scene) noexcept;
void scene_teardown(const void* scene,bool retiring) noexcept;
}

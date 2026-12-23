#pragma once
// Role classification only; this deliberately grants no native network admission.
// A legacy OXRMP guest is a local SP server too, so its established behavior is unchanged.
namespace oxrmp::native_authority {
constexpr bool world_scripts(bool single,bool owns_native_server) noexcept { return !single || owns_native_server; }
constexpr bool single_task_update(bool single,bool owns_native_server) noexcept { return single && owns_native_server; }
constexpr bool legacy_overlay(bool single,bool owns_native_server) noexcept { return single && owns_native_server; }
constexpr bool single_clock_write(bool owns_native_server) noexcept { return owns_native_server; }
}

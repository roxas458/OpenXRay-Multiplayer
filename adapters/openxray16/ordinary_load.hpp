#pragma once
namespace oxrmp::native {
// In-process hooks, never dispatched from a network packet. A stock untagged QuickLoad
// replaces the actor's world without necessarily destroying CLevel or changing its map.
void ordinary_load_begin() noexcept;
void ordinary_load_verified() noexcept;
void ordinary_load_actor(bool matches_native_world) noexcept;
bool ordinary_host_pending() noexcept;
}

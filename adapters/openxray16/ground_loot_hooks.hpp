#pragma once
#include <cstdint>
namespace oxrmp::ground_native {
// Notification after the real local actor successfully detached the item.
// Never initiate/replay an engine ownership or spawn event from a packet.
void owner_drop(std::uint16_t local) noexcept;
void gone(std::uint16_t local) noexcept;
}

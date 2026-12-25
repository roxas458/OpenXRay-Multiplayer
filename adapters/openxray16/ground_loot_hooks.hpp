#pragma once
#include <cstdint>
#include <optional>
#include "oxrmp/local_lifetime.hpp"
class CGameObject;class CSE_Abstract;
namespace oxrmp::ground_native {
// Notification after the real local actor successfully detached the item.
// Never initiate/replay an engine ownership or spawn event from a packet.
void owner_drop(std::uint16_t local) noexcept;
// Only after a real stock world drop has finished. The supplied non-owning
// birth must be owned by the independent world item, not by a client session.
std::optional<std::uint32_t> managed_drop(CGameObject&,CSE_Abstract&,lifetime::Mark independent_world_birth) noexcept;
// Resolves only previously admitted exact public stock ownership. No item or
// simulated counterpart is ever spawned, transferred or picked up here.
std::optional<std::uint16_t> managed_item(std::uint32_t token,const lifetime::Mark& independent_world_birth) noexcept;
bool managed_gone(std::uint32_t token,const lifetime::Mark& independent_world_birth) noexcept;
void gone(std::uint16_t local) noexcept;
}

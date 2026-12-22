#pragma once
#include "oxrmp/handoff_wire.hpp"
#include <optional>
namespace oxrmp::native {
struct HandoffLocal {std::uint16_t local{}; handoff_wire::Packet p{};};
bool handoff_enabled() noexcept;
bool handoff_offer(std::uint64_t target,std::uint16_t local,handoff::Section type,std::uint32_t condition,std::uint8_t remaining,std::uint8_t maximum,bool ru);
std::uint64_t handoff_watch_item(std::uint16_t local) noexcept;
bool handoff_same_item(std::uint16_t local,std::uint64_t generation) noexcept;
bool handoff_answer(bool agree);
std::optional<HandoffLocal> handoff_recheck();
void handoff_validate(bool still_owned);
void handoff_locale(bool russian) noexcept;
void handoff_restore() noexcept;
}

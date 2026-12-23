#pragma once
#include "oxrmp/party_reserve.hpp"
namespace oxrmp::native {
bool shared_campaign() noexcept;
const std::string& campaign_manifest() noexcept;
bool publish_reserve(reserve::Counts);
std::optional<reserve::Counts> party_reserve();
void lost_reserve_item(std::uint16_t) noexcept;
}

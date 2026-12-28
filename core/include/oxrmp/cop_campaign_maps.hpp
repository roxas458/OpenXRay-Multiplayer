#pragma once
#include <array>
#include <string_view>

namespace oxrmp::cop_campaign_maps {
// Canonical, case-sensitive OpenXRay adapter IDs for the CoP campaign route.
// These names select candidates only; they prove neither local mounted assets
// nor identity/ownership of a save, scene, member or travel transaction.
inline constexpr std::string_view prefix = "openxray16:";
inline constexpr std::array<std::string_view,5> adapters{
    "openxray16:zaton", "openxray16:jupiter", "openxray16:jupiter_underground", "openxray16:pripyat", "openxray16:labx8"
};
// Only called on our static, null-terminated literals.
constexpr std::string_view name_of(std::string_view adapter) noexcept {
    return adapter.size() > prefix.size() && adapter.substr(0,prefix.size()) == prefix
        ? adapter.substr(prefix.size()) : std::string_view{};
}
constexpr bool has_adapter(std::string_view candidate) noexcept {
    for (auto adapter : adapters) if (candidate == adapter) return true;
    return false;
}
constexpr bool has_name(std::string_view candidate) noexcept {
    for (auto adapter : adapters) if (candidate == name_of(adapter)) return true;
    return false;
}
}

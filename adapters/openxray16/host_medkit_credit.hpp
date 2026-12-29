#pragma once
#include "managed_world_drop.hpp"
#include <chrono>
#include <memory>
#include <optional>
class CActor;
namespace oxrmp::ground_native {
enum class HostCreditStatus{denied,waiting,credited,recovery};
struct HostCreditPlan{
    const void* scene{};const void* server{};const void* registry{};
    lifetime::Mark bag;personal::Kind kind{};
    std::shared_ptr<const managed_supply::world_pickup::HostRuck> before;
    std::optional<personal::Item> ammo; // complete audited private box row, no peer amount/NETID
    std::optional<personal::Item> gear; // exact private passive suit/Echo/carrier row and condition
};
struct HostCreditKey{
    HostCreditPlan plan;const void* entity{};std::uint16_t id{};
    std::chrono::steady_clock::time_point deadline{};
};
struct HostCreditBegin{HostCreditStatus status=HostCreditStatus::denied;std::optional<HostCreditKey> key;};
std::optional<HostCreditPlan> prepare_host_supply_credit(CActor& sender,lifetime::Mark bag,personal::Kind kind,const std::optional<personal::Item>& ammo={},const std::optional<personal::Item>& gear={}) noexcept;
HostCreditBegin begin_host_supply_credit(CActor& sender,const HostCreditPlan&) noexcept;
HostCreditStatus poll_host_supply_credit(const HostCreditKey&) noexcept;
bool finish_host_supply_credit(const HostCreditKey&) noexcept;
}

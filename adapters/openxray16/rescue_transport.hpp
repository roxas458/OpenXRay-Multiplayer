#pragma once
#include "oxrmp/rescue.hpp"
#include <utility>
#include <vector>
namespace oxrmp::native {
bool shared_campaign() noexcept;
bool rescue_send(std::uint64_t recipient,const RescueFrame&);
std::vector<std::pair<std::uint64_t,RescueFrame>> rescue_take();
void rescue_health(std::uint16_t observed);
}

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp::native_guest::orientation {
constexpr double rad=3.14159265358979323846/18000.;
struct Wire {std::int16_t yaw{},pitch{};};
struct Stock {float model_yaw{},torso_yaw{},torso_pitch{};};
// Wire movement uses +Z at yaw=0, +X at yaw=+90, +Y for positive
// pitch. Stock CActor::g_Orientate rotates by -model_yaw, and its
// first-eye camera Set(-torso_yaw,torso_pitch,0) uses a transposed
// quaternion basis (positive camera pitch looks down).
inline Stock to_stock(Wire w){
    const auto yaw=float(-w.yaw*rad),pitch=float(-w.pitch*rad);
    return {yaw,yaw,pitch};
}
inline std::optional<Wire> from_stock(Stock s){
    if(!std::isfinite(s.model_yaw)||!std::isfinite(s.torso_yaw)||!std::isfinite(s.torso_pitch)||
       std::abs(s.model_yaw)>3.14160f||std::abs(s.torso_yaw)>3.14160f||std::abs(s.torso_pitch)>1.55335f||
       std::abs(s.model_yaw-s.torso_yaw)>.00001f)return {};
    return Wire{std::int16_t(std::clamp(std::lround(-s.model_yaw/rad),-18000L,18000L)),
                std::int16_t(std::clamp(std::lround(-s.torso_pitch/rad),-8900L,8900L))};
}
}

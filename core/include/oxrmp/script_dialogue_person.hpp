#pragma once
#include <cstdint>
namespace oxrmp::script_dialogue {
// This is a closed identity dimension, never a substitute numeric ALife story id.
enum class Person : std::uint8_t { none, kovalsky };
inline constexpr char colonel[]="pri_a17_military_colonel_kovalski";
inline constexpr char greeting[]="pri_a17_military_base_commander_start";
inline constexpr char sentry[]="pri_a16_colonel_a21_about_sentry_dialog";
inline constexpr bool valid(std::uint32_t numeric,Person p)noexcept{
    return numeric==UINT32_MAX?p==Person::kovalsky:p==Person::none;
}
}

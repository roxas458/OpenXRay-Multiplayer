#pragma once
#include "oxrmp/native_guest_action.hpp"
#include <optional>
#include <string_view>
namespace oxrmp::native_quick_use {
using Verb=native_guest_action::Verb;
// The locally configured original slot_0..3 section is the authority for
// the button's meaning, not the host's shortcuts or a hard-coded slot index.
// Only existing original private native supply operations are supported.
inline constexpr std::optional<Verb> section(std::string_view value)noexcept{
    if(value=="medkit")return Verb::use_medkit;
    if(value=="bandage")return Verb::use_bandage;
    if(value=="antirad")return Verb::consume_antirad;
    if(value=="bread")return Verb::consume_bread;
    if(value=="kolbasa")return Verb::consume_sausage;
    if(value=="conserva")return Verb::consume_tin;
    return std::nullopt;
}
inline constexpr bool supported(Verb v)noexcept{return v==Verb::use_medkit||v==Verb::use_bandage||native_guest_action::consume_verb(v);}
}

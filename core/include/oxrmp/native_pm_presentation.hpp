#pragma once
#include <cstdint>
#include <tuple>

namespace oxrmp::native_pm_presentation {
// Value-only presentation of an already settled native PM action. Never
// accepted as an input, hit, ammo mutation, stock packet or resource path.
enum class Kind:std::uint8_t {none,fire,reload};
constexpr std::uint16_t lifetime_ms=3000,sound_ms=400;
struct Cue {
    std::uint64_t serial{},held_model{};
    Kind kind{};
    std::uint16_t age_ms{};
    bool empty_reload{};
    bool operator==(const Cue& b)const{return std::tie(serial,held_model,kind,age_ms,empty_reload)==std::tie(b.serial,b.held_model,b.kind,b.age_ms,b.empty_reload);}
};
inline bool valid(const Cue& c)noexcept{
    if(!c.serial)return !c.held_model&&c.kind==Kind::none&&!c.age_ms&&!c.empty_reload;
    return c.held_model&&(c.kind==Kind::fire||c.kind==Kind::reload)&&c.age_ms<lifetime_ms&&(!c.empty_reload||c.kind==Kind::reload);
}
struct Sample {Cue cue;std::uint64_t clip{};};
}

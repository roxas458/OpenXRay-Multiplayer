#pragma once
#include <cstdint>
#include <tuple>
#include "oxrmp/native_weapon_catalog.hpp"
#include "oxrmp/equipment.hpp"
#include "oxrmp/visual_overlay.hpp"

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
    native_weapon::Section section{}; // none is the unchanged original PM cue; Fort uses explicit stock identity
    bool operator==(const Cue& b)const{return std::tie(serial,held_model,kind,age_ms,empty_reload,section)==std::tie(b.serial,b.held_model,b.kind,b.age_ms,b.empty_reload,b.section);}
};
inline const char* stock_section(const Cue& c)noexcept{
    if(c.section==native_weapon::Section::none)return "wpn_pm";
    if(c.section==native_weapon::Section::pm||!native_weapon::private_spec(c.section))return nullptr;
    const auto* stock=native_weapon::find(c.section);return stock?stock->name:nullptr; // value-only rows are not AV permission
}
inline std::uint64_t held_section(const Cue& c)noexcept{const auto* name=stock_section(c);return name?section_id(name):0;}
inline std::optional<native_weapon::Section> section_from_held(std::uint64_t id)noexcept{
    if(id==section_id("wpn_pm"))return native_weapon::Section::none;
    for(const auto& spec:native_weapon::private_specs)if(spec.section!=native_weapon::Section::pm){
        const auto* stock=native_weapon::find(spec.section);if(stock&&id==section_id(stock->name))return spec.section;}
    return {};
}
inline bool valid(const Cue& c)noexcept{
    if(!c.serial)return !c.held_model&&c.kind==Kind::none&&!c.age_ms&&!c.empty_reload&&c.section==native_weapon::Section::none;
    return stock_section(c)&&c.held_model&&(c.kind==Kind::fire||c.kind==Kind::reload)&&c.age_ms<lifetime_ms&&(!c.empty_reload||c.kind==Kind::reload);
}
// Raw private inventory addon flags are zero, while a visible authored
// permanent scope is a real presence bit on the stock game held model.
// This fixed exception is closed to the explicitly owned original sections;
// arbitrary attachable modules or unsupported variants remain refused.
inline bool matches_visual_addons(const Cue& c,std::uint8_t actual)noexcept{
    if(!c.serial||!valid(c))return false;
    if(c.section==native_weapon::Section::none)return actual==0;
    const auto* stock=native_weapon::private_spec(c.section);
    if(!stock)return false;
    const bool fixed_scope=native_weapon::private_fixed_scope(c.section);
    return actual==(fixed_scope?1u:0u);
}
// Exact currently playing native torso phase; reserved for authenticated
// other-role presentation. The ordinary OV9 NPC lane remains independent.
inline bool valid_reload_phase(const Cue& cue,std::uint64_t clip,const std::optional<visual_overlay::ReloadPhase>& phase){
    return !phase||(valid(cue)&&cue.serial&&cue.kind==Kind::reload&&clip&&
        visual_overlay::valid(*phase)&&phase->total_ms<=3000&&phase->speed_milli>0);
}
struct Sample {Cue cue;std::uint64_t clip{};std::optional<visual_overlay::ReloadPhase> reload_phase{};};
}

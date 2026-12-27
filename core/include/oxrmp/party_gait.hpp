#pragma once
#include "oxrmp/motion.hpp"
#include <cstdint>
#include <string>
#include <optional>

namespace oxrmp::party_gait {
// Closed optional visual-only stock leg vocabulary. No arbitrary clip,
// movement command, animation event, or actor authority.
enum class Gait:std::uint8_t {unknown,standing_idle,crouch_idle,standing_walk,crouch_walk,
    standing_run,crouch_run,sprint,standing_air,crouch_air};
inline bool crouched(Gait g)noexcept{return g==Gait::crouch_idle||g==Gait::crouch_walk||g==Gait::crouch_run||g==Gait::crouch_air;}
inline bool airborne(Gait g)noexcept{return g==Gait::standing_air||g==Gait::crouch_air;}
inline bool looping_move(Gait g)noexcept{return g==Gait::standing_walk||g==Gait::crouch_walk||
    g==Gait::standing_run||g==Gait::crouch_run||g==Gait::sprint;}
inline bool matches(Gait g,bool moving,Direction d)noexcept{
    if(g>Gait::crouch_air||d>Direction::right)return false;
    if(g==Gait::unknown||airborne(g))return true;
    if(g==Gait::sprint&&d!=Direction::forward)return false;
    return looping_move(g)==moving;
}
inline bool matches(Gait g,bool moving,Direction d,bool crouch,bool low,bool grounded,bool wall)noexcept{
    return matches(g,moving,d)&&(g==Gait::unknown||(crouched(g)==crouch&&
        airborne(g)==(!grounded&&!wall)&&(!low||g!=Gait::crouch_run)&&(g!=Gait::sprint||grounded)));
}
inline std::string cycle_name(Gait g,Direction d){
    if(g==Gait::unknown||g>Gait::crouch_air||d>Direction::right)return {};
    if(g==Gait::sprint)return d==Direction::forward?"norm_escape_00":"";
    std::string name=crouched(g)?"cr":"norm";
    if(airborne(g))return name+"_jump_idle";
    if(!looping_move(g))return name+"_idle_0";
    name+=(g==Gait::standing_run||g==Gait::crouch_run)?"_run_":"_walk_";
    name+=d==Direction::backward?"back":d==Direction::left?"ls":d==Direction::right?"rs":"fwd";
    return name+"_0";
}
// Actual ordinary torso loop, independently observed from the actual
// privately owned active item and native torso CBlend. True zoom/finite
// paid attacks and reloads retain their existing separate action channel.
enum class Hold:std::uint8_t {unknown,empty,idle,walk,run,sprint};
struct Torso {
    Hold hold=Hold::unknown;std::uint8_t slot{};bool crouch{};
    bool operator==(const Torso& b)const noexcept{return hold==b.hold&&slot==b.slot&&crouch==b.crouch;}
    bool operator!=(const Torso& b)const noexcept{return !(*this==b);}
};
inline bool valid(Torso t)noexcept{
    if(t.hold>Hold::sprint||t.slot>13)return false;
    if(t.hold==Hold::unknown)return !t.slot&&!t.crouch;
    if(t.hold==Hold::empty)return !t.slot;
    return t.slot&&(t.hold!=Hold::sprint||!t.crouch);
}
inline std::uint8_t pack(Torso t)noexcept{return std::uint8_t((t.slot<<4)|(t.crouch?8u:0u)|unsigned(t.hold));}
inline std::optional<Torso> unpack(std::uint8_t word)noexcept{
    const Torso t{Hold(word&7u),std::uint8_t(word>>4),bool(word&8u)};
    return valid(t)?std::optional<Torso>(t):std::nullopt;
}
inline std::string torso_name(Torso t){
    if(!valid(t)||t.hold==Hold::unknown)return {};
    const auto* suffix=t.hold==Hold::empty?"_aim_0":t.hold==Hold::idle?"_aim_1":
        t.hold==Hold::walk?"_aim_2":t.hold==Hold::run?"_aim_3":"_escape_0";
    return std::string(t.crouch?"cr":"norm")+"_torso_"+std::to_string(t.slot)+suffix;
}
}

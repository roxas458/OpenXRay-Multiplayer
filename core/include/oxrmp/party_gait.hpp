#pragma once
#include "oxrmp/motion.hpp"
#include <cstdint>
#include <string>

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
}

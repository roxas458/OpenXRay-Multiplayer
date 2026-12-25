#pragma once
#include "oxrmp/visual_overlay.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <tuple>
#include <string>

namespace oxrmp::stock_weapon_animation {
// Actual native HUD animation group, not an inventory slot or a network
// animation string. These finite labels follow pinned STorsoWpn::Create.
enum class Phase:std::uint8_t {other,idle,fire,fire2,reload};
enum class HoldMotion:std::uint8_t {idle,walk,run,sprint};
struct State{
    unsigned slot{};bool crouch{},zoom{},knife{},ordinary_stance=true;
    Phase phase=Phase::other;unsigned reload_phase{}; // actual stock three-phase reload index, 0 for ordinary reload
    bool operator==(const State& s)const{return std::tie(slot,crouch,zoom,knife,ordinary_stance,phase,reload_phase)==
        std::tie(s.slot,s.crouch,s.zoom,s.knife,s.ordinary_stance,s.phase,s.reload_phase);}
};
inline bool valid(const State& s){
    return s.slot>=1&&s.slot<=13&&s.phase<=Phase::reload&&s.reload_phase<=2&&
        (s.phase==Phase::reload||!s.reload_phase);
}
inline std::string prefix(const State& s,const char* part){
    return std::string(s.crouch?"cr":"norm")+"_"+part+"_"+std::to_string(s.slot);
}
inline std::string hold_name(const State& s,HoldMotion gait){
    if(!valid(s)||!s.ordinary_stance||gait>HoldMotion::sprint)return {};
    const auto* suffix=s.zoom&&!s.knife?"_aim_0":gait==HoldMotion::walk?"_aim_2":
        gait==HoldMotion::run?"_aim_3":gait==HoldMotion::sprint?"_escape_0":"_aim_1";
    return prefix(s,"torso")+suffix;
}
// Only match an already active actual clip. A weapon state by itself does
// not mint an animation event. The knife branch permits the two stock
// movement-dependent variants of the same actual attack state.
using Names=std::array<std::string,2>;
inline Names action_names(const State& s,visual_overlay::Kind kind){
    using K=visual_overlay::Kind;Names out{};
    if(!valid(s)||!s.ordinary_stance)return out;
    if(kind==K::aim&&s.phase==Phase::idle&&s.zoom&&!s.knife)out[0]=prefix(s,"torso")+"_aim_0";
    if(kind==K::fire&&(s.phase==Phase::fire||s.phase==Phase::fire2)){
        if(s.knife){
            out[0]=prefix(s,"all")+(s.phase==Phase::fire?"_attack_0":"_attack_1");
            out[1]=prefix(s,"torso")+(s.phase==Phase::fire?"_attack_0":"_attack_1");
        }else out[0]=prefix(s,"torso")+(s.zoom?"_attack_0":"_attack_1");
    }
    if(kind==K::reload&&s.phase==Phase::reload)out[0]=prefix(s,"torso")+"_reload_"+std::to_string(s.reload_phase);
    return out;
}
inline bool matches(const Names& names,std::string_view actual){
    const auto normalized=visual_overlay::clip_name(actual);
    return !normalized.empty()&&std::any_of(names.begin(),names.end(),[&](const std::string& n){return !n.empty()&&n==normalized;});
}
}

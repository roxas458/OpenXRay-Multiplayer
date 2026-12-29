#pragma once
#include "oxrmp/native_guest_action.hpp"
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_native_inventory.hpp"
#include "oxrmp/native_solved_body.hpp"

// Detached first-eye presentation only. The caller must independently verify
// the same authenticated owner, freshness and the post-mutation OH request.
namespace oxrmp::remote_native_held_hud {
namespace na=native_guest_action;namespace rb=remote_native_bag;
// A known signed native locomotion state permits the ordinary stock HUD
// through sprint/airborne movement. Legacy unknown keeps the previous
// conservative grounded-only display. This never grants a gameplay action.
inline bool has_native_motion(const native_solved_body::Sample& s)noexcept{
    return native_solved_body::valid_hud_motion(s)&&s.hud_motion!=native_solved_body::HudMotion::unknown;
}
inline bool motion_current(const native_solved_body::Sample& s)noexcept{
    return s.body.health&&native_solved_body::valid_hud_motion(s)&&(has_native_motion(s)||(s.grounded&&!s.jumping));
}
inline bool sprinting(const native_solved_body::Sample& s)noexcept{
    return has_native_motion(s)&&s.hud_motion==native_solved_body::HudMotion::sprint;
}
inline bool moving(const native_solved_body::Sample& s)noexcept{
    return has_native_motion(s)?s.hud_motion==native_solved_body::HudMotion::moving:s.moving;
}
enum class Arms { unarmored, novice, sunrise };
enum class ActionKind { reload, discharge };
using Clock=std::chrono::steady_clock;
constexpr auto start_window=std::chrono::milliseconds(400);
constexpr auto action_window=std::chrono::seconds(9);
struct Action {
    ActionKind kind;na::WeaponState before,after;native_guest_role::Frame ack;
    std::uint32_t ordinal{};Clock::time_point at{};
};
struct Held { na::WeaponState weapon;Arms arms;std::optional<Action> action{}; };
inline bool same_weapon(const na::WeaponState& a,const na::WeaponState& b){
    return a.known==b.known&&a.present==b.present&&a.hand==b.hand&&a.rounds==b.rounds&&
        a.reserve==b.reserve&&a.section==b.section&&a.capacity==b.capacity&&a.owned==b.owned&&
        a.selected==b.selected&&na::same_reserves(a,b)&&a.fire_mode==b.fire_mode;
}
// A finite animation may only originate in an already settled OI action.
// Mouse/key input, speculative state, a timeout and an idle subscription
// have no native animation receipt. No new transport command is introduced.
inline std::optional<Action> action_receipt(const na::Request& req,const na::Receipt& reply,
        const na::Outcome& before,Clock::time_point now){
    namespace ri=remote_native_inventory;
    if(!req.ordinal||reply.value.status!=na::Status::applied||
       !ri::follows(req,reply,before)||!before.jacket_known||before.jacket_active||
       !reply.value.jacket_known||reply.value.jacket_active||before.echo_active||reply.value.echo_active||
       !before.weapon.hand||!reply.value.weapon.hand)return {};
    if(req.verb==na::Verb::reload_pm&&reply.value.weapon.rounds>before.weapon.rounds)
        return Action{ActionKind::reload,before.weapon,reply.value.weapon,reply.ack,req.ordinal,now};
    if(req.verb==na::Verb::fire_pm_flight&&reply.value.native_discharge&&
       unsigned(reply.value.weapon.rounds)+1u==before.weapon.rounds)
        return Action{ActionKind::discharge,before.weapon,reply.value.weapon,reply.ack,req.ordinal,now};
    return {};
}
inline bool same_action(const Action& a,const Action& b){
    return a.ordinal==b.ordinal&&native_guest_role::same_owner(a.ack.scope,b.ack.scope)&&a.ack.solved.role==b.ack.solved.role;
}
inline bool current(const Action& a,const native_guest_role::Frame& ack,const na::WeaponState& weapon,Clock::time_point now){
    return a.ordinal&&now>=a.at&&now-a.at<action_window&&rb::follows(a.ack,ack)&&same_weapon(a.after,weapon);
}
inline std::optional<Held> project(const na::Outcome& actual,const rb::Image* bag,const Action* applied=nullptr){
    const auto& w=actual.weapon;
    if(!na::valid(actual)||(actual.status!=na::Status::idle&&
       (!applied||actual.status!=na::Status::applied||actual.jacket_active))||!actual.inventory_known||
       !actual.jacket_known||(!applied&&actual.native_discharge)||actual.echo_active||!w.known||!w.present||!w.hand)return {};
    if(applied&&!same_weapon(applied->after,w))return {};
    const auto section=w.section==native_weapon::Section::none?native_weapon::Section::pm:w.section;
    if(!native_weapon::private_spec(section))return {};
    if(!actual.jacket_active)return Held{w,Arms::unarmored,applied?std::optional<Action>{*applied}:std::nullopt};
    if(!actual.jacket_carried||!w.reserves_known||!bag||!rb::valid(*bag)||!bag->outfit||!bag->hand||bag->detector)return {};
    // The existing OH host source is a complete actual native child census.
    // The independent OI summary alone does NOT distinguish the outfit types.
    personal::State s;s.money=bag->money;s.items=bag->rows;
    s.hand=bag->hand;s.outfit=bag->outfit;s.detector=bag->detector;s.belt=bag->belt;
    const auto observed=na::weapon_state(s);
    if(!observed||!same_weapon(w,*observed))return {};
    const auto row=std::find_if(bag->rows.begin(),bag->rows.end(),[&](const auto& r){return r.id==bag->outfit;});
    if(row==bag->rows.end()||row->kind!=personal::Kind::jacket||!personal::condition_value(*row)||
       std::count_if(bag->rows.begin(),bag->rows.end(),[](const auto& r){return r.kind==personal::Kind::jacket;})!=1)return {};
    if(!row->native_outfit)return Held{w,Arms::novice}; // exact historical novice row
    if(*row->native_outfit==personal::OutfitSection::sunrise)return Held{w,Arms::sunrise};
    return {};
}
}

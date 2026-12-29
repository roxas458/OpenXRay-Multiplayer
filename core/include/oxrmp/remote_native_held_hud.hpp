#pragma once
#include "oxrmp/native_guest_action.hpp"
#include "oxrmp/remote_native_bag.hpp"

// Detached first-eye presentation only. The caller must independently verify
// the same authenticated owner, freshness and the post-mutation OH request.
namespace oxrmp::remote_native_held_hud {
namespace na=native_guest_action;namespace rb=remote_native_bag;
enum class Arms { unarmored, novice, sunrise };
struct Held { na::WeaponState weapon;Arms arms; };
inline bool same_weapon(const na::WeaponState& a,const na::WeaponState& b){
    return a.known==b.known&&a.present==b.present&&a.hand==b.hand&&a.rounds==b.rounds&&
        a.reserve==b.reserve&&a.section==b.section&&a.capacity==b.capacity&&a.owned==b.owned&&
        a.selected==b.selected&&na::same_reserves(a,b)&&a.fire_mode==b.fire_mode;
}
inline std::optional<Held> project(const na::Outcome& actual,const rb::Image* bag){
    const auto& w=actual.weapon;
    if(!na::valid(actual)||actual.status!=na::Status::idle||!actual.inventory_known||
       !actual.jacket_known||actual.native_discharge||actual.echo_active||!w.known||!w.present||!w.hand)return {};
    const auto section=w.section==native_weapon::Section::none?native_weapon::Section::pm:w.section;
    if(!native_weapon::private_spec(section))return {};
    if(!actual.jacket_active)return Held{w,Arms::unarmored};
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

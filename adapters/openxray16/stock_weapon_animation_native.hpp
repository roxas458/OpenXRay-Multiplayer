#pragma once
#include "stock_weapon_animation.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "Weapon.h"
#include "Include/xrRender/RenderVisual.h"
#include <cstring>

namespace oxrmp::stock_weapon_animation {
inline std::uint64_t actual_held_model(const CWeapon& weapon){
    const auto* section=weapon.cNameSect().c_str();
    if(!section||!weapon.Visual()||!pSettings||!pSettings->section_exist(section)||!pSettings->line_exist(section,"visual")||
       FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return 0;
    const auto name=weapon.cNameVisual();const auto* local=pSettings->r_string(section,"visual");
    const auto actual=normalize_model(name.c_str()?name.c_str():"");
    if(actual.empty()||actual!=normalize_model(local?local:""))return 0;
    string_path file;if(!FS.exist(file,"$game_meshes$",(actual+".ogf").c_str()))return 0;
    return model_id(actual);
}
// Actual stock actor's current Inventory slot and loaded CWeapon animation
// group. No setter, generic animation/weapon callback, or peer data.
struct Actual {
    State state;std::uint64_t held{},model{};std::uint8_t addons{};bool visible{};std::uint16_t native_item{};
    bool operator==(const Actual& x)const{return std::tie(state,held,model,addons,visible,native_item)==
        std::tie(x.state,x.held,x.model,x.addons,x.visible,x.native_item);}
};
inline std::optional<Actual> actor_item(const CActor& actor,const CInventoryItem& expected){
    const auto& inv=actor.inventory();const auto slot=inv.GetActiveSlot();
    if(inv.GetOwner()!=static_cast<const CInventoryOwner*>(&actor)||slot==NO_ACTIVE_SLOT||slot>inv.LastSlot()||
       expected.CurrSlot()!=slot||expected.CurrPlace()!=eItemPlaceSlot||expected.m_pInventory!=&inv||
       inv.ActiveItem()!=&expected||std::count(inv.m_all.begin(),inv.m_all.end(),&expected)!=1)return {};
    // The pinned accessor animation_slot() is non-const but only reads the
    // loaded HUD item's field; ActiveItem returns the actual mutable object.
    auto* weapon=dynamic_cast<CWeapon*>(inv.ActiveItem());if(!weapon||static_cast<const CInventoryItem*>(weapon)!=&expected)return {};
    const auto& object=expected.object();
    if(object.H_Parent()!=&actor||object.getDestroy()||!object.getReady()||object.ID()==UINT16_MAX)return {};
    const auto* section=weapon->cNameSect().c_str();const auto held=section?section_id(section):0;
    const auto group=weapon->animation_slot();if(!held||!pSettings||!pSettings->section_exist(section)||group<1||group>13)return {};
    if(pSettings->line_exist(section,"animation_slot")&&pSettings->r_u32(section,"animation_slot")!=group)return {};
    const auto movement=actor.MovingState();
    State state{group,bool(movement&mcCrouch),weapon->IsZoomed(),slot==KNIFE_SLOT,!(movement&(mcClimb|mcSprint))};
    const auto phase=weapon->GetState();
    if(phase==CWeapon::eIdle)state.phase=Phase::idle;
    else if(phase==CWeapon::eFire)state.phase=Phase::fire;
    else if(phase==CWeapon::eFire2)state.phase=Phase::fire2;
    else if(phase==CWeapon::eReload){
        state.phase=Phase::reload;
        if(weapon->IsTriStateReload()){
            const auto part=weapon->GetReloadState();
            if(part==CWeapon::eSubstateReloadInProcess)state.reload_phase=1;
            else if(part==CWeapon::eSubstateReloadEnd)state.reload_phase=2;
            else if(part!=CWeapon::eSubstateReloadBegin)return {};
        }
    }
    if(!valid(state))return {};
    const bool visible=!weapon->IsHidden()&&!weapon->IsHiding();
    const auto model=visible?actual_held_model(*weapon):0;if(visible&&!model)return {};
    const auto addons=std::uint8_t((weapon->IsScopeAttached()?1u:0u)|(weapon->IsSilencerAttached()?2u:0u)|(weapon->IsGrenadeLauncherAttached()?4u:0u));
    return Actual{state,held,model,addons,visible,object.ID()};
}
}

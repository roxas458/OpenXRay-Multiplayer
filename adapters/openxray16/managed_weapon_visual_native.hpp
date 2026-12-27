#pragma once
#include "stock_weapon_animation_native.hpp"
#include "managed_stock_pm.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "Level.h"
#include "xrServer.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"

namespace oxrmp::managed_weapon_visual {
// Existing protected actor and genuine visible stock weapon only. A
// detached CSE, recipe, item token or declared section is never custody.
inline bool held_custody(const CActor& actor,const native_guest_actor::Observation& pose,const CInventoryItem& item){
    if(!g_pGameLevel||!Level().Server||actor.ID()!=pose.id||&actor==g_actor||actor.ID()==0||
       !Level().Objects.OXRMP_ExactHostParticipant(&actor)||Level().Objects.net_Find(actor.ID()))return false;
    const auto& inv=actor.inventory();const auto& object=item.object();const auto slot=inv.GetActiveSlot();
    if(slot==NO_ACTIVE_SLOT||slot>inv.LastSlot()||item.CurrSlot()!=slot||item.m_pInventory!=&inv||inv.ActiveItem()!=&item||object.H_Parent()!=&actor||!object.getReady()||object.getDestroy()||
       object.ID()==UINT16_MAX||Level().Objects.net_Find(object.ID())!=&object||
       std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||item.CurrPlace()!=eItemPlaceSlot)return false;
    auto& host=*Level().Server;
    const auto* se=dynamic_cast<const CSE_ALifeCreatureActor*>(host.ID_to_entity(actor.ID()));
    const auto* held=dynamic_cast<const CSE_ALifeItemWeapon*>(host.ID_to_entity(object.ID()));
    return se&&held&&se->ID==actor.ID()&&se->owner&&se->owner->ID.value()==pose.native_client&&se->owner->owner==se&&
        held->ID==object.ID()&&held->owner==se->owner&&held->ID_Parent==se->ID&&
        std::count(se->children.begin(),se->children.end(),held->ID)==1&&held->s_name.c_str()&&object.cNameSect().c_str()&&
        !std::strcmp(held->s_name.c_str(),object.cNameSect().c_str());
}
// Protected native PMs are deliberately not Ready/public objects. This
// distinct branch rechecks the SAME actual private slot, loaded local model
// and exact live CSE owner chain; never infer a visual from a profile row.
inline std::optional<stock_weapon_animation::Actual> private_pm(const CActor& actor,const native_guest_actor::Observation& pose,const CInventoryItem& item,bool* muzzle_ready=nullptr){
    const auto* pm=dynamic_cast<const managed_supply::LocalPM*>(&item);
    if(!pm||!g_pGameLevel||!Level().Server||actor.ID()!=pose.id||&actor==g_actor||actor.ID()==0||
       !Level().Objects.OXRMP_ExactHostParticipant(&actor)||Level().Objects.net_Find(actor.ID()))return {};
    const auto& inv=actor.inventory();const auto& object=item.object();
    const auto slot=pm->native_weapon_slot();
    if((slot!=INV_SLOT_2&&slot!=INV_SLOT_3)||item.BaseSlot()!=slot||inv.GetActiveSlot()!=slot||inv.GetNextActiveSlot()!=slot||item.CurrSlot()!=slot||
       item.CurrPlace()!=eItemPlaceSlot||inv.ActiveItem()!=&item||item.m_pInventory!=&inv||object.H_Parent()!=&actor||
       object.getReady()||object.getDestroy()||object.is_spawned()||object.getEnabled()||object.getVisible()||
       object.ID()==0||object.ID()==UINT16_MAX||Level().Objects.net_Find(object.ID())||
       std::count(inv.m_all.begin(),inv.m_all.end(),&item)!=1||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),&item))return {};
    auto& host=*Level().Server;
    const auto* se=dynamic_cast<const CSE_ALifeCreatureActor*>(host.ID_to_entity(actor.ID()));
    const auto* held=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(host.ID_to_entity(object.ID()));
    if(!(se&&held&&se->ID==actor.ID()&&se->owner&&se->owner->ID.value()==pose.native_client&&se->owner->owner==se&&
         held->ID==object.ID()&&held->owner==se->owner&&held->ID_Parent==se->ID&&
         std::count(se->children.begin(),se->children.end(),held->ID)==1&&pm->held_exact(*held)))return {};
    // The pinned animation_slot accessor is non-const but only reads the
    // actual locally loaded animation group; held_exact verifies its config.
    const auto group=const_cast<managed_supply::LocalPM*>(pm)->stock_weapon().animation_slot();
    const auto movement=actor.MovingState();
    stock_weapon_animation::State state{group,bool(movement&mcCrouch),false,false,!(movement&mcClimb),stock_weapon_animation::Phase::idle};
    const auto held_id=section_id(pm->stock_weapon().cNameSect().c_str());const auto model=stock_weapon_animation::actual_held_model(pm->stock_weapon());
    if(!held_id||!model||!stock_weapon_animation::valid(state))return {};
    if(muzzle_ready)*muzzle_ready=pm->native_muzzle_ready(actor,*held);
    const auto& weapon=pm->stock_weapon();
    const auto addons=std::uint8_t((weapon.IsScopeAttached()?1u:0u)|(weapon.IsSilencerAttached()?2u:0u)|(weapon.IsGrenadeLauncherAttached()?4u:0u));
    return stock_weapon_animation::Actual{state,held_id,model,addons,true,object.ID()};
}
struct Sample {
    std::optional<stock_weapon_animation::Actual> held;bool private_pm{},muzzle_ready{};
    bool operator==(const Sample& s)const{return held==s.held&&private_pm==s.private_pm;}
};
inline std::optional<Sample> sample(const CActor& actor,const native_guest_actor::Observation& pose,bool verify_muzzle=false){
    const auto& inv=actor.inventory();const auto slot=inv.GetActiveSlot();
    if(slot==NO_ACTIVE_SLOT)return Sample{};
    if(slot>inv.LastSlot())return {};
    const auto* item=inv.ActiveItem();
    if(!item)return Sample{}; // actual empty hand, never an item selector
    if(dynamic_cast<const managed_supply::LocalPM*>(item)){
        bool ready=false;const auto actual=private_pm(actor,pose,*item,verify_muzzle?&ready:nullptr);if(!actual)return {};
        return Sample{actual,true,ready};
    }
    if(!held_custody(actor,pose,*item))return {};
    const auto actual=stock_weapon_animation::actor_item(actor,*item);if(!actual)return {};
    return actual->visible?std::optional<Sample>(Sample{actual}):std::optional<Sample>(Sample{});
}
}

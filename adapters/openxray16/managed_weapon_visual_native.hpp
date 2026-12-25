#pragma once
#include "stock_weapon_animation_native.hpp"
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
struct Sample {std::optional<stock_weapon_animation::Actual> held;bool operator==(const Sample& s)const{return held==s.held;}};
inline std::optional<Sample> sample(const CActor& actor,const native_guest_actor::Observation& pose){
    const auto& inv=actor.inventory();const auto slot=inv.GetActiveSlot();
    if(slot==NO_ACTIVE_SLOT)return Sample{};
    if(slot>inv.LastSlot())return {};
    const auto* item=inv.ActiveItem();
    if(!item)return Sample{}; // actual empty hand, never an item selector
    if(!held_custody(actor,pose,*item))return {};
    const auto actual=stock_weapon_animation::actor_item(actor,*item);if(!actual)return {};
    return actual->visible?std::optional<Sample>(Sample{actual}):std::optional<Sample>(Sample{});
}
}

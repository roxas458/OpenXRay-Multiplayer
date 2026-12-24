#pragma once
#include "oxrmp/native_combat.hpp"
#include "visual_overlay_native.hpp"
#include "native_guest_host_runtime.hpp"
#include "pending_resident_actor.hpp"
#include "bridge.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "Actor.h"
#include "Level.h"
#include "xrServer.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include <cstring>
#endif

namespace oxrmp::native_combat_capture {
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
// Exact actual active-item custody, not receipt data from the guest. The
// current admitted managed actor is independently held by the native Registry
// visitor. Only stock native CSE child/owner plus real Inventory slot can show
// a held weapon. Detached CSE inventory or an unverified protected item row
// cannot stand in for a live world weapon/model.
inline bool held_custody(const CActor& actor,const native_guest_actor::Observation& pose,const CInventoryItem& item){
    if(!g_pGameLevel||!Level().Server||actor.ID()!=pose.id)return false;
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
inline std::optional<native_combat::ManagedSample> observe(const CActor& actor,const observer_control::Lease& lease,
    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
    namespace nc=native_combat;namespace vo=visual_overlay;
    // Bootstrap-only static body, no live gameplay role, cannot assert firing,
    // reload, damage or death. The Registry rechecks scope after the visitor.
    if(!admitted||!lease.alive()||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||actor.ID()!=pose.id||
       !actor.Visual()||!actor.g_Alive()||!pose.body.health||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
    const auto visual=actor.cNameVisual();const auto name=npc_scene::host_model(visual.c_str()?visual.c_str():"");
    string_path file;if(name.empty()||!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return {};
    const auto model=model_id(name);if(!model)return {};
    nc::ManagedSample row{lease,pose,solved.step,model,0,{vo::Kind::idle,0,0,pose.body.health,false},0};
    const auto& inventory=actor.inventory();const auto slot=inventory.GetActiveSlot();
    if(slot==NO_ACTIVE_SLOT)return row;
    if(slot>inventory.LastSlot())return {};
    const auto* active=inventory.ActiveItem();
    if(!active)return row; // exact admitted empty active slot, not a gear spawn
    const auto* weapon=dynamic_cast<const CWeapon*>(active);
    if(!weapon)return row; // ordinary nonweapon, no firearm visual claimed
    if(!held_custody(actor,pose,*active))return {};
    if(weapon->IsHidden()||weapon->IsHiding())return row;
    const auto observed=vo::observe(actor,{1,model,0,0,pose.body.position,pose.body.yaw},true);
    if(!observed||!observed->actual||observed->actual->health!=pose.body.health||!observed->held||!observed->addons_known)return {};
    row.held=observed->held;row.stock=*observed->actual;row.addons=observed->addons;
    return row;
}
#endif
inline void update()noexcept{
    try{
        if(!native::is_host()||!native::shared_campaign())return;
        std::vector<native_combat::ManagedSample> rows;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        const bool current=native_guest_host_runtime::visit_managed_solved([&](const CActor& actor,const observer_control::Lease& lease,
            const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
            if(auto actual=observe(actor,lease,pose,solved,admitted))rows.push_back(std::move(*actual));
        });
        if(!current)rows.clear();
#endif
        resident::pending_residents().apply_native_combat(rows); // host local existing proxy even without another native recipient
        if(native::capture_native_combat())native::publish_native_managed_combat(rows);
    }catch(...){try{resident::pending_residents().apply_native_combat({});native::publish_native_managed_combat({});}catch(...){}}
}
}

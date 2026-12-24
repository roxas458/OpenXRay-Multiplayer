#pragma once
#include "oxrmp/visual_overlay.hpp"
#include "GameObject.h"
#include "entity_alive.h"
#include "InventoryOwner.h"
#include "Inventory.h"
#include "Weapon.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include <cmath>

namespace oxrmp::visual_overlay {
inline std::uint64_t observed_clip(IKinematicsAnimated& anim,MotionID id,Kind kind){
    if(!id.valid()||anim.LL_MotionsSlotCount()>32||id.slot>=anim.LL_MotionsSlotCount())return 0;
    const auto* cycles=anim.LL_MotionsSlot(id.slot).cycle();
    if(!cycles||cycles->size()>8192)return 0;
    std::uint64_t result=0;
    for(const auto& item:*cycles){
        if(item.second!=id.idx||!item.first.c_str())continue;
        const auto token=clip_id(item.first.c_str(),kind);if(!token)continue;
        // Ambiguous aliases/slots cannot be represented by the local name.
        if(anim.ID_Cycle_Safe(item.first.c_str())!=id||result)return 0;
        result=token;
    }
    return result;
}
inline MotionID resolve_local_clip(IKinematicsAnimated& anim,std::uint64_t token,Kind kind){
    if(!token||kind==Kind::idle||anim.LL_MotionsSlotCount()>32)return {};
    LocalClipMatch match;
    for(u16 slot=0;slot<anim.LL_MotionsSlotCount();++slot){
        const auto* cycles=anim.LL_MotionsSlot(slot).cycle();if(!cycles||cycles->size()>8192)return {};
        for(const auto& item:*cycles){
            if(!item.first.c_str()||clip_id(item.first.c_str(),kind)!=token)continue;
            const MotionID expected(slot,item.second);
            match.offer(token,kind,item.first.c_str(),expected.val,anim.ID_Cycle_Safe(item.first.c_str()).val);
        }
    }
    MotionID result;if(const auto id=match.value())result.val=*id;return result;
}
// Observe stock blends that are actually active on this host visual. This is
// read-only: never select an animation on the real host, update tracks, call a
// gameplay callback, or infer a death/reload/firing event from inputs.
inline std::uint64_t active_clip(CGameObject& object,Kind kind){
    if(!object.Visual())return 0;
    auto* a=object.Visual()->dcast_PKinematicsAnimated();if(!a)return 0;
    struct Capture final:IterateBlendsCallback{
        IKinematicsAnimated& model;Kind kind;std::uint64_t best{};float weight{};unsigned seen{};
        Capture(IKinematicsAnimated& m,Kind k):model(m),kind(k){}
        void operator()(CBlend& b)override{
            if(++seen>64||!b.playing||b.blend_state()==CBlend::eFREE_SLOT||!std::isfinite(b.blendAmount)||b.blendAmount<=weight)return;
            const auto token=observed_clip(model,b.motionID,kind);if(token){best=token;weight=b.blendAmount;}
        }
    } capture(*a,kind);
    a->LL_IterateBlends(capture);return capture.seen<=64?capture.best:0;
}
inline std::optional<Row> observe(CGameObject& object,Row row,bool living){
    const auto* actual=object.cast_entity_alive();
    if(!row.model||!object.Visual()||!actual||bool(actual->g_Alive())!=living)return {};
    if(!living){
        // No guessed corpse animation. Only a genuine stock death clip that is
        // still being played; actual ragdoll simulation is outside this stream.
        if(!row.id)return {};
        row.kind=Kind::death;row.clip=active_clip(object,row.kind);
        return valid(row)?std::optional<Row>(row):std::nullopt;
    }
    auto* owner=smart_cast<CInventoryOwner*>(&object);
    auto* weapon=owner?smart_cast<CWeapon*>(owner->inventory().ActiveItem()):nullptr;
    if(!weapon||weapon->getDestroy()||weapon->H_Parent()!=&object||weapon->IsHidden()||weapon->IsHiding())return {};
    const auto* name=weapon->cNameSect().c_str();row.held=name?section_id(name):0;
    if(!row.held)return {};
    // Actual stock world weapon attachment flags, not authored/model default.
    row.addons_known=true;row.addons=std::uint8_t((weapon->IsScopeAttached()?1u:0u)|(weapon->IsSilencerAttached()?2u:0u)|(weapon->IsGrenadeLauncherAttached()?4u:0u));
    const auto state=weapon->GetState();
    if(state==CWeapon::eFire||state==CWeapon::eFire2)row.kind=Kind::fire;
    else if(state==CWeapon::eReload)row.kind=Kind::reload;
    if(row.kind!=Kind::idle){
        row.clip=active_clip(object,row.kind);
        if(!row.clip)row.kind=Kind::idle; // retain actual held model without inventing motion
    }
    return valid(row)?std::optional<Row>(row):std::nullopt;
}
}

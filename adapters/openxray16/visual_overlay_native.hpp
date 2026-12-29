#pragma once
#include "oxrmp/visual_overlay.hpp"
#include "GameObject.h"
#include "entity_alive.h"
#include "InventoryOwner.h"
#include "Inventory.h"
#include "Weapon.h"
#include "stock_weapon_animation_native.hpp"
#include "native_mount_pose.hpp"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include <cmath>
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "ai/stalker/ai_stalker.h"
#include "stalker_animation_manager.h"
#include "host_agent_source.hpp"
#include "alife_graph_registry.h"
#include <cstring>
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include <typeinfo>
#endif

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
inline std::uint64_t active_clip(const CGameObject& object,Kind kind,const stock_weapon_animation::Names* required=nullptr){
    if(!object.Visual())return 0;
    auto* a=object.Visual()->dcast_PKinematicsAnimated();if(!a)return 0;
    struct Capture final:IterateBlendsCallback{
        IKinematicsAnimated& model;Kind kind;bool exact{};std::array<MotionID,2> ids{};std::array<std::uint64_t,2> tokens{};
        std::uint64_t best{};float weight{};unsigned seen{};
        Capture(IKinematicsAnimated& m,Kind k,const stock_weapon_animation::Names* required):model(m),kind(k),exact(required!=nullptr){
            if(required)for(unsigned i=0;i<ids.size();++i)if(!(*required)[i].empty()){
                ids[i]=model.ID_Cycle_Safe((*required)[i].c_str());tokens[i]=clip_id((*required)[i],kind);
            }
        }
        void operator()(CBlend& b)override{
            if(++seen>64||!b.playing||b.blend_state()==CBlend::eFREE_SLOT||!std::isfinite(b.blendAmount)||b.blendAmount<=weight)return;
            const auto token=observed_clip(model,b.motionID,kind);if(!token)return;
            if(exact){bool matches=false;for(unsigned i=0;i<ids.size();++i)if(ids[i].valid()&&ids[i]==b.motionID&&tokens[i]==token)matches=true;if(!matches)return;}
            best=token;weight=b.blendAmount;
        }
    } capture(*a,kind,required);
    a->LL_IterateBlends(capture);return capture.seen<=64?capture.best:0;
}
// The phase must be the same actual reload clip on the same visual as
// the active stock weapon sample, not the outgoing blend selected by name.
inline std::optional<ReloadPhase> observe_reload_phase(const CGameObject& object,const CWeapon& weapon,IKinematicsAnimated& anim,std::uint64_t clip){
    const auto motion=resolve_local_clip(anim,clip,Kind::reload);if(!motion.valid())return {};
    auto* def=anim.LL_GetMotionDef(motion);
    if(!def||def->bone_or_part>=MAX_PARTS||!def->StopAtEnd())return {};
    const auto part=def->bone_or_part;
    const auto count=anim.LL_PartBlendsCount(part);if(!count||count>32)return {};
    const CBlend* best=nullptr;float next=0.f;
    for(u32 n=0;n<count;++n){
        const auto* b=anim.LL_PartBlend(part,n);
        if(!b||b->bone_or_part!=part)return {};
        if(b->channel)continue;
        if(b->blend_state()==CBlend::eFREE_SLOT||!std::isfinite(b->blendAmount)||b->blendAmount<0.f||b->blendAmount>1.001f)return {};
        if(!best||b->blendAmount>best->blendAmount){if(best)next=best->blendAmount;best=b;}
        else next=(std::max)(next,b->blendAmount);
    }
    if(!best||best->blend_state()!=CBlend::eAccrue||best->motionID!=motion||!best->playing||
       !best->stop_at_end||best->fall_at_end||best->blendAmount<.5f||best->blendAmount-next<=.05f)return {};
    // Only the canonical ordinary NPC source currently has the exact
    // visual census age in OV9. Its original manager must prove the current
    // actual torso pair, cached native weapon and loaded reload substate.
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    const auto* stalker=dynamic_cast<const CAI_Stalker*>(&object);
    if(!stalker||typeid(*stalker)!=typeid(CAI_Stalker)||!stalker->animation().OXRMP_ObserveOrdinaryReload(weapon,anim,motion,best))return {};
#else
    (void)object;(void)weapon;return {};
#endif
    const auto* root=anim.LL_GetRootMotion(motion);
    if(!root||root->GetLength()!=best->timeTotal)return {};
    const auto usable=(std::max)(0.f,best->timeTotal-(SAMPLE_SPF+EPS));
    if(usable<=0.f||best->timeCurrent>usable+.00001f)return {};
    return capture_reload_phase(best->timeCurrent,best->timeTotal,best->speed,std::uint8_t(part+1));
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// Exact ordinary story actor and native held CSE child. The private guests
// do not run the public stock UpdateXForm lifecycle and cannot enter this
// path. No new item/action or input authority is granted here.
inline bool stock_host_weapon_owner(const CActor& actor,const CWeapon& weapon){
    if(!(&actor==g_actor&&actor.ID()==0&&actor.getReady()&&!actor.getDestroy()&&actor.g_Alive()&&
          weapon.getReady()&&!weapon.getDestroy()&&weapon.is_spawned()&&weapon.ID()!=0&&weapon.ID()!=UINT16_MAX))return false;
    const auto source=campaign_native::HostAgentSource::bind(const_cast<CActor&>(actor));if(!source)return false;
    const auto* parent=dynamic_cast<const CSE_ALifeCreatureActor*>(source->host.ID_to_entity(actor.ID()));
    const auto* child=dynamic_cast<const CSE_ALifeItemWeapon*>(source->host.ID_to_entity(weapon.ID()));
    if(!parent||parent->owner!=&source->local||parent->owner->owner!=parent||
       parent!=source->sim.graph().actor()||parent!=source->sim.objects().object(actor.ID(),true)||
       !child||child->ID!=weapon.ID()||Level().Objects.net_Find(weapon.ID())!=&weapon||
       child!=source->sim.objects().object(weapon.ID(),true)||child->ID_Parent!=actor.ID()||child->owner!=parent->owner||
       std::count(parent->children.begin(),parent->children.end(),child->ID)!=1||
       !child->s_name.c_str()||!weapon.cNameSect().c_str()||std::strcmp(child->s_name.c_str(),weapon.cNameSect().c_str()))return false;
    return weapon.H_Parent()==&actor;
}
#endif
// This is an actual completed stock CWeapon::UpdateXForm mount from the
// native owner/visual, not a reconstruction from an AI goal or item name.
inline std::optional<WeaponMount> observe_weapon_mount(const CGameObject& object,const CWeapon& weapon){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    const auto* actor=dynamic_cast<const CActor*>(&object);
    const CInventoryOwner* owner=nullptr;
    if(actor){if(!stock_host_weapon_owner(*actor,weapon))return {};owner=static_cast<const CInventoryOwner*>(actor);}
    else{
        const auto* stalker=dynamic_cast<const CAI_Stalker*>(&object);
        if(!stalker||typeid(*stalker)!=typeid(CAI_Stalker)||!stalker->g_Alive()||!stalker->getReady()||stalker->getDestroy())return {};
        owner=static_cast<const CInventoryOwner*>(stalker);
    }
    const auto& inv=owner->inventory();const auto slot=inv.GetActiveSlot();
    const auto* item=static_cast<const CInventoryItem*>(&weapon);
    if(slot==NO_ACTIVE_SLOT||slot>inv.LastSlot()||inv.GetOwner()!=owner||inv.ActiveItem()!=item||
       inv.ItemFromSlot(slot)!=item||item->CurrPlace()!=eItemPlaceSlot||item->CurrSlot()!=slot||item->m_pInventory!=&inv||
       std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1||weapon.H_Parent()!=&object)return {};
    auto* rig=object.Visual()?object.Visual()->dcast_PKinematics():nullptr;if(!rig)return {};
    u16 right{},support{};bool strapped{};Fmatrix offset;
    if(!weapon.OXRMP_ObserveWeaponMount(object,right,support,strapped,offset)||right>=rig->LL_BoneCount()||
       support>=rig->LL_BoneCount()||right==rig->LL_GetBoneRoot()||support==rig->LL_GetBoneRoot()||
       !rig->LL_GetBoneVisible(right)||!rig->LL_GetBoneVisible(support))return {};
    WeaponMount mount{corpse_pose::native_rig::signature(*rig),held::native_mount_offset_id(offset),std::uint8_t(right),std::uint8_t(support),strapped};
    return valid(mount)?std::optional<WeaponMount>(mount):std::nullopt;
#else
    (void)object;(void)weapon;return {};
#endif
}
inline std::uint64_t actual_held_model(const CWeapon& weapon){return stock_weapon_animation::actual_held_model(weapon);}
inline std::optional<Row> observe(const CGameObject& object,Row row,bool living){
    const auto* actual=dynamic_cast<const CEntityAlive*>(&object);
    if(!row.model||!object.Visual()||!actual||bool(actual->g_Alive())!=living)return {};
    if(!living){
        // No guessed corpse animation. Only a genuine stock death clip that is
        // still being played; actual ragdoll simulation is outside this stream.
        if(!row.id)return {};
        row.kind=Kind::death;row.clip=active_clip(object,row.kind);
        if(row.clip)row.actual=StockState{Kind::death,row.clip,0,0,false};
        return valid(row)?std::optional<Row>(row):std::nullopt;
    }
    const auto* owner=dynamic_cast<const CInventoryOwner*>(&object);
    if(!owner)return {};
    const auto& inv=owner->inventory();const auto slot=inv.GetActiveSlot();
    if(slot==NO_ACTIVE_SLOT||slot>inv.LastSlot())return {};
    const auto* active=inv.ActiveItem();const auto* weapon=dynamic_cast<const CWeapon*>(active);
    if(!weapon||weapon->getDestroy()||weapon->H_Parent()!=&object||weapon->IsHidden()||weapon->IsHiding())return {};
    const auto* actor=dynamic_cast<const CActor*>(&object);
    const auto exact=actor?stock_weapon_animation::actor_item(*actor,*active):std::nullopt;
    // Actors use explicit numbered stock torso groups. Never choose a
    // departing gun's attack/reload blend just because its weight is higher.
    if(actor&&(!exact||!exact->visible))return {};
    const auto clip_for=[&](Kind kind){
        if(!actor)return active_clip(object,kind); // native NPC skeletal naming is a separate domain
        const auto names=stock_weapon_animation::action_names(exact->state,kind);
        return active_clip(object,kind,&names);
    };
    const auto* name=weapon->cNameSect().c_str();row.held=exact?exact->held:(name?section_id(name):0);
    if(!row.held)return {};
    // Actual stock world weapon attachment flags, not authored/model default.
    row.addons_known=true;row.addons=exact?exact->addons:std::uint8_t((weapon->IsScopeAttached()?1u:0u)|(weapon->IsSilencerAttached()?2u:0u)|(weapon->IsGrenadeLauncherAttached()?4u:0u));
    const auto state=weapon->GetState();using P=stock_weapon_animation::Phase;
    const auto phase=exact?exact->state.phase:state==CWeapon::eFire||state==CWeapon::eFire2?P::fire:state==CWeapon::eReload?P::reload:P::other;
    if(phase==P::fire||phase==P::fire2)row.kind=Kind::fire;
    else if(phase==P::reload)row.kind=Kind::reload;
    if(row.kind!=Kind::idle)row.clip=clip_for(row.kind);
    // OV9 retains the genuine state even when no matching active clip exists.
    // Its separate actual model fingerprint prevents a local config fallback.
    const auto hp=actual->GetfHealth();const auto mesh=exact?exact->model:actual_held_model(*weapon);
    const bool zoom=exact?exact->state.zoom:weapon->IsZoomed();
    if(mesh&&std::isfinite(hp)&&hp>0.f){
        // Match campaign_view::pose's exact native quantization; ordinary
        // engine health >1 is clamped, not a second peer condition value.
        const auto health=std::uint16_t((std::max)(1L,std::lround((std::min)(1.f,hp)*1000.f)));
        const auto action=row.kind==Kind::idle&&zoom?Kind::aim:row.kind;
        const auto clip=action==Kind::aim?clip_for(action):row.clip;
        if(health){
            row.actual=StockState{action,clip,mesh,health,zoom};
            if(!actor&&action==Kind::reload&&clip)if(auto* anim=object.Visual()->dcast_PKinematicsAnimated())
                row.actual->reload_phase=observe_reload_phase(object,*weapon,*anim,clip);
            if(!actor||actor==g_actor)row.actual->weapon_mount=observe_weapon_mount(object,*weapon);
        }
    }
    if(row.kind!=Kind::idle&&!row.clip)row.kind=Kind::idle; // legacy v2/v3 unchanged
    return valid(row)?std::optional<Row>(row):std::nullopt;
}
}

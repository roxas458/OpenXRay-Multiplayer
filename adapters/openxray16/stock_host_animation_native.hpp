#pragma once
#include "stock_party_gait_native.hpp"
#include "stock_weapon_animation_native.hpp"
#include "Actor.h"
#include "Level.h"
#include "oxrmp/npc_scene.hpp"

// Genuine pinned ActorAnimation.cpp callback identity. Read its pointer
// only; no invocation, callback copying, gameplay Animation or fake actor.
void legs_play_callback(CBlend* blend);

namespace oxrmp::stock_host_animation {
inline party_gait::HostAnimation observe(CActor& actor,const npc_scene::HostActor& shot){
    using G=party_gait::Gait;using H=party_gait::Hold;using P=stock_weapon_animation::Phase;
    party_gait::HostAnimation out;
    if(g_actor!=&actor||!actor.getReady()||actor.getDestroy()||!actor.g_Alive()||actor.Holder()||!actor.Visual())return out;
    const auto visual=actor.cNameVisual();const auto name=npc_scene::host_model(visual.c_str()?visual.c_str():"");
    if(name.empty()||model_id(name)!=shot.model||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return out;
    string_path file;if(!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return out;
    auto* anim=actor.Visual()->dcast_PKinematicsAnimated();auto* bones=actor.Visual()->dcast_PKinematics();
    if(!anim||!bones)return out;
    const auto state=actor.MovingState();
    if(state&mcClimb)return out;
    const bool crouch=(state&mcCrouch)!=0,moving=(state&mcAnyMove)!=0;
    const bool low=crouch&&!isActorAccelerated(state,actor.IsZoomAimingMode());
    // Pinned CActor::g_SetAnimation selects directions in this order;
    // the actual installed blend, not these state bits, proves the clip.
    const auto direction=(state&mcFwd)?Direction::forward:(state&mcBack)?Direction::backward:
        (state&mcLStrafe)?Direction::left:(state&mcRStrafe)?Direction::right:Direction::forward;
    if(!(state&(mcJump|mcLanding|mcLanding2|mcTurn)))
        if(const auto leg=stock_party_gait::resolve(*anim,*bones,G::standing_idle,Direction::forward)){
            const auto* blend=native_creature_cycle::dominant(*anim,leg->part);
            // Stock ordinary actor legs carry their own actual callback.
            // Compare the borrowed live rig blend to the cached raw pointer
            // before reading it; neither that callback nor its parameter is
            // transmitted or replayed on the detached renderer rig.
            if(blend&&blend==actor.m_current_legs_blend&&blend->motionID==actor.m_current_legs&&
               !blend->stop_at_end&&((blend->Callback==&::legs_play_callback&&blend->CallbackParam==&actor)||
               (!blend->Callback&&(!blend->CallbackParam||blend->CallbackParam==&actor)))){
                for(unsigned n=unsigned(G::standing_idle);n<=unsigned(G::sprint_right);++n){
                    const auto gait=G(n);
                    if(!party_gait::matches(gait,moving,direction,crouch,low,!(state&mcFall),false)||
                       (party_gait::sprinting(gait)&&!(state&mcSprint)))continue;
                    const auto d=party_gait::looping_move(gait)?direction:Direction::forward;
                    const auto clip=stock_party_gait::resolve(*anim,*bones,gait,d);
                    if(clip&&clip->id==blend->motionID){
                        if(out.gait!=G::unknown){out.gait=G::unknown;out.direction=Direction::forward;break;}
                        out.gait=gait;out.direction=d;
                    }
                }
            }
        }
    const auto& inv=actor.inventory();
    if(inv.GetOwner()!=static_cast<const CInventoryOwner*>(&actor))return out;
    const auto* item=inv.ActiveItem();
    auto weapon=item?stock_weapon_animation::actor_item(actor,*item):std::nullopt;
    if(item&&(!weapon||!weapon->visible||weapon->state.phase!=P::idle||weapon->state.zoom||
       weapon->state.crouch!=crouch))return out;
    if(weapon&&!weapon->state.ordinary_stance){
        // Original g_SetAnimation selects TW->moving[eSprint]. Unlike
        // actual finite weapon action capture, this observed ordinary hold
        // may use that exact stock sprint loop; never enter a climb pose.
        if(!(state&mcSprint))return out;
        weapon->state.ordinary_stance=true;
    }
    const auto idle=stock_party_gait::resolve_torso(*anim,*bones,{H::empty,0,false});if(!idle)return out;
    const auto* blend=native_creature_cycle::dominant(*anim,idle->part);
    if(!blend||blend!=actor.m_current_torso_blend||blend->motionID!=actor.m_current_torso||
       blend->Callback||blend->CallbackParam||blend->stop_at_end)return out;
    for(unsigned n=unsigned(H::empty);n<=unsigned(H::sprint);++n){
        const auto hold=H(n);if((hold==H::empty)==bool(weapon))continue;
        const party_gait::Torso torso{hold,std::uint8_t(weapon?weapon->state.slot:0),crouch};
        if(!party_gait::valid(torso))continue;
        if(weapon){
            using M=stock_weapon_animation::HoldMotion;
            const auto motion=hold==H::walk?M::walk:hold==H::run?M::run:hold==H::sprint?M::sprint:M::idle;
            if(stock_weapon_animation::hold_name(weapon->state,motion)!=party_gait::torso_name(torso))continue;
        }
        const auto clip=stock_party_gait::resolve_torso(*anim,*bones,torso);
        if(clip&&clip->id==blend->motionID){
            if(out.torso.hold!=H::unknown){out.torso={};break;}
            out.torso=torso;
        }
    }
    if(out.torso.hold!=H::unknown&&weapon){out.held=weapon->held;out.held_model=weapon->model;out.addons=weapon->addons;}
    return party_gait::valid(out)?out:party_gait::HostAnimation{};
}
}

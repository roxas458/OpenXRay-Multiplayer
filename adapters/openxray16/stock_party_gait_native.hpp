#pragma once
#include "oxrmp/party_gait.hpp"
#include "oxrmp/native_solved_body.hpp"
#include "native_creature_cycle.hpp"
#include "xrCore/Animation/Motion.hpp"
#include "stock_weapon_animation.hpp"

namespace oxrmp::stock_party_gait {
// The pinned CMotionDef::StopAtEnd() lacks const qualification but is
// exactly bool(flags & esmStopAtEnd). Reading the authored flag directly
// keeps our borrowed definitions immutable without changing stock ABI.
// Both the actual protected host rig and the detached display must resolve
// the same authored stock leg partition, separate from torso and head.
struct LegClip {MotionID id;u16 part;};
inline std::optional<LegClip> resolve(IKinematicsAnimated& anim,IKinematics& bones,party_gait::Gait gait,Direction direction){
    const auto leg=anim.ID_Cycle_Safe("norm_idle_0");
    const auto torso=anim.ID_Cycle_Safe("norm_torso_0_aim_0");
    const auto head=anim.ID_Cycle_Safe("head_idle_0");
    const auto all=native_creature_cycle::full_parts(anim,bones);
    if(!all||!leg.valid()||!torso.valid()||!head.valid())return {};
    const auto* l=anim.LL_GetMotionDef(leg);const auto* t=anim.LL_GetMotionDef(torso);const auto* h=anim.LL_GetMotionDef(head);
    if(!l||!t||!h||l->bone_or_part>=MAX_PARTS||t->bone_or_part>=MAX_PARTS||h->bone_or_part>=MAX_PARTS||
       l->bone_or_part==t->bone_or_part||t->bone_or_part==h->bone_or_part||l->bone_or_part==h->bone_or_part||
       !(all&(1u<<l->bone_or_part))||!(all&(1u<<t->bone_or_part))||!(all&(1u<<h->bone_or_part)))return {};
    const auto name=party_gait::cycle_name(gait,direction);if(name.empty())return {};
    const auto id=anim.ID_Cycle_Safe(name.c_str());if(!id.valid())return {};
    const auto* def=anim.LL_GetMotionDef(id);
    if(!def||def->bone_or_part!=l->bone_or_part||(def->flags&esmStopAtEnd))return {};
    return LegClip{id,l->bone_or_part};
}
inline party_gait::Gait observe(IKinematicsAnimated& anim,IKinematics& bones,const native_solved_body::Sample& s,Direction direction){
    using G=party_gait::Gait;using S=native_solved_body::Stance;
    const auto idle=resolve(anim,bones,G::standing_idle,Direction::forward);if(!idle)return G::unknown;
    const auto* blend=native_creature_cycle::dominant(anim,idle->part);
    if(!blend||blend->Callback||blend->CallbackParam||!blend->motionID.valid()||blend->stop_at_end)return G::unknown;
    // The currently dominant real authored blend is the source, not a
    // requested movement flag. A transient/landing/missing/ambiguous clip is
    // unknown; never replay a finite jump, impact, torso or death action.
    G found=G::unknown;
    for(unsigned n=unsigned(G::standing_idle);n<=unsigned(G::crouch_air);++n){
        const auto gait=G(n);
        if(!party_gait::matches(gait,s.moving,direction,s.stance!=S::standing,s.stance==S::low,s.grounded,s.at_wall))continue;
        const auto clip=resolve(anim,bones,gait,direction);
        if(clip&&clip->id==blend->motionID){
            if(found!=G::unknown)return G::unknown;
            found=gait;
        }
    }
    return found;
}
struct TorsoClip {MotionID id;u16 part;};
inline std::optional<TorsoClip> resolve_torso(IKinematicsAnimated& anim,IKinematics& bones,party_gait::Torso torso){
    const auto leg=anim.ID_Cycle_Safe("norm_idle_0");
    const auto idle=anim.ID_Cycle_Safe("norm_torso_0_aim_0");
    const auto head=anim.ID_Cycle_Safe("head_idle_0");
    const auto all=native_creature_cycle::full_parts(anim,bones);
    if(!all||!leg.valid()||!idle.valid()||!head.valid())return {};
    const auto* l=anim.LL_GetMotionDef(leg);const auto* t=anim.LL_GetMotionDef(idle);const auto* h=anim.LL_GetMotionDef(head);
    if(!l||!t||!h||l->bone_or_part>=MAX_PARTS||t->bone_or_part>=MAX_PARTS||h->bone_or_part>=MAX_PARTS||
       l->bone_or_part==t->bone_or_part||t->bone_or_part==h->bone_or_part||l->bone_or_part==h->bone_or_part||
       !(all&(1u<<l->bone_or_part))||!(all&(1u<<t->bone_or_part))||!(all&(1u<<h->bone_or_part)))return {};
    const auto name=party_gait::torso_name(torso);if(name.empty())return {};
    const auto id=anim.ID_Cycle_Safe(name.c_str());if(!id.valid())return {};
    const auto* def=anim.LL_GetMotionDef(id);
    if(!def||def->bone_or_part!=t->bone_or_part||(def->flags&esmStopAtEnd))return {};
    return TorsoClip{id,t->bone_or_part};
}
inline party_gait::Torso observe_torso(IKinematicsAnimated& anim,IKinematics& bones,const native_solved_body::Sample& s,
    const std::optional<stock_weapon_animation::State>& weapon){
    using H=party_gait::Hold;using S=native_solved_body::Stance;using P=stock_weapon_animation::Phase;
    const bool crouch=s.stance!=S::standing;
    const auto idle=resolve_torso(anim,bones,{H::empty,0,false});if(!idle)return {};
    const auto* blend=native_creature_cycle::dominant(anim,idle->part);
    if(!blend||blend->Callback||blend->CallbackParam||!blend->motionID.valid()||blend->stop_at_end)return {};
    if(weapon&&(!stock_weapon_animation::valid(*weapon)||weapon->crouch!=crouch||!weapon->ordinary_stance||
       weapon->zoom||weapon->phase!=P::idle))return {};
    party_gait::Torso found{};
    for(unsigned n=unsigned(H::empty);n<=unsigned(H::sprint);++n){
        const auto hold=H(n);if((hold==H::empty)==bool(weapon))continue;
        const party_gait::Torso torso{hold,std::uint8_t(weapon?weapon->slot:0),crouch};
        if(!party_gait::valid(torso))continue;
        if(weapon){
            using M=stock_weapon_animation::HoldMotion;
            const auto motion=hold==H::walk?M::walk:hold==H::run?M::run:hold==H::sprint?M::sprint:M::idle;
            if(stock_weapon_animation::hold_name(*weapon,motion)!=party_gait::torso_name(torso))continue;
        }
        const auto clip=resolve_torso(anim,bones,torso);
        if(clip&&clip->id==blend->motionID){
            if(found.hold!=H::unknown)return {};
            found=torso;
        }
    }
    return found;
}
}

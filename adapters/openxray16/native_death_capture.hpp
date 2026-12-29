#pragma once
#include "oxrmp/remote_native_scene.hpp"
#include "visual_overlay_native.hpp"
#include "native_creature_cycle.hpp"
#include "xrCore/Animation/Motion.hpp"

namespace oxrmp::remote_live_scene::native_death {
// Actual original finite death blend, from the exact dead canonical host
// object. Never start, tick, or call any stock animation/physics callback.
inline std::optional<NativeDeathSample> observe(CGameObject& object,const AgentState& state,std::uint64_t model){
    if(state.life!=AgentLife::dead||state.health||!state.id||!model||!object.getReady()||object.getDestroy()||!object.Visual())return {};
    const auto* living=object.cast_entity_alive();if(!living||living->g_Alive())return {};
    const auto actual=visual_overlay::observe(object,{state.id,model,0,0,state.position,state.yaw},false);
    if(!actual)return {};const auto row=native_combat::from_world(*actual);
    if(!row||row->stock.kind!=visual_overlay::Kind::death)return {};
    auto* anim=object.Visual()->dcast_PKinematicsAnimated();auto* bones=object.Visual()->dcast_PKinematics();
    if(!anim||!bones)return {};
    const auto motion=visual_overlay::resolve_local_clip(*anim,row->stock.clip,visual_overlay::Kind::death);
    if(!motion.valid())return {};
    const auto* def=anim->LL_GetMotionDef(motion);const auto* root=anim->LL_GetRootMotion(motion);
    if(!def||!(def->flags&esmStopAtEnd)||!root)return {};
    const auto all=native_creature_cycle::full_parts(*anim,*bones);
    // A partial death pose cannot safely synthesize the rest of the body.
    const auto parts=visual_overlay::authored_parts(def->bone_or_part,all);
    if(!all||parts!=all)return {};
    const auto total=root->GetLength(),usable=(std::max)(0.f,total-(SAMPLE_SPF+EPS));
    if(usable<=0.f)return {};
    std::optional<native_npc_perception::CreatureCycle> phase;
    for(u16 part=0;part<MAX_PARTS;++part)if(parts&(1u<<part)){
        const auto* b=native_creature_cycle::dominant(*anim,part);
        if(!b||b->motionID!=motion||!b->stop_at_end||b->timeTotal!=total||b->timeCurrent>usable+.00001f)return {};
        const auto sampled=native_npc_perception::capture_cycle(row->stock.clip,b->timeCurrent,total,b->speed,true);
        if(!sampled||(phase&&!(*phase==*sampled)))return {};
        phase=sampled;
    }
    if(!phase)return {};
    NativeDeathSample sample{*row,{*phase,parts},Clock::now()};
    return remote_live_scene::valid(sample)?std::optional<NativeDeathSample>(std::move(sample)):std::nullopt;
}
}

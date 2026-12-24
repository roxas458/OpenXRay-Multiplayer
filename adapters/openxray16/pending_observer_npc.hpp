#pragma once
#include "pending_observer_reach.hpp"
#include "campaign_native.hpp"
#include "runtime_api.hpp"
#include "InventoryOwner.h"
#include "alife_story_registry.h"
#include "xrAICore/Navigation/game_graph.h"

namespace oxrmp::resident {
// A local, short-lived contact witness. It deliberately contains no CActor,
// writable native object pointer or network target. Confirmation must obtain
// a fresh witness from the same exact body lease and re-compare identifiers.
struct NpcContact {
    observer_control::Lease lease;
    std::uint16_t native_id;
    std::uint64_t agent;
    std::uint32_t story;
    std::uint64_t section;
    std::uint32_t frame;
    Fvector position;
};
namespace reach_geometry {
inline std::optional<NpcContact> nearest_npc(const Eye& eye,const observer_control::Lease& lease){
    if(!g_pGameLevel||!g_actor||!Level().Server||!g_ai_space||!g_ai_space->get_alife()||
       !lease.alive()||!native::agent_scan_verified())return {};
    const auto& state=campaign_native::state();
    if(!state.local_scan_complete||state.epoch!=lease.session()||state.level!=lease.offer().base.level)return {};
    auto& host=*Level().Server;auto& sim=ai().alife();auto* local=host.GetServerClient();
    auto& objects=Level().Objects;const auto count=objects.o_count();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||count>8192)return {};
    std::optional<NpcContact> hit;
    for(u32 j=0;j<count;++j){
        auto* npc=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));
        if(!npc||npc==g_actor||!npc->getReady()||npc->getDestroy()||!npc->getEnabled()||npc->H_Parent()||
           !npc->cast_stalker()||!npc->cast_entity_alive()||!npc->cast_entity_alive()->g_Alive()||
           npc->story_id()==INVALID_STORY_ID||npc->ID()==UINT16_MAX||objects.net_Find(npc->ID())!=npc||
           !in_range(eye,npc->Position())||!dynamic_walk::stock_blocker(*npc))continue;
        auto* owner=smart_cast<CInventoryOwner*>(npc);
        if(!owner||!owner->IsTalkEnabled()||owner->IsTalking())continue;
        const auto* ns=dynamic_cast<const CSE_ALifeHumanStalker*>(host.ID_to_entity(npc->ID()));
        if(!ns||ns->ID!=npc->ID()||ns->owner!=local||!ns->m_bOnline||!ns->m_bALifeControl||
           ns->ID_Parent!=UINT16_MAX||ns->ID_Phantom!=UINT16_MAX||!ns->g_Alive()||
           ns->m_story_id!=npc->story_id()||sim.objects().object(ns->ID,true)!=ns||
           sim.story_objects().object(ns->m_story_id,true)!=ns||!ns->s_name.c_str()||!npc->cNameSect().c_str()||
           std::strcmp(ns->s_name.c_str(),npc->cNameSect().c_str())||
           !dynamic_walk::bounded_point(ns->o_Position)||ns->o_Position.distance_to_sqr(npc->Position())>1.f)continue;
        const auto* graph=ai().get_game_graph();
        if(!graph||!graph->valid_vertex_id(ns->m_tGraphID))continue;
        const auto& levels=graph->header().levels();
        const auto level=levels.find(graph->vertex(ns->m_tGraphID)->level_id());
        if(level==levels.end()||!level->second.name().c_str()||!g_pGameLevel->name().c_str()||
           std::strcmp(level->second.name().c_str(),g_pGameLevel->name().c_str())||
           campaign_level_id(std::string("openxray16:")+level->second.name().c_str())!=lease.offer().base.level)continue;
        const auto slot=state.agents.slots.find(npc->ID());const auto agent=runtime::talk_agent(npc->ID());
        const auto section=section_id(npc->cNameSect().c_str());
        if(slot==state.agents.slots.end()||!agent||!section||slot->second.id!=agent||
           slot->second.story!=npc->story_id()||slot->second.section!=section||slot->second.hostile_to_host)continue;
        Fvector center=npc->Position();npc->Center(center);
        if(!native_visible(eye,npc->Position(),center,npc))continue;
        unsigned matches=0;
        for(u32 k=0;k<count;++k){
            const auto* other=smart_cast<CGameObject*>(objects.o_get_by_iterator(k));
            if(other&&!other->getDestroy()&&other->getReady()&&other->story_id()==npc->story_id())++matches;
        }
        // Ambiguous story IDs or multiple reachable NPCs fail closed. No
        // arbitrary "first nearby" ID is accepted by the host.
        if(matches!=1||hit)return {};
        hit.emplace(NpcContact{lease,npc->ID(),agent,npc->story_id(),section,Device.dwFrame,center});
    }
    return hit;
}
}
}

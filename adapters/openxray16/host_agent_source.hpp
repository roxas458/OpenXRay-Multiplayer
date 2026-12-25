#pragma once
#include "Actor.h"
#include "Level.h"
#include "ai_space.h"
#include "alife_simulator.h"
#include "alife_object_registry.h"
#include "alife_story_registry.h"
#include "xrServer.h"
#include "xrServerEntities/xrMessages.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrAICore/Navigation/game_graph.h"
#include <cstring>
#include <optional>

namespace oxrmp::campaign_native {
// Common stock registration proof for world agents and public loose supplies.
inline bool host_world_row(const CSE_ALifeDynamicObject* row,const IClient* local,
    const CSE_ALifeDynamicObject* registered,const CGameGraph& graph,u16 id,const char* section,
    ALife::_STORY_ID story,const char* current_level){
    if(!row||!local||!section||!current_level||id==UINT16_MAX||row->ID!=id||row->owner!=local||
       row->ID_Parent!=UINT16_MAX||row->s_flags.test(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)||
       !row->s_name.c_str()||std::strcmp(row->s_name.c_str(),section)||row->m_story_id!=story)return false;
    if(!row->m_bALifeControl)return !registered&&row->m_story_id==INVALID_STORY_ID;
    if(registered!=row||!row->m_bOnline||!graph.valid_vertex_id(row->m_tGraphID))return false;
    const auto& levels=graph.header().levels();const auto level=levels.find(graph.vertex(row->m_tGraphID)->level_id());
    return level!=levels.end()&&level->second.name().c_str()&&!std::strcmp(level->second.name().c_str(),current_level);
}
// This proof is local to one stock owner-thread scan. No CSE, object pointer
// or raw native ID is serialized. Transient scripted creatures can be seen
// if the host actually owns their registered server and client-side objects;
// a transient can never stand in for an independently registered A-Life row.
struct HostAgentSource {
    xrServer& host;
    IClient& local;
    const CALifeSimulator& sim;
    const CGameGraph& graph;
    static std::optional<HostAgentSource> bind(CActor& actor) {
        if(!g_pGameLevel||!Level().bReady||!Level().Server||!g_ai_space||
           !g_ai_space->get_alife()||!ai().alife().initialized()||!ai().get_game_graph()||!Level().name().c_str()||
           g_actor!=&actor||Level().Objects.net_Find(actor.ID())!=&actor)return {};
        auto& host=*Level().Server;auto* local=host.GetServerClient();
        if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local)return {};
        return HostAgentSource{host,*local,ai().alife(),*ai().get_game_graph()};
    }
    static bool matches(const CSE_ALifeMonsterAbstract* npc,const IClient* local,
                        const CSE_ALifeDynamicObject* registered,const CGameGraph& graph,
                        u16 id,const char* section,ALife::_STORY_ID story,bool stalker,const char* current_level) {
        return host_world_row(npc,local,registered,graph,id,section,story,current_level)&&
            (dynamic_cast<const CSE_ALifeHumanStalker*>(npc)!=nullptr)==stalker;
    }
    bool owns(CGameObject& obj,bool stalker)const {
        if(obj.ID()==UINT16_MAX||obj.H_Parent()||Level().Objects.net_Find(obj.ID())!=&obj)return false;
        const auto* npc=dynamic_cast<const CSE_ALifeMonsterAbstract*>(host.ID_to_entity(obj.ID()));
        if(!matches(npc,&local,sim.objects().object(obj.ID(),true),graph,obj.ID(),obj.cNameSect().c_str(),obj.story_id(),stalker,Level().name().c_str()))return false;
        // A matching story field is not the canonical registered story NPC.
        // Only the actual host's unambiguous story registry may authorize a
        // named actor; a stale duplicate local row is not a second story.
        return npc->m_story_id==INVALID_STORY_ID||sim.story_objects().object(npc->m_story_id,true)==npc;
    }
};
}

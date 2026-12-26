#pragma once
#include "Actor.h"
#include "campaign_view.hpp"
#include "entity_alive.h"
#include "game_type.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrNetServer/NET_Shared.h"
#include "xrServerEntities/clsid_game.h"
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
#include <set>
#include <typeinfo>
#include <cmath>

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
    // Factory classes with actual CAI_Stalker / CBaseMonster client
    // implementations at this pinned engine. A server-only ALife group,
    // trader, actor, crow, legacy rat or generic phantom is not such a
    // scene agent. Psy-dog phantoms are real owned transient game objects;
    // their actual visibility is independent from canonical membership.
    static std::optional<AgentKind> stock_kind(CLASS_ID cls)noexcept{
        switch(cls){
        case CLSID_AI_STALKER:return AgentKind::stalker;
        case CLSID_AI_FLESH:case CLSID_AI_CHIMERA:case CLSID_AI_DOG_RED:case CLSID_AI_BLOODSUCKER:
        case CLSID_AI_BOAR:case CLSID_AI_DOG_BLACK:case CLSID_AI_DOG_PSY:case CLSID_AI_DOG_PSY_PHANTOM:
        case CLSID_AI_BURER:case CLSID_AI_GIANT:case CLSID_AI_CONTROLLER:case CLSID_AI_POLTERGEIST:
        case CLSID_AI_ZOMBIE:case CLSID_AI_FRACTURE:case CLSID_AI_SNORK:case CLSID_AI_CAT:case CLSID_AI_TUSHKANO:
            return AgentKind::mutant;
        default:return {};
        }
    }
    static bool stock_entity(const CSE_Abstract& row,AgentKind kind)noexcept{
        if(stock_kind(row.m_tClassID)!=kind)return false;
        if(kind==AgentKind::stalker)return typeid(row)==typeid(CSE_ALifeHumanStalker);
        if(row.m_tClassID==CLSID_AI_DOG_PSY_PHANTOM)return typeid(row)==typeid(CSE_ALifePsyDogPhantom);
        return typeid(row)==typeid(CSE_ALifeMonsterBase);
    }
    static bool matches(const CSE_ALifeMonsterAbstract* npc,const IClient* local,
                        const CSE_ALifeDynamicObject* registered,const CGameGraph& graph,
                        u16 id,const char* section,ALife::_STORY_ID story,bool stalker,const char* current_level) {
        return host_world_row(npc,local,registered,graph,id,section,story,current_level)&&
            (dynamic_cast<const CSE_ALifeHumanStalker*>(npc)!=nullptr)==stalker;
    }
    bool owns(CGameObject& obj,bool stalker)const {
        const auto kind=stalker?AgentKind::stalker:AgentKind::mutant;
        if(obj.ID()==UINT16_MAX||obj.H_Parent()||!obj.Local()||!obj.is_spawned()||
           Level().Objects.net_Find(obj.ID())!=&obj||stock_kind(obj.GetClassId())!=kind||
           (obj.cast_stalker()!=nullptr)!=stalker||(!stalker&&!obj.cast_base_monster()))return false;
        const auto* npc=dynamic_cast<const CSE_ALifeMonsterAbstract*>(host.ID_to_entity(obj.ID()));
        if(!npc||!stock_entity(*npc,kind)||npc->m_tClassID!=obj.GetClassId()||!matches(npc,&local,sim.objects().object(obj.ID(),true),graph,obj.ID(),obj.cNameSect().c_str(),obj.story_id(),stalker,Level().name().c_str()))return false;
        // A matching story field is not the canonical registered story NPC.
        // Only the actual host's unambiguous story registry may authorize a
        // named actor; a stale duplicate local row is not a second story.
        return npc->m_story_id==INVALID_STORY_ID||sim.story_objects().object(npc->m_story_id,true)==npc;
    }
    std::optional<campaign_view::NativeBirth> birth(CGameObject& obj,bool stalker)const{
        if(!obj.getReady()||obj.getDestroy()||!owns(obj,stalker))return {};
        const auto* npc=dynamic_cast<const CSE_ALifeMonsterAbstract*>(host.ID_to_entity(obj.ID()));
        const auto* living=obj.cast_entity_alive();
        // Native online health samples are authoritative at the actual local
        // engine, not the CSE's last quantized network update. Life transition
        // must, however, agree with the real stock server's death/health
        // lifecycle before a complete new canonical roster is committed.
        if(!npc||!living||!std::isfinite(npc->get_health())||!std::isfinite(living->GetfHealth())||
           bool(living->g_Alive())!=npc->g_Alive()||(living->g_Alive()&&npc->get_killer_id()!=UINT16_MAX))return {};
        return campaign_view::NativeBirth{reinterpret_cast<std::uintptr_t>(&obj),reinterpret_cast<std::uintptr_t>(npc),
            static_cast<std::uint64_t>(obj.GetClassId()),obj.spawn_time()};
    }
    // Reverse verification, using the actual private stock server map (one
    // direct single-player host owner only). Scene enumeration alone cannot
    // attest completeness during the stock Process_spawn/Destroy queue.
    bool reverse_matches(const std::map<std::uint16_t,campaign_view::NativeBirth>& admitted)const{
        if(!g_pGameLevel||!g_pGamePersistent||!Level().bReady||Level().Server!=&host||
           !Level().IsServer()||!psNET_direct_connect||!IsGameTypeSingle()||!g_actor||
           Level().CurrentControlEntity()!=g_actor||host.GetServerClient()!=&local||
           !local.flags.bLocal||!local.flags.bConnected||host.entities.size()>8192||
           sim.objects().objects().size()>=UINT16_MAX)return false;
        std::map<std::uint16_t,campaign_view::NativeBirth> actual;
        for(const auto& [id,entity]:host.entities){
            if(!entity||entity->ID!=id)return false;
            const auto kind=stock_kind(entity->m_tClassID);
            if(!kind)continue;
            // Stock respawn templates are server-only. Their live spawned
            // counterpart has a different actual row and a normal scene.
            if(entity->s_flags.test(M_SPAWN_OBJECT_PHANTOM))continue;
            auto* obj=smart_cast<CGameObject*>(Level().Objects.net_Find(id));
            if(!stock_entity(*entity,*kind)||!obj||host.ID_to_entity(id)!=entity)return false;
            const auto witness=birth(*obj,*kind==AgentKind::stalker);
            if(!witness||!actual.emplace(id,*witness).second)return false;
        }
        // Group members may be removed from CALifeGraphRegistry::level()
        // while still online. The global ALife object registry is the actual
        // canonical source, not a graph-node approximation or a group count.
        for(const auto& [id,row]:sim.objects().objects()){
            if(!row||row->ID!=id)return false;
            if(!row->m_bOnline||!row->m_bALifeControl||!stock_kind(row->m_tClassID))continue;
            if(row->s_flags.test(M_SPAWN_OBJECT_PHANTOM))return false;
            const auto it=host.entities.find(id);
            if(it==host.entities.end()||dynamic_cast<const CSE_ALifeDynamicObject*>(it->second)!=row||!actual.count(id))return false;
        }
        return actual==admitted;
    }
};
}

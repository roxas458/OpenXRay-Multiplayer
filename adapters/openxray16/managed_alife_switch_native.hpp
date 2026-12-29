#pragma once
#include "managed_alife_proximity.hpp"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "alife_story_registry.h"
#include "ai_space.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrMessages.h"
#include "xrNetServer/NET_Messages.h"
#include "xrAICore/Navigation/game_graph.h"

namespace oxrmp::managed_alife_proximity {
// The stock ALife scheduler already owns these actual server/graph rows.
// Do not dereference captured game pointers, read peer state or consult
// the private native body on this (potentially MT ALife worker) thread.
inline Scope scope(const CALifeSimulator& sim)noexcept{
    if(!sim.initialized()||!sim.graph().actor())return {};
    return {reinterpret_cast<std::uintptr_t>(&sim),reinterpret_cast<std::uintptr_t>(sim.graph().actor()),
        managed_scripted_emission::native_load_serial(),sim.graph().level().level_id()};
}
inline bool canonical(const CSE_ALifeDynamicObject& row,const CALifeSimulator& sim,const Scope& s)noexcept{
    const auto& graph=sim.graph();
    const auto* game=ai().get_game_graph();
    return row.ID!=UINT16_MAX&&row.ID_Parent==UINT16_MAX&&row.m_bALifeControl&&
        !row.s_flags.test(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
        sim.objects().object(row.ID,true)==&row&&game&&game->valid_vertex_id(row.m_tGraphID)&&
        game->vertex(row.m_tGraphID)->level_id()==s.level&&graph.actor()&&
        (row.m_story_id==INVALID_STORY_ID||sim.story_objects().object(row.m_story_id,true)==&row)&&_valid(row.o_Position);
}
inline bool creature(const CSE_ALifeDynamicObject& row)noexcept{
    // Keep actual transient psy-dog phantoms on their original lifecycle;
    // no generic dynamic items, actors, zones or other stock/script types
    // are enabled by this NPC/squad-distance provider.
    return (dynamic_cast<const CSE_ALifeHumanStalker*>(&row)||dynamic_cast<const CSE_ALifeMonsterBase*>(&row))&&
        !dynamic_cast<const CSE_ALifePsyDogPhantom*>(&row)&&row.m_tClassID!=CLSID_AI_DOG_PSY_PHANTOM&&
        row.m_tClassID!=xray::make_clsid("SM_DOG_F");
}
inline bool nearby(const CSE_ALifeDynamicObject& row,float limit)noexcept{
    try{
        if(!active)return false;
        const bool npc=creature(row);
        const auto* squad=npc?nullptr:dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>(&row);
        if(!npc&&!squad)return false;
        const auto& sim=row.alife();const auto s=scope(sim);
        if(!current(s)||!canonical(row,sim,s))return false;
        if(npc)return distance(s,row.o_Position,limit);
        if(!squad||squad->squad_members().empty()||squad->squad_members().size()>256)return false;
        bool member_in_range=false;
        // Generic group try_switch_online rechecks its representative
        // position after a member qualified. Use the same actual complete
        // canonical squad membership for the extra guest distance only.
        for(const auto& [id,member]:squad->squad_members()){
            if(!member||member->ID!=id||member->m_group_id!=squad->ID||!member->g_Alive()||!creature(*member)||!canonical(*member,sim,s))return false;
            if(distance(s,member->o_Position,limit))member_in_range=true;
        }
        return member_in_range;
    }catch(...){return false;}
}
}

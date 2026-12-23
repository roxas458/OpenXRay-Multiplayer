#pragma once
#include "oxrmp/party_profile.hpp"
#include "ai_space.h"
#include "alife_simulator.h"
#include "alife_spawn_registry.h"
#include "xrAICore/Navigation/game_graph.h"
namespace oxrmp::campaign_world {
inline party_profile::World capture(){
    const auto* sim=ai().get_alife();const auto* graph=ai().get_game_graph();
    if(!sim||!graph)return {};
    const auto& header=sim->spawns().header();const auto& spawn=header.guid();
    const auto& actual=graph->header().guid();if(header.graph_guid()!=actual)return {};
    return {{spawn.g[0],spawn.g[1]},{actual.g[0],actual.g[1]}};
}
}

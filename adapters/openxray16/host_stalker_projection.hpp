#pragma once
// Read-only, game-thread projection. No Spawn_Write, packet, script or loader.
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "xrMessages.h"
#include "xrAICore/Navigation/game_graph.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp::host_stalker {
struct Context {
    std::uint64_t epoch=0, revision=0;
    std::array<std::uint64_t,2> graph_guid{};
    std::uint8_t level=0;
    bool valid()const{return epoch && revision && (graph_guid[0]||graph_guid[1]);}
};
struct Record {
    Context source;
    std::uint16_t entity=0, graph=0;
    std::uint32_t node=0;
    std::array<char,64> section{};
    float x=0,y=0,z=0,body_yaw=0,look_yaw=0,look_pitch=0,look_roll=0,health=0;
};
namespace detail {
inline std::optional<Record> project(const CSE_ALifeHumanStalker& npc, const IClient* host_owner,
    const CSE_Abstract* registered, const Context& c, unsigned graph_level) {
    if(!c.valid() || graph_level!=c.level || !host_owner || !npc.owner || npc.owner!=host_owner ||
        !npc.owner->net_Accepted || registered!=static_cast<const CSE_Abstract*>(&npc) || !npc.m_bOnline || !npc.m_bALifeControl ||
        npc.ID==0xffff || npc.ID_Parent!=0xffff || npc.ID_Phantom!=0xffff ||
        npc.m_tGraphID==0xffff || npc.m_tNodeID==0xffffffffu ||
        npc.s_flags.is(M_SPAWN_OBJECT_ASPLAYER) || npc.s_flags.is(M_SPAWN_OBJECT_PHANTOM))return {};
    Record r{};r.source=c;r.entity=npc.ID;r.graph=npc.m_tGraphID;r.node=npc.m_tNodeID;
    const auto len=npc.s_name.size();
    if(!len || len>=r.section.size())return {};
    const char* text=npc.s_name.c_str();
    for(std::size_t n=0;n<len;++n){
        const auto v=text[n];
        if(!((v>='a'&&v<='z')||(v>='A'&&v<='Z')||(v>='0'&&v<='9')||v=='_'||v=='-'))return {};
        r.section[n]=v;
    }
    r.x=npc.o_Position.x;r.y=npc.o_Position.y;r.z=npc.o_Position.z;r.health=npc.get_health();
    r.body_yaw=npc.o_model;r.look_yaw=npc.o_torso.yaw;r.look_pitch=npc.o_torso.pitch;r.look_roll=npc.o_torso.roll;
    for(const float value:{r.x,r.y,r.z,r.health,r.body_yaw,r.look_yaw,r.look_pitch,r.look_roll})
        if(!std::isfinite(value)||std::abs(value)>1000000.f)return {};
    return r;
}
template<class Registry>
inline std::optional<Record> checked(Registry& host,const CGameGraph& graph,
    const CSE_ALifeHumanStalker& npc,const Context& c) {
    if(!c.valid() || !graph.valid_vertex_id(npc.m_tGraphID))return {};
    const auto& guid=graph.header().guid();
    const auto& levels=graph.header().levels();
    if(c.graph_guid[0]!=guid.g[0]||c.graph_guid[1]!=guid.g[1]||levels.find(c.level)==levels.end())return {};
    return project(npc,host.GetServerClient(),host.ID_to_entity(npc.ID),c,graph.vertex(npc.m_tGraphID)->level_id());
}
}
// Caller captures c from the active host session and calls on the game thread;
// returned numeric identities are local to that exact world/epoch/revision.
// A result contains no host/client pointers and cannot authorize a native spawn.
inline std::optional<Record> capture(xrServer& host,const CGameGraph& graph,
    const CSE_ALifeHumanStalker& npc,const Context& c) {
    const auto* game=host.GetGameState();
    if(!game || game->Type()!=eGameIDSingle)return {};
    return detail::checked(host,graph,npc,c);
}
}

#pragma once
// Local engine-thread construction preflight only. No raw packets, level Spawn,
// ALife registry, game scripts, global actor control or admission receipts.
#include "host_stalker_projection.hpp"
#include "registry_origin.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "clsid_game.h"
#include "object_factory.h"
#include <algorithm>
#include <memory>
#include <string_view>

#ifndef MASTER_GOLD
extern SFillPropData fp_data; // declared/owned by stock xrServerEntities in the engine
#endif

namespace oxrmp::detached_stalker {
struct Permit {
    // Trusted local policy: verified origin for this specific save, entity and
    // life ordinal; independently accepted revision/level vertex count and actor
    // reservations. Never populate these fields from the sample being tested.
    registry_origin::Bound origin;
    std::uint64_t revision=0;
    std::uint16_t story_actor=UINT16_MAX,guest_actor=UINT16_MAX; // unknown guest ID may remain unallocated
    std::uint32_t level_node_count=0;
    std::string section; // locally approved native section (not an arbitrary peer-selected factory)
    party_profile::World installed_world{}; // independently checked local spawn/graph pair
    std::uint8_t installed_level=UINT8_MAX;
};
namespace detail {
struct Delete {void operator()(CSE_ALifeHumanStalker* p)const{xr_delete(p);}};
using Handle=std::unique_ptr<CSE_ALifeHumanStalker,Delete>;
inline bool section_ok(const host_stalker::Record& row,const Permit& p){
    const auto& text=row.section;
    auto stop=std::find(text.begin(),text.end(),'\0');
    return stop!=text.end() && stop!=text.begin() && std::all_of(stop,text.end(),[](char c){return !c;}) &&
        registry_origin::valid_section(p.section) && std::string_view(text.data(),std::size_t(stop-text.begin()))==p.section &&
        p.section==p.origin.origin.section;
}
inline bool builtin_section(const std::string& allowed){
#ifndef MASTER_GOLD
    // Do not let a menu-only construction trigger loading the stock editor
    // property catalogue or unloading it after a failed preview.
    if(!fp_data.counter || fp_data.counter==UINT32_MAX)return false;
#endif
    if(!pSettings || !g_object_factory || !pSettings->section_exist(allowed.c_str()) ||
       !pSettings->line_exist(allowed.c_str(),"class") || pSettings->line_exist(allowed.c_str(),"custom_data"))return false;
    const auto* cls=pSettings->r_string(allowed.c_str(),"class");
    if(!cls)return false;
    std::string_view name=cls;
    while(!name.empty() && name.back()==' ')name.remove_suffix(1);
    if(name!="AI_STL")return false; // no ALife actor, Lua class or class-substitution factory
    for(const char* key:{"max_item_mass","ef_creature_type","going_speed","terrain","MaxHealthValue","eye_range"})
        if(!pSettings->line_exist(allowed.c_str(),key))return false;
    return pSettings->line_exist("monsters_common","stay_after_death_time_interval");
}
inline bool valid(const CGameGraph& graph,const registry_origin::Bound& observed,
    const host_stalker::Record& row,const Permit& p) {
    const auto& s=p.origin.scope;const auto& origin=p.origin.origin;
    if(!registry_origin::same_origin(observed,p.origin)||origin.kind!=AgentKind::stalker||origin.class_id!=CLSID_AI_STALKER||
        !p.installed_world.valid()||!(p.installed_world==s.world)||row.source.level!=p.installed_level||
        !p.revision||!row.source.valid()||row.source.revision!=p.revision||row.source.epoch!=s.base.epoch||
        row.source.graph_guid!=s.world.graph||row.entity!=origin.server||p.story_actor==UINT16_MAX||
        row.entity==p.story_actor||row.entity==p.guest_actor||!section_ok(row,p)||!p.level_node_count||
        row.node>=p.level_node_count||!graph.valid_vertex_id(row.graph))return false;
    const auto& actual=graph.header().guid();
    const auto& levels=graph.header().levels();
    const auto it=levels.find(row.source.level);
    if(actual.g[0]!=s.world.graph[0]||actual.g[1]!=s.world.graph[1]||it==levels.end()||
        !it->second.name().size()||graph.vertex(row.graph)->level_id()!=row.source.level||
        campaign_level_id(std::string("openxray16:")+it->second.name().c_str())!=s.base.level)return false;
    for(const auto val:{row.x,row.y,row.z,row.body_yaw,row.look_yaw,row.look_pitch,row.look_roll,row.health})
        if(!std::isfinite(val)||std::abs(val)>1000000.f)return false;
    return builtin_section(p.section);
}
inline void assign_pose(CSE_ALifeHumanStalker& npc,const host_stalker::Record& row){
    npc.o_Position.set(row.x,row.y,row.z);npc.o_model=row.body_yaw;
    npc.o_torso.yaw=row.look_yaw;npc.o_torso.pitch=row.look_pitch;npc.o_torso.roll=row.look_roll;
    npc.m_tGraphID=row.graph;npc.m_tNodeID=row.node;
    npc.set_health(row.health);
}

}
class Detached;
inline std::optional<Detached> prepare(const CGameGraph&,const registry_origin::Bound&,const host_stalker::Record&,const Permit&);
class Detached {
    detail::Handle npc_;
    lifetime::Owner birth_;
    registry_origin::Bound key_;
    std::uint64_t revision_;
    Detached(detail::Handle n,const Permit& p):npc_(std::move(n)),key_(p.origin),revision_(p.revision){}
    friend std::optional<Detached> prepare(const CGameGraph&,const registry_origin::Bound&,const host_stalker::Record&,const Permit&);
public:
    Detached(Detached&&)=default;
    Detached& operator=(Detached&&)=default;
    Detached(const Detached&)=delete;
    Detached& operator=(const Detached&)=delete;
    lifetime::Mark lifetime()const{return birth_.mark();}
    const registry_origin::Bound& identity()const{return key_;}
    const CSE_ALifeHumanStalker* inspect(const registry_origin::Bound& active,std::uint64_t revision)const{
        return npc_ && revision==revision_ && registry_origin::same_origin(active,key_)?npc_.get():nullptr;
    }
private:
    friend class Observer;
    // Only the private, unregistered object is updated. The caller separately
    // enforces a fresh transport sequence for this exact scope and ticket.
    bool refresh(const CGameGraph& graph,const registry_origin::Bound& observed,const host_stalker::Record& row,const Permit& p){
        if(!inspect(observed,p.revision)||!detail::valid(graph,observed,row,p))return false;
        detail::assign_pose(*npc_,row);return true;
    }
public:
    void discard(){birth_.retire();npc_.reset();}
};
inline std::optional<Detached> prepare(const CGameGraph& graph,const registry_origin::Bound& observed,
    const host_stalker::Record& row,const Permit& p) {
    if(!detail::valid(graph,observed,row,p))return {};
    // Deliberately use the stock *concrete constructor*, not F_entity_Create:
    // generic dispatch can choose a script class and init() creates an AI brain.
    // The local native configuration/factory must already be initialized.
    detail::Handle npc(xr_new<CSE_ALifeHumanStalker>(p.section.c_str()));
    if(!npc || npc->m_tClassID!=CLSID_AI_STALKER || npc->owner || npc->ID!=UINT16_MAX ||
        npc->ID_Parent!=UINT16_MAX || npc->ID_Phantom!=UINT16_MAX || !npc->children.empty() ||
        !npc->client_data.empty() || !npc->s_name.c_str() || p.section!=npc->s_name.c_str())return {};
    npc->s_flags.assign(0); // specifically no LOCAL, ASPLAYER or phantom
    npc->m_bALifeControl=false;npc->m_bDirectControl=false;npc->m_bOnline=false;
    npc->net_Ready=FALSE;npc->net_Processed=FALSE;
    detail::assign_pose(*npc,row);
    // Keep an invalid native ID: the host's ID lives only in the provenanced key.
    return Detached(std::move(npc),p);
}
}

#pragma once
#include "oxrmp/campaign.hpp"
#include <bitset>

namespace oxrmp::agent_roster {
// An atomic membership receipt for a complete native ONLINE scan, not a save
// or a promise to reproduce offline ALife objects. Metadata stays on agent_batch.
using List=std::vector<std::pair<std::uint64_t,AgentLife>>;
struct Frame {
    std::uint64_t level{};
    std::uint32_t epoch{},revision{};
    bool complete{};
    List rows{};
};
inline constexpr std::size_t header=31,width=packed_agent_life::width,max_packet=header+width*max_campaign_agents;
inline bool valid(const Frame& f){
    if(!f.level||!(f.epoch&1u)||!f.revision||f.rows.size()>max_campaign_agents||(!f.complete&&!f.rows.empty()))return false;
    std::uint64_t last=0;std::bitset<max_campaign_agents> used;
    for(const auto& row:f.rows){
        if(!packed_agent_life::encode(row)||row.first<=last||(row.second!=AgentLife::alive&&row.second!=AgentLife::dead))return false;
        const auto slot=campaign_agent_slot(row.first);if(used.test(slot))return false;
        used.set(slot);last=row.first;
    }
    return true;
}
inline bool exact(const List& rows,std::uint64_t level,const std::map<std::uint64_t,AgentState>& state){
    std::size_t i=0;
    for(const auto& node:state){
        const auto& a=node.second;if(a.life==AgentLife::retired)continue;
        if(i==rows.size()||a.level!=level||node.first!=a.id||rows[i].first!=a.id||rows[i].second!=a.life)return false;
        ++i;
    }
    return i==rows.size();
}
// Story identity is authored, unlike a local object handle or generated name.
// Count even a dead occurrence or a different section with the same story ID:
// this is an identity lookup, not a nearest-live-object selection.
inline std::uint64_t living_story(const std::vector<AgentState>& rows,std::uint64_t level,
        std::uint32_t story,std::uint64_t section,AgentKind kind) {
    if(!level||!section||story==UINT32_MAX)return 0;
    const AgentState* match=nullptr;
    for(const auto& row:rows)if(row.level==level&&row.life!=AgentLife::retired&&row.story==story){
        if(match)return 0;
        match=&row;
    }
    return match&&match->life==AgentLife::alive&&match->kind==kind&&match->section==section?match->id:0;
}
class Mirror {
    Frame frame_{};
public:
    bool receive(const Frame& f,std::uint64_t level,std::uint32_t epoch) {
        if(f.level!=level||f.epoch!=epoch||f.epoch<frame_.epoch||!valid(f)||
          (frame_.epoch==epoch&&f.revision<=frame_.revision))return false;
        frame_=f;return true;
    }
    bool matches(const std::map<std::uint64_t,AgentState>& data,std::uint64_t level,std::uint32_t epoch)const {
        return frame_.complete&&frame_.level==level&&frame_.epoch==epoch&&exact(frame_.rows,level,data);
    }
};
}

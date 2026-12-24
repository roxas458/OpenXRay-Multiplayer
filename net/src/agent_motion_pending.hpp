#pragma once
#include "oxrmp/protocol.hpp"
#include <array>
#include <chrono>
#include <optional>

namespace oxrmp {
// A real channel-2 sample may arrive before the channel-0 semantic row.
// Keep at most one received sample per bounded incarnation slot. Nothing
// here creates a campaign actor, changes the mirror, or starts a visibility
// lease; the caller promotes only after CampaignState accepts reliable alive
// metadata. Preserve the actual receive time, with the existing MotionStream
// two-second visibility lifetime, never the later metadata arrival time.
class PendingAgentMotion final {
    using Clock=std::chrono::steady_clock;
public:
    struct Sample {AgentMotion motion;Clock::time_point received;};
private:
    struct Entry {Sample sample;bool waiting{};};
    std::array<std::optional<Entry>,max_campaign_agents> rows_{};
    static bool fresh(const Sample& s,Clock::time_point now)noexcept{
        return now>=s.received&&now-s.received<=std::chrono::seconds(2);
    }
public:
    void erase(std::uint64_t token)noexcept{
        if(!token)return;
        auto& row=rows_[campaign_agent_slot(token)];if(row&&row->sample.motion.id==token)row.reset();
    }
    bool stage(const CampaignState& campaign,const AgentMotion& motion,Clock::time_point now){
        if(!valid_agent_motion(motion)||motion.id<campaign.slot_token(motion.id))return false;
        if(const auto actual=campaign.agent(motion.id);actual&&
           (actual->life!=AgentLife::alive||actual->revision>=motion.baseline))return false;
        auto& row=rows_[campaign_agent_slot(motion.id)];
        if(row){
            // Even expired/consumed entries retain only a bounded stamp/token
            // watermark, not a live sample. A delayed duplicate cannot renew it.
            if(now<row->sample.received)return false;
            const auto& prior=row->sample.motion;
            if(motion.id<prior.id)return false;
            if(motion.id==prior.id&&(motion.revision<prior.revision||motion.stamp==prior.stamp||
               std::uint32_t(motion.stamp-prior.stamp)>=0x80000000u))return false;
        }
        row=Entry{{motion,now},true};return true;
    }
    std::optional<Sample> take(const AgentState& actual,Clock::time_point now){
        if(!valid_agent(actual))return {};
        auto& row=rows_[campaign_agent_slot(actual.id)];if(!row)return {};
        if(row->sample.motion.id<actual.id){row.reset();return {};}
        if(row->sample.motion.id!=actual.id)return {}; // newer incarnation still needs its own reliable row
        if(!row->waiting)return {};
        if(!fresh(row->sample,now)||actual.life!=AgentLife::alive||actual.revision>row->sample.motion.revision){row->waiting=false;return {};}
        if(actual.revision<row->sample.motion.baseline)return {};
        auto sample=row->sample;row->waiting=false;return sample;
    }
};
}

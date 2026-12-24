#pragma once
#include "oxrmp/campaign.hpp"
#include <array>
#include <chrono>

namespace oxrmp {
// Per recipient, before the existing bounded reliable campaign sender. No new
// packet, visibility lease or copy of positions: the sender resolves the latest
// authoritative row when it has room. Only motion changes arm a trailing fix.
class AgentRepairSchedule {
    using Clock=std::chrono::steady_clock;
    struct Pending { std::uint64_t token=0;Clock::time_point due{}; };
    std::array<Pending,max_campaign_agents> pending_{};
    Clock::time_point periodic_{Clock::time_point::min()},next_{Clock::time_point::max()};
public:
    void changed(std::uint64_t id,Clock::time_point now) {
        // Two normal 100 ms native capture intervals without a change.
        const auto due=now+std::chrono::milliseconds(200);
        pending_[campaign_agent_slot(id)]={id,due};
        if(due<next_)next_=due;
    }
    void erase(std::uint64_t id) {
        auto& p=pending_[campaign_agent_slot(id)];
        if(p.token==id)p.token=0;
    }
    template<class Emit> void promote(Clock::time_point now,Emit emit) {
        const bool periodic=now>=periodic_;
        if(periodic)periodic_=now+std::chrono::seconds(1);
        if(next_==Clock::time_point::max() || (!periodic&&now<next_))return;
        next_=Clock::time_point::max();
        for(auto& p:pending_)if(p.token){
            if(periodic||now>=p.due){emit(p.token);p.token=0;}
            else if(p.due<next_)next_=p.due;
        }
    }
};
}

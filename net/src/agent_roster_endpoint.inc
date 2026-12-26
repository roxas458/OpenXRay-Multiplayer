// A full native pass is required, not the number of rows which happened to be
// queued for this peer. Incomplete passes remove the right to reconcile.
bool Endpoint::publish_agent_scan(bool complete,agent_roster::List rows) {
    if(!p_->server||!ground_generation())return false;
    const auto now=Clock::now();
    if(complete){
        if(rows.size()>max_campaign_agents)complete=false;
        else{
            std::sort(rows.begin(),rows.end());
            complete=agent_roster::exact(rows,p_->level(),p_->campaign.agents());
        }
    }
    if(!complete)rows.clear();
    auto& old=p_->agent_roster_host;
    const auto epoch=ground_generation();
    auto capture_native=[&]{
        p_->native_agent_roster_actual=complete?native_agent_roster::canonical(p_->campaign.agents(),p_->level()):std::nullopt;
        p_->native_agent_roster_world=epoch;p_->native_agent_roster_sampled=now;
    };
    if(old.epoch==epoch && old.complete==complete && old.rows==rows &&
       now-p_->agent_roster_sampled<std::chrono::seconds(1)){capture_native();return true;}
    if(old.epoch==epoch && old.revision==UINT32_MAX){p_->native_agent_roster_actual.reset();return false;}
    agent_roster::Frame f{p_->level(),epoch,old.epoch==epoch?old.revision+1:1,complete,std::move(rows)};
    if(!agent_roster::valid(f))return false;
    old=std::move(f);p_->agent_roster_sampled=now;capture_native();return true;
}
bool Endpoint::agent_scan_verified() const {
    const auto epoch=ground_generation();if(!epoch)return false;
    if(Clock::now()-p_->agent_roster_sampled>std::chrono::seconds(3))return false;
    if(p_->server){const auto& f=p_->agent_roster_host;
        return f.complete&&f.epoch==epoch&&agent_roster::exact(f.rows,p_->level(),p_->campaign.agents());
    }
    return p_->agent_roster_guest.matches(p_->campaign.agents(),p_->level(),epoch);
}

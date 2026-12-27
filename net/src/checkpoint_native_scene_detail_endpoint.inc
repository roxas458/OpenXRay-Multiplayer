bool Endpoint::capture_checkpoint_native_scene_details()const noexcept{
    try{
        if(!capture_checkpoint_native_scene())return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
            item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.detail_subscription&&
            p_->checkpoint_scene_host_open(item.second,now))return true;
        return false;
    }catch(...){return false;}
}
std::vector<corpse_pose::Position> Endpoint::checkpoint_native_scene_interests()const{
    std::vector<corpse_pose::Position> rows;
    if(!capture_checkpoint_native_scene_details())return rows;
    const auto now=Clock::now();
    for(const auto& item:p_->checkpoint_peers)if(item.second.control.detail_subscription&&
        p_->checkpoint_scene_host_open(item.second,now)){
        const auto& p=item.second.control.lane->sample.body.position;
        if(corpse_pose::valid_position(p))rows.push_back(p);
    }
    if(rows.size()>bootstrap::max_managed_guests)rows.clear();
    return rows;
}
void Endpoint::observe_checkpoint_native_npc_cycles(std::uint32_t world,const native_npc_perception::HostRows& actual){
    namespace np=native_npc_perception;
    const auto clear=[&](){p_->checkpoint_scene_cycles={};};
    try{
        const auto now=Clock::now();
        if(!capture_checkpoint_native_scene_details()||world!=p_->ground_generation||!agent_scan_verified()||
           p_->checkpoint_scene_model_world!=world||now<p_->checkpoint_scene_model_at||
           now-p_->checkpoint_scene_model_at>=std::chrono::milliseconds(native_agent_roster::source_ttl_ms)||
           actual.size()>max_campaign_agents){clear();return;}
        np::HostRows rows;std::uint64_t last=0;
        for(const auto& row:actual){
            if(!np::valid(row)||row.id<=last){clear();return;}last=row.id;
            const auto a=p_->campaign.agent(row.id);const auto model=p_->checkpoint_scene_models.find(row.id);
            if(!a||a->life!=AgentLife::alive||a->level!=p_->level()||
               model==p_->checkpoint_scene_models.end()||model->second!=row.model||
               (row.cycle&&a->kind!=(row.cycle->part?AgentKind::stalker:AgentKind::mutant))||
               (!row.extra.empty()&&a->kind!=AgentKind::stalker)||(row.sight&&a->kind!=AgentKind::stalker))continue;
            if(auto cycle=np::cycle_only(row))rows.push_back(std::move(*cycle));
        }
        p_->checkpoint_scene_cycles={world,now,std::move(rows)};
    }catch(...){clear();}
}

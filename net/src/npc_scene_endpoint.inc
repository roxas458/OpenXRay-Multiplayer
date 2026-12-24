bool Endpoint::capture_npc_models()const{
    if(!p_->server||!p_->dropin||!p_->probe_host||!is_ready())return false;
    for(const auto& kv:p_->probes){const auto& peer=kv.second;
        if(peer.scene&&peer.offered&&peer.query_mark)return true;
    }
    return false;
}
bool Endpoint::observe_npc_models(const std::map<std::uint64_t,std::uint64_t>& models){
    if(!p_->dropin||!p_->server)return false;
    auto withdraw=[&]{p_->npc_image.reset();for(auto& it:p_->probes){it.second.scene_page.reset();it.second.scene_offset=0;}return false;};
    if(!capture_npc_models()||!p_->entity_base||models.size()>max_campaign_agents||!agent_scan_verified()||
       p_->travel_frozen||p_->ground_blocked||p_->npc_sequence==UINT32_MAX)return withdraw();
    const auto now=Clock::now();
    if(p_->npc_image&&now-p_->npc_sampled<std::chrono::milliseconds(120))return true;
    npc_scene::Rows rows;rows.reserve(models.size());
    for(auto [id,model]:models){
        auto a=p_->campaign.agent(id);
        if(!a||!model||a->life!=AgentLife::alive||a->level!=p_->entity_base->level||!valid_agent(*a))return withdraw();
        rows.push_back({id,model,a->position,a->yaw});
    }
    p_->npc_sampled=p_->npc_observed=now;
    p_->npc_image=std::make_shared<const npc_scene::Image>(npc_scene::Image{++p_->npc_sequence,std::move(rows)});
    return true;
}
npc_scene::View Endpoint::npc_scene_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&!is_ready()&&!id()&&p_->scene_requested&&
        Clock::now()-p_->npc_received<std::chrono::milliseconds(1400)?p_->npc_mirror.view():npc_scene::View{};
}

bool Endpoint::request_native_npc_perception(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace np=native_npc_perception;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const np::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    if(p_->native_npc_perception_request&&!np::same_owner(*p_->native_npc_perception_request,scope))return false;
    const auto now=Clock::now();
    auto& retry=p_->native_npc_perception_retry;
    const auto seen=p_->native_npc_perception_mirror.projection_rank();
    const auto queue=[&](np::Op op){
        if(!retry.due(op,seen,now))return true;
        if(!probe_control_room(p_->remote))return false;
        const auto bytes=np::wire::encode({op,scope,0,0,{}});
        if(bytes.empty()||!send_bytes(p_->remote,bytes))return false;
        retry.sent(op,now);return true;
    };
    // First request the deployed format. Older hosts safely ignore optional
    // upgrades. A current accepted higher format also proves the lower ones.
    if(!queue(np::Op::subscribe))return false;
    if(!p_->native_npc_perception_request)p_->native_npc_perception_request=scope;
    if(!queue(np::Op::subscribe_cycles))return false;
    p_->native_npc_perception_cycles_requested=true;
    if(!queue(np::Op::subscribe_stalker))return false;
    p_->native_npc_perception_stalker_requested=true;
    if(!queue(np::Op::subscribe_parts))return false;
    p_->native_npc_perception_parts_requested=true;
    if(!queue(np::Op::subscribe_global))return false;
    p_->native_npc_perception_global_requested=true;
    if(!queue(np::Op::subscribe_sight))return false;
    p_->native_npc_perception_sight_requested=true;
    return true;
}
bool Endpoint::capture_native_npc_perception()const{
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base)return false;
    const auto now=Clock::now();for(const auto& [peer,probe]:p_->probes)if(p_->native_npc_perception_host_current(peer,probe,now))return true;
    return false;
}
bool Endpoint::observe_native_npc_perception(std::uint32_t world,const native_npc_perception::HostRows& actual){
    namespace np=native_npc_perception;
    if(!p_->server||!p_->dropin)return false;
    const auto clear=[&](){p_->native_npc_perception_source.clear();p_->native_npc_perception_world=0;p_->native_npc_perception_sampled={};return false;};
    const auto now=Clock::now();
    if(!capture_native_npc_perception()||world!=p_->ground_generation||!agent_scan_verified()||p_->travel_frozen||!p_->npc_image||
       now<p_->npc_observed||now-p_->npc_observed>=std::chrono::milliseconds(600)||actual.size()>max_campaign_agents)return clear();
    np::HostRows admitted;std::uint64_t last=0;
    for(const auto& row:actual){
        if(!np::valid(row)||row.id<=last)return clear();
        last=row.id;
        const auto a=p_->campaign.agent(row.id);
        const auto pose=std::lower_bound(p_->npc_image->rows.begin(),p_->npc_image->rows.end(),row.id,[](const auto& r,std::uint64_t id){return r.id<id;});
        if(!a||a->life!=AgentLife::alive||a->level!=p_->entity_base->level||pose==p_->npc_image->rows.end()||pose->id!=row.id||pose->model!=row.model||(row.cycle&&a->kind!=(row.cycle->part?AgentKind::stalker:AgentKind::mutant))||(!row.extra.empty()&&a->kind!=AgentKind::stalker)||(row.sight&&a->kind!=AgentKind::stalker))return clear();
        if(!row.managed||p_->perception_target_current(*row.managed,now))admitted.push_back(row);
        else if(auto cycle=np::cycle_only(row))admitted.push_back(std::move(*cycle));
    }
    p_->native_npc_perception_source=std::move(admitted);p_->native_npc_perception_world=world;p_->native_npc_perception_sampled=now;return true;
}
native_npc_perception::View Endpoint::native_npc_perception_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();const auto live=dropin_offer();
    if(!live||!bootstrap::same(*live,verified)||!p_->native_npc_perception_guest_current(now))return {};
    const auto f=p_->native_npc_perception_mirror.fresh(now);const auto& own=p_->native_guest_actor_mirror.view();
    return f&&native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope)?f:native_npc_perception::View{};
}
native_npc_perception::View Endpoint::native_npc_perception_cycle_view(const bootstrap::Offer& verified,std::uint16_t* known_age_ms)const{
    if(known_age_ms)*known_age_ms=0;
    const auto age=p_->native_npc_perception_mirror.cycle_age(Clock::now());
    if(!p_->native_npc_perception_cycles_requested||!age)return {};
    const auto view=native_npc_perception_view(verified);
    if(view&&known_age_ms)*known_age_ms=*age;
    return view;
}

bool Endpoint::capture_native_world_props()const{
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!is_ready()||!ground_generation())return false;
    const auto now=Clock::now();
    for(const auto& [peer,probe]:p_->probes)if(p_->native_world_props_host_current(peer,probe,now))return true;
    return false;
}
std::vector<corpse_pose::Position> Endpoint::native_world_props_interests()const{
    std::vector<corpse_pose::Position> rows;
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!is_ready()||!ground_generation())return rows;
    const auto now=Clock::now();
    for(const auto& [peer,probe]:p_->probes)if(p_->native_world_props_host_current(peer,probe,now)){
        const auto& position=probe.control->native_guest.identity->body.position;
        if(corpse_pose::valid_position(position))rows.push_back(position);
    }
    if(rows.size()>bootstrap::max_guests)rows.clear();
    return rows;
}
bool Endpoint::observe_native_world_props(std::uint32_t world,native_world_props::Rows rows,bool complete,native_world_props::VisibleIds visible){
    namespace np=native_world_props;
    if(!p_->server||!p_->dropin||!world||world!=ground_generation())return false;
    // Only the actual native owner's explicit complete scan can publish an
    // empty or populated scene; a rejected/partial scan is INCOMPLETE.
    p_->native_world_props_world=world;p_->native_world_props_sampled=Clock::now();
    if(!complete||!capture_native_world_props()||p_->travel_frozen||!p_->ground_open()){
        p_->native_world_props_source.reset();p_->native_world_props_visible.clear();return !complete;
    }
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.pose.id<b.pose.id;});
    if(!np::valid(rows)||!np::valid_visible_ids(visible,rows)){p_->native_world_props_source.reset();p_->native_world_props_visible.clear();return false;}
    p_->native_world_props_visible=std::move(visible);p_->native_world_props_source=std::move(rows);return true;
}
bool Endpoint::request_native_world_props(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace np=native_world_props;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const np::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    const auto now=Clock::now();
    if(p_->native_world_props_request){
        if(!native_npc_identity::same_owner(*p_->native_world_props_request,scope))return false;
        if(p_->native_world_props_mirror.sequence()||p_->native_world_props_attempts>=4||
           now-p_->native_world_props_requested_at<std::chrono::milliseconds(700))return true;
    }
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,np::wire::encode({np::Op::subscribe,scope,0,0,0,0,{}})))return false;
    p_->native_world_props_request=scope;p_->native_world_props_requested_at=now;++p_->native_world_props_attempts;return true;
}
native_world_props::View Endpoint::native_world_props_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    if(!live||!bootstrap::same(*live,verified)||!dropin_snapshot_complete()||
       !p_->native_world_props_guest_current(Clock::now())||!(p_->native_world_props_request->token==verified.token))return {};
    return p_->native_world_props_mirror.fresh(Clock::now());
}

bool Endpoint::request_native_combat(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace nc=native_combat;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const nc::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    if(p_->native_combat_request&&!nc::same_owner(*p_->native_combat_request,scope))return false;
    const auto now=Impl::millis(Clock::now());
    // Retry only optional read-only subscriptions on this same exact native
    // owner. Base and timed are independent; send the disposable upgrade
    // before fallback on ordered control. No duplicate birth or replay.
    for(const auto op:{nc::Op::subscribe,nc::Op::subscribe_timed,nc::Op::subscribe_shots_latest,nc::Op::subscribe_shots,nc::Op::subscribe_reload_phase,nc::Op::subscribe_weapon_mount}){
        if(!p_->native_combat_retry.due(op,now))continue;
        if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,nc::wire::encode({op,scope,0,{}})))return bool(p_->native_combat_request);
        p_->native_combat_retry.sent(op,now);
        if(!p_->native_combat_request)p_->native_combat_request=scope;
        if(op==nc::Op::subscribe_timed)p_->native_combat_timed_requested=true;
        if(op==nc::Op::subscribe_shots_latest)p_->native_combat_latest_shots_requested=true;
        if(op==nc::Op::subscribe_shots)p_->native_combat_shots_requested=true;
        if(op==nc::Op::subscribe_reload_phase)p_->native_combat_reload_phase_requested=true;
        if(op==nc::Op::subscribe_weapon_mount)p_->native_combat_weapon_mount_requested=true;
    }
    return true;
}
bool Endpoint::capture_native_combat()const{
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base)return false;
    const auto now=Clock::now();for(const auto& [peer,probe]:p_->probes)if(p_->native_combat_current(peer,probe,now))return true;
    return false;
}
bool Endpoint::publish_native_managed_combat(const std::vector<native_combat::ManagedSample>& actual){
    namespace nc=native_combat;
    if(!p_->server||!p_->dropin)return false;
    const auto clear=[&](){p_->native_managed_combat_rows.clear();p_->native_managed_combat_sampled={};return false;};
    if(!capture_native_combat()||p_->travel_frozen||actual.size()>bootstrap::max_guests)return clear();
    const auto now=Clock::now();std::vector<Impl::ManagedCombat> rows;bool complete=true;
    for(std::size_t n=0;n<actual.size();++n){
        const auto& source=actual[n];
        if(!native_guest_actor::valid(source.actor)||!source.step||!source.model||source.actor.body.health!=source.stock.health||
           !(source.actor.offer==source.lease.offer().token)||source.actor.world!=source.lease.world()||
           bool(source.native_item)!=bool(source.held)||source.native_item==UINT16_MAX||source.native_item==source.actor.id)return clear();
        // A duplicate or aliased native identity is not a partial source.
        for(std::size_t prior=0;prior<n;++prior)if(actual[prior].lease.peer()==source.lease.peer()||
            native_guest_actor::same_party_actor(native_guest_actor::game_identity(actual[prior].actor),native_guest_actor::game_identity(source.actor)))return clear();
        bool found=false;for(const auto& [peer,probe]:p_->probes){
            const auto witnessed=p_->managed_combat_current(peer,probe,source,now);
            if(!witnessed||now<*witnessed||now-*witnessed>=std::chrono::milliseconds(nc::source_ttl_ms))continue;
            const auto& c=*probe.control;const auto& a=c.native_guest;
            nc::Row row{nc::Domain::companion,c.input.key().serial,source.actor.birth,a.role.solved->role,source.step,source.model,source.held,source.stock,source.addons,source.actor.body.position,source.actor.body.yaw};
            if(!nc::valid(row)||std::any_of(rows.begin(),rows.end(),[&](const auto& other){return other.row.id==row.id;}))return clear();
            rows.push_back({source,row,*witnessed});found=true;break;
        }
        // A delayed or retired individual source withdraws this one lane;
        // it must not clear the healthy observations of unrelated guests.
        if(!found)complete=false;
    }
    p_->native_managed_combat_rows=std::move(rows);p_->native_managed_combat_sampled=now;return complete;
}
native_combat::View Endpoint::native_combat_view(const bootstrap::Offer& verified)const{
    namespace nc=native_combat;
    const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto& f=p_->native_combat_mirror.view();
    if(!live||!bootstrap::same(*live,verified)||!p_->native_combat_request||!f||!p_->observer_permit||
       p_->observer_permit->key.serial!=f->scope.grant||p_->observer_permit->key.epoch!=f->scope.world||
       !nc::same_owner(*p_->native_combat_request,f->scope))return {};
    if(!p_->native_combat_current(now)||!own||!own->row||now<p_->native_combat_received||
       !native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return nc::empty_timed(f);
    // This marker contains no actual rows. Once the same exact owner has
    // received timed data, its withdrawal cannot uncover an older ON cache.
    return nc::presentation(f,std::chrono::duration_cast<std::chrono::milliseconds>(now-p_->native_combat_received).count());
}

bool Endpoint::capture_native_combat_shots()const{
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base)return false;
    const auto now=Clock::now();
    for(const auto& [peer,probe]:p_->probes)if(probe.control&&probe.control->native_guest.combat.shots_requested&&p_->native_combat_current(peer,probe,now))return true;
    return false;
}
bool Endpoint::record_native_combat_shot(std::uint32_t world,const native_combat::Row& actual){
    namespace nc=native_combat;
    if(!capture_native_combat_shots()||world!=ground_generation()||p_->native_combat_shot_serial==UINT64_MAX||!nc::valid(actual)||
       actual.domain==nc::Domain::companion||actual.stock.kind!=nc::Kind::fire||actual.held!=section_id("wpn_pm"))return false;
    const auto now=Clock::now();nc::Shot shot{actual.domain,actual.id,p_->native_combat_shot_serial+1,actual.model,actual.held,actual.stock.held_model,actual.stock.clip,actual.addons,actual.cm,0};
    if(!p_->shot_source_current(shot,now))return false;
    p_->expire_native_combat_shots(now);
    if(p_->native_combat_shots.size()>=nc::shot_queue_limit)p_->native_combat_shots.pop_front();
    p_->native_combat_shots.push_back({shot,now});p_->native_combat_shot_serial=shot.serial;return true;
}
native_combat::ShotRows Endpoint::native_combat_shots_view(const bootstrap::Offer& verified)const{
    namespace nc=native_combat;
    nc::ShotRows rows;const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();
    if(!live||!bootstrap::same(*live,verified)||(!p_->native_combat_shots_requested&&!p_->native_combat_latest_shots_requested)||!p_->native_combat_current(now)||!own||!own->row)return rows;
    const auto snapshot=native_combat_view(verified);
    for(const auto& [at,event]:p_->native_combat_guest_shots){
        if(now<at||!nc::same_owner(*p_->native_combat_request,event.scope)||!native_npc_identity::matches({*own->row,own->grant,own->sequence},event.scope))continue;
        if(event.snapshot_sequence&&!nc::anchored_shot(snapshot,event))continue;
        const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-at).count();
        if(elapsed>=nc::shot_ttl_ms-event.shot.source_age_ms)continue;
        rows.push_back(event.shot);
    }
    return rows;
}

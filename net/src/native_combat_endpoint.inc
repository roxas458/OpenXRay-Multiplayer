bool Endpoint::request_native_combat(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace nc=native_combat;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote||!probe_control_room(p_->remote))return false;
    const nc::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    if(p_->native_combat_request&&!nc::same_owner(*p_->native_combat_request,scope))return false;
    if(!p_->native_combat_request){
        if(!send_bytes(p_->remote,nc::wire::encode({nc::Op::subscribe,scope,0,{}})))return false;
        p_->native_combat_request=scope;
    }
    // Legacy hosts safely ignore the new subscription and continue sending
    // their original snapshots. Only an explicit upgrade receives timed rows.
    if(!p_->native_combat_timed_requested){
        if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,nc::wire::encode({nc::Op::subscribe_timed,scope,0,{}})))return false;
        p_->native_combat_timed_requested=true;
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
    const auto now=Clock::now();std::vector<Impl::ManagedCombat> rows;
    for(const auto& source:actual){
        if(!source.lease.alive()||!native_guest_actor::valid(source.actor)||!source.step||!source.model||source.actor.body.health!=source.stock.health||
           bool(source.native_item)!=bool(source.held)||source.native_item==UINT16_MAX||source.native_item==source.actor.id)return clear();
        bool found=false;for(const auto& [peer,probe]:p_->probes){
            if(!p_->managed_combat_current(peer,probe,source,now))continue;
            const auto& c=*probe.control;const auto& a=c.native_guest;
            nc::Row row{nc::Domain::companion,c.input.key().serial,source.actor.birth,a.role.solved->role,source.step,source.model,source.held,source.stock,source.addons,source.actor.body.position,source.actor.body.yaw};
            if(!nc::valid(row)||std::any_of(rows.begin(),rows.end(),[&](const auto& other){return other.row.id==row.id;}))return clear();
            rows.push_back({source,row});found=true;break;
        }
        if(!found)return clear();
    }
    p_->native_managed_combat_rows=std::move(rows);p_->native_managed_combat_sampled=now;return true;
}
native_combat::View Endpoint::native_combat_view(const bootstrap::Offer& verified)const{
    namespace nc=native_combat;
    const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto& f=p_->native_combat_mirror.view();
    if(!live||!bootstrap::same(*live,verified)||!p_->native_combat_current(now)||!own||!own->row||!f||
       !nc::same_owner(*p_->native_combat_request,f->scope)||now<p_->native_combat_received||
       !native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return {};
    return nc::presentation(f,std::chrono::duration_cast<std::chrono::milliseconds>(now-p_->native_combat_received).count());
}

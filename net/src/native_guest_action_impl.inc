// Dedicated reliable channel-0 managed action. No native callback from poll.
std::optional<native_guest_role::Frame> action_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!native_guest_action_enabled||!host_role_live(peer,p,now))return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||r.ack_sequence!=r.acknowledged->frame.sequence||now<r.acknowledged->at||now-r.acknowledged->at>=native_guest_view_ttl)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
bool action_guest_owns(const native_guest_role::Frame& ack,Clock::time_point now)const{
    namespace nr=native_guest_role;
    const auto current=guest_role_scope(now);const auto latest=native_guest_role_mirror.view();
    return current&&latest&&native_guest_role_ack&&now>=native_guest_role_received&&now-native_guest_role_received<native_guest_view_ttl&&
        nr::follows(ack.scope,*current)&&ack.solved.role==latest->solved.role&&ack.sequence<=native_guest_role_ack;
}
void action_expire(NativeGuestStage::ActionStage& a,Clock::time_point now){
    if(a.pending&&(now<a.received||now-a.received>=std::chrono::milliseconds(1800))){
        a.response=std::make_pair(a.pending->ordinal,native_guest_action::Outcome{native_guest_action::Status::stale});a.pending.reset();
    }
}
void flush_native_guest_action(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace na=native_guest_action;
    if(!p.control)return;
    auto& a=p.control->native_guest.managed_action;
    if(!a.subscribed)return;
    // Do not reset the ordinal high-water mark on transient pressure. A
    // superseded or retired role has no new authority on this same lease.
    if(!action_host_ack(peer,p,now))return;
    action_expire(a,now);
    if(a.response&&probe_control_room(peer,na::wire::receipt_size(a.supply_protocol,a.weapon_protocol))){
        const auto ack=action_host_ack(peer,p,now);if(!ack)return;
        auto value=a.response->second;
        value.capabilities=value.status==na::Status::recovery?0:na::negotiated_caps(native_guest_action_enabled,a.pickup_protocol,a.supply_protocol,a.box_protocol,a.weapon_protocol);
        if(!a.response->first&&value.status!=na::Status::idle)value.capabilities=0;
        if(!a.supply_protocol){value.bandages=0;value.bandages_known=false;}
        if(!a.weapon_protocol)value.weapon={};
        if(send_bytes(peer,na::wire::encode(na::Receipt{*ack,a.response->first,value,a.supply_protocol,a.weapon_protocol})))a.response.reset();
    }
}
bool service_native_guest_action(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace na=native_guest_action;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    if(server){
        const auto req=na::wire::request(d,n);if(!req)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        const auto ack=action_host_ack(e.peer,p,now);if(!ack||!na::same_ack(*ack,req->ack))return true;
        auto& a=p.control->native_guest.managed_action;
        if(na::subscription(req->verb)){
            if(!a.seen&&req->verb==na::Verb::subscribe_pickup)a.pickup_protocol=true;
            if(!a.seen&&req->verb==na::Verb::subscribe_supplies){a.pickup_protocol=true;a.supply_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_boxes){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_weapon){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;}
            // Subscription is nonmutating and safely retryable. Once an
            // action has been admitted, no idle frame may replace its result.
            if(!a.seen&&!a.pending&&!a.handling&&!a.response){
                if(a.initial)a.response=std::make_pair(0u,*a.initial);
                else {a.subscribed=true;a.pending=*req;a.pending->verb=na::Verb::subscribe;a.received=now;}
            }
            return true;
        }
        if(!a.subscribed||!a.initial||a.seen==UINT32_MAX||req->ordinal!=a.seen+1||a.pending||a.handling||a.response)return true;
        // Consume this exact ordinal at admission, not after native mutation.
        a.seen=req->ordinal;
        if(!(na::negotiated_caps(native_guest_action_enabled,a.pickup_protocol,a.supply_protocol,a.box_protocol,a.weapon_protocol)&na::capability(req->verb))){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::denied});return true;}
        a.pending=*req;a.received=now;return true;
    }
    if(e.peer!=remote||native_guest_action_subscribed_at==Clock::time_point{})return true;
    const auto reply=na::wire::receipt(d,n);if(!reply)return false;
    if(!action_guest_owns(reply->ack,now))return true;
    if(!reply->ordinal){
        if(native_guest_action_ordinal||native_guest_action_outstanding||(native_guest_action_response&&native_guest_action_response->value.status==na::Status::idle))return true;
    }else{
        if(!native_guest_action_outstanding||native_guest_action_outstanding->ordinal!=reply->ordinal)return true;
        if(!na::matches_verb(native_guest_action_outstanding->verb,reply->value))return false;
        if(na::weapon_verb(native_guest_action_outstanding->verb)&&reply->value.status==na::Status::applied&&
           (!reply->weapon||!native_guest_action_response||!na::weapon_follows(native_guest_action_outstanding->verb,native_guest_action_response->value,reply->value)))return false;
        native_guest_action_outstanding.reset();
    }
    native_guest_action_response=*reply;return true;
}

// Dedicated reliable channel-0 managed action. No native callback from poll.
// A retained old grant can identify an already consumed ordinal during a
// short issued-ACK age gap. It never gives permission to begin an effect or
// send a result. Both paths below independently require a fresh issued ACK.
std::optional<native_guest_role::Frame> action_host_retained_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!native_guest_action_enabled||!host_role_live(peer,p,now))return {};
    const auto current=host_role_scope(peer,p,now);if(!current)return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||!r.ack_sequence||r.ack_sequence!=r.acknowledged->frame.sequence||!r.solved||
       now<r.acknowledged->at||!nr::follows(r.acknowledged->frame.scope,*current)||
       r.acknowledged->frame.solved.role!=r.solved->role||r.acknowledged->frame.solved.step>r.solved->step)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
std::optional<native_guest_role::Frame> action_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto retained=action_host_retained_ack(peer,p,now);if(!retained)return {};
    const auto& r=p.control->native_guest.role;
    if(now-r.acknowledged->at>=native_guest_view_ttl)return {};
    return retained;
}
// A request can arrive with a real issued grant whose separate ACK was
// not admitted (e.g. original grant age elapsed during a reliable gap).
// Identify that bounded issued copy only to consume a definite stale
// ordinal. It must not mint/refresh the role or authorize the provider.
bool action_issued_request_known(ENetPeer* peer,const Probe& p,const native_guest_role::Frame& request,Clock::time_point now)const{
    namespace nr=native_guest_role;namespace na=native_guest_action;
    if(!action_host_retained_ack(peer,p,now))return false;
    const auto current=host_role_scope(peer,p,now);const auto& role=p.control->native_guest.role;
    if(!current||!role.solved||!nr::follows(request.scope,*current)||request.solved.role!=role.solved->role||request.solved.step>role.solved->step)return false;
    for(const auto& issued:role.issued)if(issued&&now>=issued->at&&na::issued_ack_copy(issued->frame,request))return true;
    return false;
}
// Channel zero already delivered the reliable result once. If live actor/
// game observations temporarily age out on the guest, keep the historical
// result for this exact installed socket/owner/role only. UI and all further
// requests still use action_guest_owns with the fresh role/scene checks.
bool action_guest_retained(const native_guest_role::Frame& ack)const{
    namespace nr=native_guest_role;
    const auto latest=native_guest_role_mirror.view();
    return !server&&observer_loopback(remote)&&observer_link&&native_guest_role_requested&&native_guest_role_local&&native_guest_role_local->alive()&&
        native_guest_role_local->socket.same(observer_link->mark())&&observer_requested&&remote_offer&&probe_guest&&probe_guest->complete()&&
        *observer_requested==ack.scope.token&&remote_offer->token==ack.scope.token&&observer_pair_accepted&&observer_pair_claim&&observer_permit&&
        observer_pair_claim->member==ack.scope.identity.member&&observer_permit->key.serial==ack.scope.grant&&observer_permit->key.epoch==ack.scope.world&&
        latest&&native_guest_role_ack&&nr::follows(*native_guest_role_requested,ack.scope)&&nr::follows(ack.scope,latest->scope)&&
        ack.solved.role==latest->solved.role&&ack.solved.step<=latest->solved.step&&ack.sequence<=native_guest_role_ack;
}
bool action_guest_owns(const native_guest_role::Frame& ack,Clock::time_point now)const{
    namespace nr=native_guest_role;
    const auto current=guest_role_scope(now);
    return action_guest_retained(ack)&&current&&now>=native_guest_role_received&&now-native_guest_role_received<native_guest_view_ttl&&nr::follows(ack.scope,*current);
}
// Inventory and dialogue may mutate the same native bag. Admission is
// mutually exclusive for actual actions, including a begin that has not
// yet produced an on-screen offer. The ordinal-zero probes stay read-only.
bool action_dialogue_blocks_guest()const{
    namespace nd=native_guest_dialogue;
    return native_guest_dialogue_outstanding||(native_guest_dialogue_reply&&
        (nd::has_offer(native_guest_dialogue_reply->value.status)||native_guest_dialogue_reply->value.status==nd::Status::recovery));
}
bool action_dialogue_blocks_host(const Probe& p)const{
    namespace nd=native_guest_dialogue;
    const auto& d=p.control->native_guest.dialogue;
    return d.pending||d.handling||d.deferred||(d.response&&d.response->first)||nd::has_offer(d.current.status)||d.current.status==nd::Status::recovery;
}
void action_expire(NativeGuestStage::ActionStage& a,Clock::time_point now){
    if(a.pending&&(now<a.received||now-a.received>=std::chrono::milliseconds(native_guest_action::request_ttl_ms(a.pending->verb)))){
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
    if(!action_host_retained_ack(peer,p,now))return;
    action_expire(a,now); // unconsumed ordinal keeps its original expiry even during an issued-age gap
    if(!action_host_ack(peer,p,now))return;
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
        const auto retained=action_host_retained_ack(e.peer,p,now);if(!retained)return true;
        const bool exact_ack=na::same_ack(*retained,req->ack);
        if(!exact_ack&&!action_issued_request_known(e.peer,p,req->ack,now))return true;
        const auto ack=action_host_ack(e.peer,p,now);
        auto& a=p.control->native_guest.managed_action;
        if(na::subscription(req->verb)){
            if(req->verb==na::Verb::subscribe_combat)return true; // staged codec only, no native provider or negotiated fire capability
            if(!ack||!exact_ack)return true; // ordinal zero is nonmutating and can be requested again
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
        // Exact already acknowledged ordinal arrived just after its issued
        // grant aged out. Return a definite no-effect stale receipt after a
        // fresh ACK; never silently lose the ordinal or execute it later.
        if(!ack||!exact_ack){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::stale});return true;}
        if(a.recovery){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::recovery});return true;}
        // A decoded staged fire intent is never queued for the stock
        // owner frame. Explicit native source+receiver+ledger admission is
        // still missing; only a definite denial may consume this ordinal.
        if(na::combat_verb(req->verb)){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::denied});return true;}
        if(action_dialogue_blocks_host(p)){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::denied});return true;}
        if(!(na::negotiated_caps(native_guest_action_enabled,a.pickup_protocol,a.supply_protocol,a.box_protocol,a.weapon_protocol)&na::capability(req->verb))){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::denied});return true;}
        a.pending=*req;a.received=now;return true;
    }
    if(e.peer!=remote||native_guest_action_subscribed_at==Clock::time_point{})return true;
    const auto reply=na::wire::receipt(d,n);if(!reply)return false;
    if(reply->combat||reply->value.native_discharge||(reply->value.capabilities&na::fire_pm_cap))return true; // no production combat subscription
    if(!action_guest_retained(reply->ack))return true;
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

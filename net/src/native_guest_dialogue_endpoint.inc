bool Endpoint::enable_native_guest_dialogue_host(){
    if(!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address||!is_ready()||!ground_generation())return false;
    p_->native_guest_dialogue_enabled=true;return true;
}
bool Endpoint::subscribe_native_guest_dialogue(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace nd=native_guest_dialogue;
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto now=Clock::now();const auto ack=p_->dialogue_guest_ack(now);
    if(!role||!ack||!nd::same_ack(*role,*ack)||!p_->remote)return false;
    // Optional presentation-only verb. Old hosts explicitly ignore an
    // unrecognized OV7 request, and new hosts send speaker 1 only if this
    // exact current role opted in. It cannot consume a gameplay ordinal.
    if(p_->native_guest_dialogue_subscribed&&!p_->native_guest_host_speech_seen&&p_->native_guest_host_speech_attempts<4&&
       (!p_->native_guest_host_speech_requested||(now>=p_->native_guest_host_speech_sent&&now-p_->native_guest_host_speech_sent>=std::chrono::milliseconds(700)))&&
       probe_control_room(p_->remote)&&send_bytes(p_->remote,nd::wire::encode({*ack,nd::Verb::subscribe_host_speech,0,0,0}))){
        p_->native_guest_host_speech_requested=true;p_->native_guest_host_speech_sent=now;++p_->native_guest_host_speech_attempts;
    }
    // Initial provider enablement may trail the native role admission.
    // Retry only ordinal-zero read-only subscription, bounded and once per
    // cadence, until an actual exact receipt (not merely a queued request).
    if(p_->native_guest_dialogue_reply||p_->native_guest_dialogue_ordinal||p_->native_guest_dialogue_outstanding||
       p_->native_guest_dialogue_subscribe_attempts>=4||
       (p_->native_guest_dialogue_subscribed&&now-p_->native_guest_dialogue_subscribed_at<std::chrono::milliseconds(700)))return true;
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,nd::wire::encode({*ack,nd::Verb::subscribe,0,0,0})))return false;
    p_->native_guest_dialogue_subscribed=true;p_->native_guest_dialogue_subscribed_at=now;++p_->native_guest_dialogue_subscribe_attempts;return true;
}
std::optional<native_guest_dialogue::Outcome> Endpoint::native_guest_dialogue_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    namespace nr=native_guest_role;
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(Clock::now());const auto& reply=p_->native_guest_dialogue_reply;
    if(!role||!ack||!native_guest_dialogue::same_ack(*role,*ack)||!reply||!p_->native_guest_dialogue_subscribed||!p_->native_guest_role_ack||!nr::follows(reply->ack.scope,role->scope)||
       reply->ack.solved.role!=role->solved.role||reply->ack.solved.step>role->solved.step||reply->ack.sequence>p_->native_guest_role_ack||
       (native_guest_dialogue::has_offer(reply->value.status)&&!p_->native_guest_dialogue_outstanding&&
        Clock::now()-p_->native_guest_dialogue_received>=std::chrono::seconds(20)))return {};
    return reply->value;
}
bool Endpoint::submit_native_guest_dialogue(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner,
    native_guest_dialogue::Verb verb,std::uint64_t token,std::uint8_t row){
    namespace nd=native_guest_dialogue;
    const auto now=Clock::now();const auto current=native_guest_dialogue_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(now);
    // A choice might already be undergoing a real native item handoff. A
    // timeout does not clear the original ordinal, offer or prior outcome.
    // Only its exact final receipt or a genuinely new role can unblock input.
    if(!current||current->status==nd::Status::recovery||p_->dialogue_inventory_blocks_guest()||p_->sleep_blocks_guest()||!ack||!p_->remote||(verb==nd::Verb::subscribe||verb==nd::Verb::subscribe_host_speech)||p_->native_guest_dialogue_outstanding||
       p_->native_guest_dialogue_ordinal==UINT32_MAX||(p_->native_guest_dialogue_ordinal&&now-p_->native_guest_dialogue_sent<std::chrono::milliseconds(100)))return false;
    if(verb==nd::Verb::begin&&nd::has_offer(current->status))return false;
    if((verb==nd::Verb::choose||verb==nd::Verb::cancel)&&(!nd::has_offer(current->status)||token!=current->token||
       (verb==nd::Verb::choose&&row>=current->options.size())))return false;
    const nd::Request req{*ack,verb,p_->native_guest_dialogue_ordinal+1,token,row};
    if(!nd::valid(req)||!probe_control_room(p_->remote)||!send_bytes(p_->remote,nd::wire::encode(req)))return false;
    p_->native_guest_dialogue_ordinal=req.ordinal;p_->native_guest_dialogue_sent=now;p_->native_guest_dialogue_outstanding=req;p_->native_guest_dialogue_before=*current;return true;
}
std::optional<native_guest_dialogue::Outcome> Endpoint::native_guest_dialogue_current(const observer_control::Lease& lease)const{
    if(!lease.alive())return {};
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)&&p_->dialogue_host_ack(row.first,row.second,Clock::now())){
        const auto& d=row.second.control->native_guest.dialogue;if(d.subscribed)return d.current;
    }return {};
}
bool Endpoint::handle_native_guest_dialogue(const observer_control::Lease& lease,const std::function<native_guest_dialogue::Outcome(const native_guest_dialogue::Accepted&)>& handle){
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
    if(!lease.alive()||!handle)return false;
    std::optional<nd::Request> request;nd::Outcome before;std::uint64_t received{};
    // Only the owner thread consumes the exact pending request. Never retain
    // an ENet peer/probe reference across native callbacks.
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();auto ack=p_->dialogue_host_ack(row.first,row.second,now);
        auto& d=row.second.control->native_guest.dialogue;
        if(!ack||!d.subscribed||!d.pending||d.handling||d.response)return false;
        p_->dialogue_expire(row.second,now);if(!d.pending||d.response)return false;
        if(!nr::follows(d.pending->ack.scope,ack->scope)||d.pending->ack.solved.role!=ack->solved.role||
           d.pending->ack.sequence>ack->sequence||d.pending->ack.solved.step>ack->solved.step)return false;
        // A retained choice is not permission to act on an expired visit.
        // dialogue_expire leaves the outstanding pending offer intact; check
        // it again in the owner frame before the callback can have effects.
        const auto& pending=*d.pending;
        const auto inventory=p_->sleep_blocks_host(row.second)?std::optional<nd::Status>(nd::Status::stale):p_->dialogue_inventory_block_host(row.second);
        if(d.current.status==nd::Status::recovery||inventory){
            const auto status=d.current.status==nd::Status::recovery?nd::Status::recovery:*inventory;
            d.current={status,{},{},{},{},{}};d.response=std::make_pair(pending.ordinal,d.current);d.pending.reset();return false;
        }
        const bool current=nd::has_offer(d.current.status);
        if((pending.verb==nd::Verb::begin&&current)||
           ((pending.verb==nd::Verb::choose||pending.verb==nd::Verb::cancel)&&
            (!current||now>=d.expires||!p_->dialogue_contact(d.current.contact,now)||pending.token!=d.current.token||
             (pending.verb==nd::Verb::choose&&pending.row>=d.current.options.size())))){
            d.current={nd::Status::stale,{},{},{},{},{}};
            d.response=std::make_pair(pending.ordinal,d.current);d.pending.reset();return false;
        }
        // Bound native owner work by actual admission time, not two
        // separately jittering packet-arrival and client-send intervals.
        // Leave the original request timestamp untouched, so dialogue_expire
        // and Accepted::live still enforce the same 1800 ms arrival deadline.
        if(d.accepted_at!=Clock::time_point{}&&(now<d.accepted_at||now-d.accepted_at<std::chrono::milliseconds(100)))return false;
        if(!probe_control_room(row.first,pending.verb==nd::Verb::begin?nd::wire::limit:nd::wire::ordinary_limit))return false;
        request=*d.pending;before=d.current;received=native_guest_motion::millis(d.request_at);d.pending.reset();d.handling=true;d.accepted_at=now;break;
    }
    if(!request)return false;
    const nd::Accepted intent(lease,*request,received);
    nd::Outcome result;
    try{if(intent.live(native_guest_motion::millis()))result=handle(intent);}catch(...){result={nd::Status::recovery,{},{},{},{},{}};}
    // An actual native owner can close/revoke after applying a quest. Do
    // not send anything to a replacement role or implicitly free a pending
    // native transaction. Deferred is a single LOCAL owner reservation.
    const bool defer=nd::defer_choice(*request,before,result);
    const auto now=Clock::now();
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& d=row.second.control->native_guest.dialogue;
        if(defer){
            if(!d.subscribed||!d.handling||d.pending||d.response||d.deferred||d.seen!=request->ordinal||!(d.current==before))return false;
            d.deferred.emplace(Impl::NativeGuestStage::DialogueStage::DeferredChoice{*request,std::move(before)});return true;
        }
        if(result.status==nd::Status::pending)result={nd::Status::recovery,{},{},{},{},{}};
        return p_->finish_native_guest_dialogue(row.first,row.second,lease,*request,before,std::move(result),false,now);
    }return false;
}
std::optional<native_guest_dialogue::Request> Endpoint::native_guest_dialogue_deferred(const observer_control::Lease& lease)const{
    if(!lease.alive())return {};
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto ack=p_->dialogue_host_ack(row.first,row.second,Clock::now());const auto& d=row.second.control->native_guest.dialogue;
        if(ack&&!d.completed&&p_->deferred_dialogue_current(d,*ack))return d.deferred->request;
    }return {};
}
bool Endpoint::native_guest_dialogue_retained(const observer_control::Lease& lease,const native_guest_dialogue::Request& request)const{
    namespace nd=native_guest_dialogue;
    if(!lease.alive()||!nd::valid(request))return false;
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto ack=p_->dialogue_host_retained_ack(row.first,row.second,Clock::now());const auto& d=row.second.control->native_guest.dialogue;
        return ack&&!d.completed&&p_->deferred_dialogue_current(d,*ack)&&nd::same_request(d.deferred->request,request);
    }return false;
}
bool Endpoint::complete_native_guest_dialogue(const observer_control::Lease& lease,const native_guest_dialogue::Request& request,native_guest_dialogue::Outcome result){
    namespace nd=native_guest_dialogue;
    if(!lease.alive()||!nd::valid(request)||!nd::valid(result)||result.status==nd::Status::idle)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();const auto ack=p_->dialogue_host_ack(row.first,row.second,now);auto& d=row.second.control->native_guest.dialogue;
        if(!ack||d.completed||!p_->deferred_dialogue_current(d,*ack)||!nd::same_request(d.deferred->request,request))return false;
        // Copy the immutable request/offer before the helper retires the
        // retained slot. The native provider may retry this receipt, never
        // the transaction, while the exact ACK is temporarily unavailable.
        const auto original=*d.deferred;
        return p_->finish_native_guest_dialogue(row.first,row.second,lease,original.request,original.before,std::move(result),true,now);
    }return false;
}
std::vector<native_guest_dialogue::Event> Endpoint::take_native_guest_dialogue_events(){
    if(!p_->server||!p_->dropin||!p_->native_guest_dialogue_enabled||!ground_generation()){p_->native_guest_dialogue_host_events.clear();return {};}
    std::vector<native_guest_dialogue::Event> out(p_->native_guest_dialogue_host_events.begin(),p_->native_guest_dialogue_host_events.end());
    p_->native_guest_dialogue_host_events.clear();return out;
}
std::vector<native_guest_dialogue::Event> Endpoint::take_native_guest_dialogue_events(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace nr=native_guest_role;
    const auto role=native_guest_role_view(verified,local,grant,owner);std::vector<native_guest_dialogue::Event> out;
    if(role&&p_->native_guest_dialogue_subscribed)for(auto& event:p_->native_guest_dialogue_guest_events)
        if(nr::follows(event.ack.scope,role->scope)&&event.ack.solved.role==role->solved.role&&event.ack.sequence<=p_->native_guest_role_ack)out.push_back(std::move(event));
    p_->native_guest_dialogue_guest_events.clear();return out;
}

bool Endpoint::enable_native_guest_dialogue_host(){
    if(!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address||!is_ready()||!ground_generation())return false;
    p_->native_guest_dialogue_enabled=true;return true;
}
bool Endpoint::subscribe_native_guest_dialogue(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace nd=native_guest_dialogue;
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(Clock::now());
    if(!role||!ack||!nd::same_ack(*role,*ack)||!p_->remote)return false;
    if(p_->native_guest_dialogue_subscribed)return true;
    if(enet_list_size(&p_->remote->outgoingCommands)>=24||!send_bytes(p_->remote,nd::wire::encode({*ack,nd::Verb::subscribe,0,0,0})))return false;
    p_->native_guest_dialogue_subscribed=true;return true;
}
std::optional<native_guest_dialogue::Outcome> Endpoint::native_guest_dialogue_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    namespace nr=native_guest_role;
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto& reply=p_->native_guest_dialogue_reply;
    if(!role||!reply||!p_->native_guest_dialogue_subscribed||!p_->native_guest_role_ack||!nr::follows(reply->ack.scope,role->scope)||
       reply->ack.solved.role!=role->solved.role||reply->ack.sequence>p_->native_guest_role_ack||
       (native_guest_dialogue::has_offer(reply->value.status)&&Clock::now()-p_->native_guest_dialogue_received>=std::chrono::seconds(20)))return {};
    return reply->value;
}
bool Endpoint::submit_native_guest_dialogue(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner,
    native_guest_dialogue::Verb verb,std::uint64_t token,std::uint8_t row){
    namespace nd=native_guest_dialogue;
    const auto now=Clock::now();const auto current=native_guest_dialogue_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(now);
    // A timed-out request is not retried automatically. A subsequent
    // deliberate key press may use a NEW ordinal; the old token still must
    // match the host's actual offer and cannot replay a committed quest.
    if(p_->native_guest_dialogue_outstanding&&now-p_->native_guest_dialogue_sent>=std::chrono::seconds(3)){
        p_->native_guest_dialogue_outstanding.reset();p_->native_guest_dialogue_before.reset();
    }
    if(!current||!ack||!p_->remote||verb==nd::Verb::subscribe||p_->native_guest_dialogue_outstanding||
       p_->native_guest_dialogue_ordinal==UINT32_MAX||(p_->native_guest_dialogue_ordinal&&now-p_->native_guest_dialogue_sent<std::chrono::milliseconds(100)))return false;
    if(verb==nd::Verb::begin&&nd::has_offer(current->status))return false;
    if((verb==nd::Verb::choose||verb==nd::Verb::cancel)&&(!nd::has_offer(current->status)||token!=current->token||
       (verb==nd::Verb::choose&&row>=current->options.size())))return false;
    const nd::Request req{*ack,verb,p_->native_guest_dialogue_ordinal+1,token,row};
    if(!nd::valid(req)||enet_list_size(&p_->remote->outgoingCommands)>=24||!send_bytes(p_->remote,nd::wire::encode(req)))return false;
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
        if(!nr::same_owner(d.pending->ack.scope,ack->scope)||d.pending->ack.solved.role!=ack->solved.role)return false;
        // A retained choice is not permission to act on an expired visit.
        // dialogue_expire leaves the outstanding pending offer intact; check
        // it again in the owner frame before the callback can have effects.
        const auto& pending=*d.pending;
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
        if(row.first->reliableDataInTransit>=12288||enet_list_size(&row.first->outgoingCommands)>=24)return false;
        request=*d.pending;before=d.current;received=native_guest_motion::millis(d.request_at);d.pending.reset();d.handling=true;d.accepted_at=now;break;
    }
    if(!request)return false;
    const nd::Accepted intent(lease,*request,received);
    nd::Outcome result;
    try{if(intent.live(native_guest_motion::millis()))result=handle(intent);}catch(...){result={nd::Status::recovery,{},{},{},{},{}};}
    // An actual native owner can close/revoke after applying a quest; no stale
    // transport result or replay is emitted on a replacement role.
    const auto now=Clock::now();
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto ack=p_->dialogue_host_ack(row.first,row.second,now);auto& d=row.second.control->native_guest.dialogue;
        if(!ack||!d.subscribed||!d.handling||!nr::same_owner(request->ack.scope,ack->scope)||request->ack.solved.role!=ack->solved.role){d.handling=false;return false;}
        // An unrelated out-of-order packet cannot extend this native action.
        // Seen ordinals are consumed before enqueue; only the claimed request
        // is resolved here, even if a duplicate/new request arrived reentrantly.
        d.handling=false;
        if(!nd::follows_request(*request,before,result)||
           ((nd::has_offer(result.status)||nd::accepted(result.status))&&!p_->dialogue_contact(result.contact,now)))result={nd::Status::denied,{},{},{},{},{}};
        d.current=result;d.expires=now+std::chrono::seconds(20);d.response=std::make_pair(request->ordinal,result);
        if(nd::accepted(result.status)&&p_->native_guest_dialogue_host_seq!=UINT32_MAX){
            nd::Event event{*ack,++p_->native_guest_dialogue_host_seq,lease.peer(),result.contact,result.selected,result.npc_reply,result.status==nd::Status::committed};
            if(nd::valid(event)){
                if(p_->native_guest_dialogue_host_events.size()>=8)p_->native_guest_dialogue_host_events.pop_front();
                p_->native_guest_dialogue_host_events.push_back(event);
                for(auto& other:p_->probes){
                    auto recipient=p_->dialogue_host_ack(other.first,other.second,now);if(!recipient||recipient->scope.world!=ack->scope.world||
                       !other.second.control->native_guest.dialogue.subscribed||other.second.control->lease.offer().campaign!=lease.offer().campaign||
                       other.second.control->lease.offer().base.level!=lease.offer().base.level)continue;
                    auto& queue=other.second.control->native_guest.dialogue.events;
                    if(queue.size()>=8)queue.pop_front();
                    event.ack=*recipient;queue.emplace_back(now,event);
                }
            }
        }
        return true;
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

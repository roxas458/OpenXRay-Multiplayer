// OV7 dedicated current ACKed managed role stream. No native callback is
// executed from ENet poll, and no pending observer action becomes a quest.
std::optional<native_guest_role::Frame> dialogue_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!native_guest_dialogue_enabled||!host_role_live(peer,p,now))return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||!r.ack_sequence||now<r.acknowledged->at||now-r.acknowledged->at>=native_guest_view_ttl)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
std::optional<native_guest_role::Frame> dialogue_guest_ack(Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!guest_role_scope(now)||!native_guest_role_ack)return {};
    auto frame=native_guest_role_mirror.view();
    if(!frame||frame->sequence!=native_guest_role_ack||now-native_guest_role_received>=native_guest_view_ttl)return {};
    frame->op=nr::Op::acknowledge;return frame;
}
bool dialogue_contact(const native_guest_dialogue::Contact& contact,Clock::time_point now)const{
    const auto a=campaign.agent(contact.agent);
    return a&&live_npc(contact.agent)&&a->story==contact.story&&a->level==level()&&a->life==AgentLife::alive&&
        agent_roster_sampled!=Clock::time_point{}&&now-agent_roster_sampled<std::chrono::seconds(3)&&agent_roster_host.complete;
}
void dialogue_expire(Probe& p,Clock::time_point now){
    namespace nd=native_guest_dialogue;
    auto& d=p.control->native_guest.dialogue;
    if(d.pending&&(now<d.request_at||now-d.request_at>=std::chrono::milliseconds(1800))){
        d.response=std::make_pair(d.pending->ordinal,nd::Outcome{nd::Status::stale,{},{},{},{},{}});
        d.pending.reset();d.current={nd::Status::stale,{},{},{},{},{}};
    }
    if(nd::has_offer(d.current.status)&&!d.handling&&!d.pending&&(now>=d.expires||!dialogue_contact(d.current.contact,now))){
        // Never send an already-expired offer from an old queued reply.
        if(d.response&&d.response->first){
            d.current={nd::Status::stale,{},{},{},{},{}};
            d.response->second=d.current;
        }else{d.current={nd::Status::idle,{},{},{},{},{}};d.response=std::make_pair(0u,d.current);}
    }
}
void flush_native_guest_dialogue(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace nd=native_guest_dialogue;
    if(!p.control)return;
    auto& d=p.control->native_guest.dialogue;
    if(!d.subscribed)return;
    auto ack=dialogue_host_ack(peer,p,now);
    if(!ack){d={};return;}
    dialogue_expire(p,now);
    if(d.response&&probe_control_room(peer,nd::wire::limit)){
        if(d.sent==UINT32_MAX){d={};return;}
        const nd::Reply reply{*ack,d.sent+1,d.response->first,d.response->second};
        if(send_bytes(peer,nd::wire::encode(reply))){++d.sent;d.response.reset();}
    }
    // Speech is bounded and lower priority than either private receipt;
    // do not enqueue all eight lines ahead of upcoming authoritative work.
    while(!d.events.empty()&&now-d.events.front().first>=std::chrono::seconds(10))d.events.pop_front();
    if(!d.response&&!d.events.empty()&&probe_pose_room(peer,nd::wire::limit)){
        auto e=d.events.front().second;e.ack=*ack;
        if(send_bytes(peer,nd::wire::encode(e)))d.events.pop_front();
    }
}
bool service_native_guest_dialogue(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    if(server){
        const auto req=nd::wire::request(d,n);if(!req)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        auto ack=dialogue_host_ack(e.peer,p,now);if(!ack||!nd::same_ack(*ack,req->ack))return true;
        auto& stage=p.control->native_guest.dialogue;
        if(req->verb==nd::Verb::subscribe){
            if(!stage.subscribed){stage.subscribed=true;stage.response=std::make_pair(0u,stage.current);}
            return true;
        }
        if(!stage.subscribed||req->ordinal<=stage.seen)return true;
        stage.seen=req->ordinal;
        if(stage.pending||stage.handling||stage.response)return true; // one in-flight
        const bool current=nd::has_offer(stage.current.status);
        if((req->verb==nd::Verb::begin&&current)||
           ((req->verb==nd::Verb::choose||req->verb==nd::Verb::cancel)&&
            (!current||req->token!=stage.current.token||(req->verb==nd::Verb::choose&&req->row>=stage.current.options.size())))){
            stage.current={nd::Status::stale,{},{},{},{},{}};
            stage.response=std::make_pair(req->ordinal,stage.current);return true;
        }
        // A valid next choice may arrive sooner than the sender's cadence
        // due to RTT variation or ENet batching. Retain its exact original
        // arrival in the one pending slot. The owner frame paces admission.
        stage.pending=*req;stage.request_at=now;return true;
    }
    if(e.peer!=remote||!native_guest_dialogue_subscribed)return true;
    const auto current=guest_role_scope(now);const auto latest=native_guest_role_mirror.view();
    if(!current||!latest||!native_guest_role_ack||now-native_guest_role_received>=native_guest_view_ttl)return true;
    auto owned=[&](const nr::Frame& ack){return nr::follows(ack.scope,*current)&&ack.solved.role==latest->solved.role&&ack.sequence<=native_guest_role_ack;};
    if(auto reply=nd::wire::reply(d,n)){
        if(!owned(reply->ack)||(native_guest_dialogue_reply&&reply->sequence<=native_guest_dialogue_reply->sequence))return true;
        if(reply->request){
            if(!native_guest_dialogue_outstanding||reply->request!=native_guest_dialogue_outstanding->ordinal)return true;
            if(!native_guest_dialogue_before||!nd::follows_request(*native_guest_dialogue_outstanding,*native_guest_dialogue_before,reply->value))return false;
            native_guest_dialogue_outstanding.reset();native_guest_dialogue_before.reset();
        }else if(reply->value.status!=nd::Status::idle)return false;
        native_guest_dialogue_reply=std::move(reply);native_guest_dialogue_received=now;return true;
    }
    if(auto event=nd::wire::event(d,n)){
        if(!owned(event->ack)||event->sequence<=native_guest_dialogue_event_seq)return true;
        native_guest_dialogue_event_seq=event->sequence;
        if(native_guest_dialogue_guest_events.size()>=8)native_guest_dialogue_guest_events.pop_front();
        native_guest_dialogue_guest_events.push_back(std::move(*event));return true;
    }
    return false;
}

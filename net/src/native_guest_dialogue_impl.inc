static_assert(native_guest_dialogue::wire::limit<=max_offer_packet,"Full original NPC opening must fit the actual local ENet packet cap");
// OV17 dedicated current ACKed managed role stream. No native callback is
// executed from ENet poll, and no pending observer action becomes a quest.
// The role lifetime is measured from actual ACK arrival; permissions are
// deliberately shorter, measured from the original grant issue. At WAN RTT
// these checks can briefly disagree without any owner/world/socket change.
// This helper is retention-only: the old frame cannot admit/send an action.
std::optional<native_guest_role::Frame> dialogue_host_retained_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!native_guest_dialogue_enabled||!host_role_live(peer,p,now))return {};
    const auto current=host_role_scope(peer,p,now);if(!current)return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||!r.ack_sequence||r.ack_sequence!=r.acknowledged->frame.sequence||!r.solved||
       now<r.acknowledged->at||!nr::follows(r.acknowledged->frame.scope,*current)||
       r.acknowledged->frame.solved.role!=r.solved->role||r.acknowledged->frame.solved.step>r.solved->step)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
std::optional<native_guest_role::Frame> dialogue_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto frame=dialogue_host_retained_ack(peer,p,now);if(!frame)return {};
    const auto& r=p.control->native_guest.role;
    if(now-r.acknowledged->at>=native_guest_view_ttl)return {};
    return frame;
}
// Only an actual issued copy on this still-live original socket may identify
// an aged request for a definite no-effect stale receipt. It never grants
// dialogue authority; exact current ACK is independently required below.
bool dialogue_issued_request_known(ENetPeer* peer,const Probe& p,const native_guest_role::Frame& request,Clock::time_point now)const{
    namespace nr=native_guest_role;namespace nd=native_guest_dialogue;
    if(!dialogue_host_retained_ack(peer,p,now))return false;
    const auto current=host_role_scope(peer,p,now);const auto& role=p.control->native_guest.role;
    if(!current||!role.solved||!nr::follows(request.scope,*current)||request.solved.role!=role.solved->role||request.solved.step>role.solved->step)return false;
    for(const auto& issued:role.issued)if(issued&&now>=issued->at&&nd::same_ack(issued->frame,request))return true;
    return false;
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
    const auto* person=script_dialogue::rule(contact.script);
    // Only the host owner frame can mint a generic contact. The wire
    // carries the existing canonical incarnation, not a client alias or
    // arbitrary section. All effects re-read its actual registry identity.
    return native_guest_dialogue::valid(contact)&&a&&live_npc(contact.agent)&&a->story==contact.story&&
        (!native_guest_dialogue::script_only(contact)||(a->kind==AgentKind::stalker&&a->section&&
            (script_dialogue::is_generic(contact.script)||(person&&a->section==section_id(person->key)))))&&a->level==level()&&a->life==AgentLife::alive&&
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
// Shared completion for synchronous dialogue and a deferred native choice.
// This resolves only the originally consumed ordinal and untouched offer.
// No new request, local effect, synthetic receipt or event can arise here.
bool dialogue_choice_current(const NativeGuestStage::DialogueStage& d,const native_guest_dialogue::Request& request,
    const native_guest_dialogue::Outcome& before,const native_guest_role::Frame& ack)const{
    namespace nr=native_guest_role;namespace nd=native_guest_dialogue;
    return d.subscribed&&d.handling&&!d.pending&&!d.response&&d.current==before&&d.seen==request.ordinal&&
        d.receipt_request&&nd::same_request(*d.receipt_request,request)&&
        nr::follows(request.ack.scope,ack.scope)&&request.ack.solved.role==ack.solved.role&&
        request.ack.sequence<=ack.sequence&&request.ack.solved.step<=ack.solved.step;
}
bool deferred_dialogue_current(const NativeGuestStage::DialogueStage& d,const native_guest_role::Frame& ack)const{
    namespace nd=native_guest_dialogue;
    if(!d.deferred)return false;
    const auto& request=d.deferred->request;const auto& before=d.deferred->before;
    return request.verb==nd::Verb::choose&&nd::has_offer(before.status)&&request.token==before.token&&request.row<before.options.size()&&
        dialogue_choice_current(d,request,before,ack);
}
// Presentation is optional. No speech string/deque allocation, not even
// an individual recipient's failure, may invalidate the terminal receipt.
void publish_completed_dialogue_speech(const observer_control::Lease& lease,const native_guest_role::Frame& ack,
    const native_guest_dialogue::Outcome& result,Clock::time_point at,Clock::time_point now)noexcept{
    namespace nd=native_guest_dialogue;
    if(!nd::accepted(result.status)||native_guest_dialogue_host_seq==UINT32_MAX||now<at||now-at>=std::chrono::seconds(10))return;
    try{
        nd::Event event{ack,native_guest_dialogue_host_seq+1,lease.peer(),result.contact,result.selected,result.npc_reply,result.status==nd::Status::committed};
        if(!nd::valid(event))return;
        ++native_guest_dialogue_host_seq;
        try{
            native_guest_dialogue_host_events.push_back(event);
            if(native_guest_dialogue_host_events.size()>8)native_guest_dialogue_host_events.pop_front();
        }catch(...){}
        for(auto& other:probes)try{
            auto recipient=dialogue_host_ack(other.first,other.second,now);if(!recipient||recipient->scope.world!=ack.scope.world||
                !other.second.control->native_guest.dialogue.subscribed||other.second.control->lease.offer().campaign!=lease.offer().campaign||
                other.second.control->lease.offer().base.level!=lease.offer().base.level)continue;
            auto& queue=other.second.control->native_guest.dialogue.events;
            event.ack=*recipient;queue.emplace_back(at,event);
            if(queue.size()>8)queue.pop_front();
        }catch(...){}
    }catch(...){}
}
// Only an accepted local host stock UI choice may call this presentation
// observer. The existing original quest path has already executed; no guest
// request, replayed callback, native UI or quest mutation is introduced.
void publish_native_host_dialogue_speech(const native_guest_dialogue::Contact& contact,const std::string& line,Clock::time_point now)noexcept{
    namespace nd=native_guest_dialogue;
    if(nd::script_only(contact))return; // observations from the local UI keep their original native-story contract
    publish_checkpoint_native_host_dialogue_speech(contact,line,now); // same successful original UI observation, separate signed OL lane
    if(!native_guest_dialogue_enabled||native_guest_dialogue_host_seq==UINT32_MAX||!nd::valid(contact)||!valid_dialogue_label(line,dialogue_observed_text_max))return;
    try{
        if(!dialogue_contact(contact,now))return;
        const auto seq=native_guest_dialogue_host_seq+1;
        bool queued=false;
        for(auto& row:probes)try{
            auto ack=dialogue_host_ack(row.first,row.second,now);if(!ack||ack->scope.world!=ground_generation||!row.second.control)continue;
            auto& stage=row.second.control->native_guest.dialogue;
            if(!stage.subscribed||!stage.host_speech||row.second.control->lease.offer().base.level!=level())continue;
            nd::Event event{*ack,seq,1,contact,line,{},false};
            if(!nd::valid(event))continue;
            auto& queue=stage.events;queue.emplace_back(now,std::move(event));queued=true;
            if(queue.size()>8)queue.pop_front();
        }catch(...){}
        if(queued)native_guest_dialogue_host_seq=seq;
    }catch(...){}
}
bool stage_native_dialogue_completion(Probe& p,Clock::time_point now){
    namespace nd=native_guest_dialogue;
    if(!p.control)return false;
    auto& d=p.control->native_guest.dialogue;
    if(!d.completed||!d.handling||d.pending||d.response||!d.receipt_request||
       !nd::same_request(d.completed->request,*d.receipt_request)||d.seen!=d.completed->request.ordinal)return false;
    const auto at=d.completed->at;const auto ack=d.completed->ack;
    auto prepared=nd::stage_completion_receipt(d.completed->request.ordinal,d.completed->value);
    if(!prepared)return false; // original stays immutable; only pure staging retries
    // Both allocations succeeded. Remaining terminal state changes are
    // no-throw moves; do not retire a real original reservation earlier.
    static_assert(noexcept(d.current=std::move(prepared->current)));
    static_assert(noexcept(d.response=std::move(prepared->response)));
    d.current=std::move(prepared->current);d.response=std::move(prepared->response);
    d.expires=at+std::chrono::seconds(20);
    d.handling=false;d.deferred.reset();d.completed.reset();
    publish_completed_dialogue_speech(p.control->lease,ack,d.current,at,now);
    return true;
}
bool finish_native_guest_dialogue(ENetPeer* peer,Probe& p,const observer_control::Lease& lease,const native_guest_dialogue::Request& request,
    const native_guest_dialogue::Outcome& before,native_guest_dialogue::Outcome result,bool deferred,Clock::time_point now){
    namespace nd=native_guest_dialogue;
    // A real synchronous owner callback has already returned. The original
    // grant's issue age can cross its short deadline during that callback,
    // while the same role/lease remains live. Preserve only this completed
    // original receipt; fresh ACK is still required to send it. Deferred
    // finalization retains its additional current ACK gate.
    const auto ack=deferred?dialogue_host_ack(peer,p,now):dialogue_host_retained_ack(peer,p,now);
    if(!ack||!p.control||!p.control->lease.same_lifetime(lease))return false;
    auto& d=p.control->native_guest.dialogue;
    if(!dialogue_choice_current(d,request,before,*ack)||deferred!=bool(d.deferred))return false;
    if(d.completed)return false; // transport already owns this immutable terminal result
    // Either completed native owner path may have already committed the
    // real original item/quest transaction before the periodic presentation
    // census changes. Original contact and choice remain historical facts.
    // This is not permission to make a new offer, accept a new choice, or
    // execute any effect. New offers and noncommitted speech still require
    // the actual current census. An exact native committed receipt is never
    // rewritten to a misleading no-effect denial.
    const bool historical_commit=result.status==nd::Status::committed;
    if(!nd::follows_request(request,before,result)||nd::script_only(result.contact)||
       (!historical_commit&&(nd::has_offer(result.status)||nd::accepted(result.status))&&!dialogue_contact(result.contact,now)))
        // A provider claiming a commit with inconsistent exact proof may
        // already have changed native state; only recovery is truthful.
        result={deferred||historical_commit?nd::Status::recovery:nd::Status::denied,{},{},{},{},{}};
    // A native callback has already returned. Capture its validated result
    // by no-throw move, even if a later copy for delivery cannot allocate.
    // Once this exact slot owns the result, the native provider may retire
    // its local final; only the reliable transport staging retries.
    d.completed.emplace(NativeGuestStage::DialogueStage::CompletedChoice{request,*ack,std::move(result),now});
    (void)stage_native_dialogue_completion(p,now);
    return true;
}
void flush_native_guest_dialogue(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace nd=native_guest_dialogue;
    if(!p.control)return;
    auto& d=p.control->native_guest.dialogue;
    if(!d.subscribed)return;
    const auto retained=dialogue_host_retained_ack(peer,p,now);
    if(!retained||(d.deferred&&!deferred_dialogue_current(d,*retained))){d={};return;}
    if(d.completed&&!stage_native_dialogue_completion(p,now))return;
    // Same exact live role, original issued ACK may be temporarily stale.
    // Preserve its one consumed ordinal, immutable offer and any native
    // deferred or queued final result. Unconsumed requests/visits keep their
    // original expiry; no native callback, send or lifetime refresh here.
    dialogue_expire(p,now);
    const auto ack=dialogue_host_ack(peer,p,now);
    if(!ack)return;
    if(d.response&&probe_control_room(peer,nd::wire::receipt_budget(d.response->second))){
        if(d.sent==UINT32_MAX){d={};return;}
        if(d.response->first&&(!d.receipt_request||d.receipt_request->ordinal!=d.response->first||
            !nd::receipt_ack_follows(d.receipt_request->ack,*ack)))return;
        try{
            const nd::Reply reply{*ack,d.sent+1,d.response->first,d.response->second};
            const auto bytes=nd::wire::encode(reply);
            if(!bytes.empty()&&send_bytes(peer,bytes)){++d.sent;d.response.reset();d.receipt_request.reset();}
        }catch(...){} // same immutable receipt remains queued, no native retry
    }
    // Speech is bounded and lower priority than either private receipt;
    // do not enqueue all eight lines ahead of upcoming authoritative work.
    while(!d.events.empty()&&now-d.events.front().first>=std::chrono::seconds(10))d.events.pop_front();
    if(!d.response&&!d.events.empty()&&probe_pose_room(peer,nd::wire::ordinary_limit)){
        try{auto e=d.events.front().second;e.ack=*ack;
            const auto bytes=nd::wire::encode(e);if(!bytes.empty()&&send_bytes(peer,bytes))d.events.pop_front();
        }catch(...){} // optional speech cannot affect receipt delivery
    }
}
// Typed dialogue and actual personal inventory are independently reliable
// lanes, but their effects share one exact managed bag. No mutation may
// overtake a pending R/T/Y/supply action (including a deferred handoff).
// Read-only ordinal-zero subscriptions remain independent.
bool dialogue_inventory_blocks_guest()const{
    namespace na=native_guest_action;
    return bool(native_guest_action_outstanding)||
        (native_guest_action_response&&native_guest_action_response->value.status==na::Status::recovery);
}
std::optional<native_guest_dialogue::Status> dialogue_inventory_block_host(const Probe& p)const{
    namespace nd=native_guest_dialogue;namespace na=native_guest_action;
    if(!p.control)return nd::Status::stale;
    const auto& a=p.control->native_guest.managed_action;
    if(a.recovery||(a.response&&a.response->second.status==na::Status::recovery))return nd::Status::recovery;
    if((a.pending&&!na::subscription(a.pending->verb))||a.deferred||(a.handling&&a.seen)||(a.response&&a.response->first))return nd::Status::stale;
    return {};
}
bool service_native_guest_dialogue(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    if(server){
        const auto req=nd::wire::request(d,n);if(!req)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        const auto retained=dialogue_host_retained_ack(e.peer,p,now);if(!retained)return true;
        const bool exact_ack=nd::same_ack(*retained,req->ack);
        if(!exact_ack&&!dialogue_issued_request_known(e.peer,p,req->ack,now))return true;
        const auto ack=dialogue_host_ack(e.peer,p,now);
        auto& stage=p.control->native_guest.dialogue;
        if(req->verb==nd::Verb::subscribe_host_speech){
            if(ack&&exact_ack&&stage.subscribed)stage.host_speech=true;
            return true;
        }
        if(req->verb==nd::Verb::subscribe){
            if(!ack||!exact_ack)return true;
            if(!stage.subscribed)stage.subscribed=true;
            // Only a read-only retry before ANY real ordinal may request
            // another idle. Never overwrite an actual offer or receipt.
            if(!stage.seen&&!stage.pending&&!stage.handling&&!stage.response&&stage.current.status==nd::Status::idle)
                stage.response=std::make_pair(0u,stage.current);
            return true;
        }
        if(!stage.subscribed||stage.seen==UINT32_MAX||req->ordinal!=stage.seen+1)return true;
        if(stage.pending||stage.handling||(stage.response&&(stage.response->first||stage.response->second.status!=nd::Status::idle)))return true;
        // A redundant idle queued by a retry may be superseded, but not a
        // real ordinal or offer. Record the original request before any
        // result; it remains scoped until the exact fresh-ACK reply queues.
        if(stage.response)stage.response.reset();
        stage.seen=req->ordinal;stage.receipt_request=*req;
        if(!ack||!exact_ack){
            const auto status=stage.current.status==nd::Status::recovery?nd::Status::recovery:nd::Status::stale;
            stage.current={status,{},{},{},{},{}};stage.response=std::make_pair(req->ordinal,stage.current);return true;
        }
        const auto inventory=sleep_blocks_host(p)?std::optional<nd::Status>(nd::Status::stale):dialogue_inventory_block_host(p);
        if(stage.current.status==nd::Status::recovery||inventory){
            // Return the exact rejected ordinal; never queue old input to
            // replay after the other lane clears or erase deferred work.
            const auto status=stage.current.status==nd::Status::recovery?nd::Status::recovery:*inventory;
            stage.current={status,{},{},{},{},{}};stage.response=std::make_pair(req->ordinal,stage.current);return true;
        }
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
    // A reliably delivered historical receipt must not vanish because a
    // display source is briefly stale. Exact same retained owner only; the
    // UI and every new input independently require a CURRENT acknowledged
    // role. Optional speech events still use their original fresh scope.
    if(auto reply=nd::wire::reply(d,n)){
        if(!action_guest_retained(reply->ack)||(native_guest_dialogue_reply&&reply->sequence<=native_guest_dialogue_reply->sequence))return true;
        if(reply->request){
            if(!native_guest_dialogue_outstanding||reply->request!=native_guest_dialogue_outstanding->ordinal||
               !nd::receipt_ack_follows(native_guest_dialogue_outstanding->ack,reply->ack))return true;
            if(!native_guest_dialogue_before||!nd::follows_request(*native_guest_dialogue_outstanding,*native_guest_dialogue_before,reply->value))return false;
            native_guest_dialogue_outstanding.reset();native_guest_dialogue_before.reset();
        }else{
            if(reply->value.status!=nd::Status::idle)return false;
            if(native_guest_dialogue_outstanding)return true; // idle must not supersede pending real choice
        }
        native_guest_dialogue_reply=std::move(reply);native_guest_dialogue_received=now;return true;
    }
    if(auto event=nd::wire::event(d,n)){
        if(!action_guest_owns(event->ack,now)||event->sequence<=native_guest_dialogue_event_seq)return true;
        if(event->speaker==1&&!native_guest_host_speech_requested)return true;
        if(event->speaker==1)native_guest_host_speech_seen=true;
        native_guest_dialogue_event_seq=event->sequence;
        if(native_guest_dialogue_guest_events.size()>=8)native_guest_dialogue_guest_events.pop_front();
        native_guest_dialogue_guest_events.push_back(std::move(*event));return true;
    }
    return false;
}

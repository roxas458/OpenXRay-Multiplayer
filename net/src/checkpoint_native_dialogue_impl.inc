std::optional<native_guest_role::Frame> checkpoint_dialogue_host_ack(const CheckpointPeer& row,Clock::time_point now,bool fresh=true)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    if(row.phase!=checkpoint_transfer::Phase::complete||!row.selected||!row.control.lane||!row.pending_link||!row.pending_link->armed||
       !checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now)||!checkpoint_actor_row_open(row,now))return {};
    const auto& lane=*row.control.lane;const auto* grant=checkpoint_host_grant(row);
    if(!grant||!observer_action::same(grant->binding(),lane.member)||!row.pending_link->armed->same_lifetime(lane.lease)||
       !lane.acknowledged||now<lane.ack_at||now<lane.acknowledged->at||
       (fresh&&(now-lane.ack_at>=rm::source_ttl||now-lane.acknowledged->at>=rm::source_ttl))||
       !nr::follows(lane.acknowledged->frame.scope,lane.scope)||lane.acknowledged->frame.solved.role!=lane.solved.role||
       lane.acknowledged->frame.solved.step>lane.solved.step)return {};
    auto ack=lane.acknowledged->frame;ack.op=nr::Op::acknowledge;return nr::valid(ack)?std::optional<nr::Frame>(ack):std::nullopt;
}
std::optional<native_guest_role::Frame> checkpoint_dialogue_guest_ack(Clock::time_point now,bool latest=true,bool fresh=true)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    if(!checkpoint_client_current(now)||!checkpoint_selected||!checkpoint_guest_grant()||!checkpoint_motion_guest||
       checkpoint_native.phase!=CheckpointNativePhase::active||!checkpoint_motion_guest_open(now))return {};
    const auto& local=*checkpoint_motion_guest;
    if(!local.feedback||!local.acknowledged||now<local.ack_at||(fresh&&now-local.ack_at>=rm::source_ttl)||
       (latest&&!rm::same(*local.feedback,*local.acknowledged)))return {};
    auto ack=local.acknowledged->grant;ack.op=nr::Op::acknowledge;return nr::valid(ack)?std::optional<nr::Frame>(ack):std::nullopt;
}
CheckpointPeer* checkpoint_dialogue_owner(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,bool fresh=true){
    if(receipt.side()!=checkpoint_transfer::NativeSide::host||!receipt.live()||!lease.alive()||
       !receipt.link_lifetime().same(lease.control_lifetime())||!remote_native_motion::matched_offer(receipt.offer(),lease.offer()))return nullptr;
    for(auto& row:checkpoint_peers){
        auto& current=row.second;if(!current.control.lane||!current.control.lane->lease.same_lifetime(lease))continue;
        const auto* grant=checkpoint_host_grant(current);
        if(row.first->host!=checkpoint_listener||row.first->state!=ENET_PEER_STATE_CONNECTED||!grant||!current.selected||
           !bootstrap::same(current.selected->offer,receipt.offer())||current.selected->digest!=receipt.digest()||current.selected->content!=receipt.content_digest()||
           !observer_action::same(grant->binding(),receipt.member())||!current.link.mark().same(receipt.link_lifetime())||
           !current.native.owner.same(receipt.owner_lifetime())||current.native.request_serial!=receipt.request_serial()||
           !checkpoint_dialogue_host_ack(current,Clock::now(),fresh))return nullptr;
        return &current;
    }return nullptr;
}
bool checkpoint_dialogue_provider_current(const CheckpointPeer& row,Clock::time_point now)const{
    const auto& d=row.dialogue;const auto ack=checkpoint_dialogue_host_ack(row,now);
    return d.provider&&ack&&now>=d.provider->at&&now-d.provider->at<remote_native_dialogue::provider_ttl&&
        native_guest_dialogue::receipt_ack_follows(d.provider->ack,*ack);
}
// Already consumed original choice on the same live authenticated native
// role only. Retention is wait/terminal-receipt preservation, not permission
// to perform a subsequent native custody operation.
bool checkpoint_dialogue_deferred_current(const CheckpointPeer& row,const native_guest_role::Frame& ack)const{
    namespace nd=native_guest_dialogue;
    const auto& d=row.dialogue;
    if(!d.subscribed||!d.deferred||!d.inflight||d.pending||d.response||!d.inflight->frame.intent||
       d.inflight->frame.basis!=d.reply_serial||!(d.current==d.inflight->before))return false;
    const auto& req=*d.inflight->frame.intent;
    return d.seen==req.ordinal&&req.verb==nd::Verb::choose&&nd::has_offer(d.inflight->before.status)&&
        req.token==d.inflight->before.token&&req.row<d.inflight->before.options.size()&&nd::receipt_ack_follows(req.ack,ack);
}
bool checkpoint_dialogue_inventory_busy(const CheckpointPeer& row)const noexcept{
    return row.gift.busy()||row.inventory.recovery||row.inventory.pending||row.inventory.inflight||row.inventory.response;
}
bool checkpoint_dialogue_blocks_inventory(const CheckpointPeer& row,Clock::time_point now)const noexcept{
    const auto& d=row.dialogue;return d.recovery||d.inflight||
        (d.pending&&d.pending->frame.intent->ordinal)||
        (d.response&&d.response->original.frame.intent->ordinal)||
        (native_guest_dialogue::has_offer(d.current.status)&&now<d.expires);
}
bool checkpoint_dialogue_blocks_inventory_guest(Clock::time_point now)const noexcept{
    if(!checkpoint_motion_guest)return false;const auto& d=checkpoint_motion_guest->dialogue;
    return (d.pending&&d.pending->intent->ordinal)||(d.reply&&(d.reply->value.status==native_guest_dialogue::Status::recovery||
        (native_guest_dialogue::has_offer(d.reply->value.status)&&now>=d.received_at&&now-d.received_at<remote_native_dialogue::offer_ttl)));
}
bool checkpoint_dialogue_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_dialogue::Frame packet,bool& sent){
    namespace rd=remote_native_dialogue;namespace ra=remote_member_auth;sent=false;
    const auto data=rd::wire::payload(packet);if(!peer||data.empty())return false;
    if(!bulk_room(peer,data.size()+32))return true;
    const auto tag=grant.sign(rd::host_to_guest(packet.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,packet.serial,data.data(),data.size());
    if(!tag)return false;packet.tag=*tag;
    if(!send_bytes(peer,rd::wire::encode(packet),0))return false;sent=true;return true;
}
bool checkpoint_dialogue_verify(const remote_member_auth::Grant& grant,const remote_native_dialogue::Frame& packet,bool host_side)const{
    namespace rd=remote_native_dialogue;namespace ra=remote_member_auth;
    if(rd::host_to_guest(packet.op)==host_side)return false;
    const auto data=rd::wire::payload(packet);return !data.empty()&&grant.verify(host_side?ra::Direction::guest_to_host:ra::Direction::host_to_guest,
        packet.serial,data.data(),data.size(),packet.tag);
}
bool checkpoint_dialogue_host_frame(CheckpointPeer& row,const remote_native_dialogue::Frame& packet,Clock::time_point now){
    namespace rd=remote_native_dialogue;namespace nd=native_guest_dialogue;
    const auto* grant=checkpoint_host_grant(row);const auto ack=checkpoint_dialogue_host_ack(row,now);
    if(!grant||!row.selected||packet.op!=rd::Op::intent||!(packet.checkpoint==row.selected->offer.token)||packet.request!=row.native.request_serial||!checkpoint_dialogue_verify(*grant,packet,true))return false;
    auto& d=row.dialogue;const auto& req=*packet.intent;
    const auto proof=checkpoint_ordered_ack(row,req.ack,ack,now);
    if(proof==remote_native_motion::AckDisposition::invalid||d.received==UINT64_MAX||packet.serial!=d.received+1||
       req.ack.scope.identity.member!=grant->binding().player()||d.pending||d.inflight||d.response)return false;
    if(req.verb==nd::Verb::subscribe){
        if(d.subscribed||d.seen||d.reply_serial)return false;
        d.pending=CheckpointDialoguePeer::Pending{packet,d.current,now};d.subscribed=true;d.received=packet.serial;return true;
    }
    if(!d.subscribed||!d.reply_serial||packet.basis!=d.reply_serial||d.seen==UINT32_MAX||req.ordinal!=d.seen+1)return false;
    auto before=d.current;const bool expired=nd::has_offer(before.status)&&now>=d.expires;
    if(req.verb==nd::Verb::begin&&expired)before={nd::Status::stale};
    if((req.verb==nd::Verb::begin&&nd::has_offer(before.status))||
       ((req.verb==nd::Verb::choose||req.verb==nd::Verb::cancel)&&(!nd::has_offer(before.status)||req.token!=before.token||
           (req.verb==nd::Verb::choose&&req.row>=before.options.size()))))return false;
    CheckpointDialoguePeer::Pending pending{packet,std::move(before),now};
    d.seen=req.ordinal;d.received=packet.serial;
    // Valid but aged request: definite no-effect receipt. No provider
    // callback, arbitrary target, text, script or stock packet from ingress.
    if(d.recovery||native_party_sleep_active()||(checkpoint_load_vote_blocks(row)||checkpoint_sleep_blocks(row))||checkpoint_dialogue_inventory_busy(row)||!checkpoint_dialogue_provider_current(row,now)||
       proof!=remote_native_motion::AckDisposition::fresh||!ack||!nd::same_ack(req.ack,*ack)||(expired&&req.verb!=nd::Verb::begin)){
        d.response=CheckpointDialoguePeer::Completed{std::move(pending),nd::Outcome{d.recovery?nd::Status::recovery:nd::Status::stale},now};return true;
    }
    d.pending=std::move(pending);return true;
}
bool checkpoint_dialogue_guest_frame(const remote_native_dialogue::Frame& packet,Clock::time_point now){
    namespace rd=remote_native_dialogue;namespace nd=native_guest_dialogue;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false,false);
    if(!grant||!ack||!checkpoint_selected||packet.op==rd::Op::intent||!(packet.checkpoint==checkpoint_selected->offer.token)||
       !(packet.native==ack->scope.token)||packet.request!=checkpoint_native.request_serial||!checkpoint_dialogue_verify(*grant,packet,false))return false;
    auto& d=checkpoint_motion_guest->dialogue;
    if(d.received==UINT64_MAX||packet.serial!=d.received+1)return false;
    if(packet.op==rd::Op::receipt){
        const auto& result=*packet.receipt;
        if(!d.pending||!d.before||packet.basis!=d.pending->serial||result.ack.scope.identity.member!=grant->binding().player()||
           !nd::receipt_ack_follows(result.ack,*ack)||(d.reply?result.sequence!=d.reply->sequence+1:result.sequence!=1)||
           !rd::follows(*d.pending->intent,*d.before,result))return false;
        d.reply=result;d.reply_serial=packet.serial;d.received_at=now;d.pending.reset();d.before.reset();
    }else{
        const auto& event=*packet.event;
        if(!d.reply||event.sequence<=d.event_sequence||event.ack.scope.identity.member!=grant->binding().player()||
           !nd::receipt_ack_follows(event.ack,*ack))return false;
        d.event_sequence=event.sequence;d.events.push_back(event);if(d.events.size()>rd::max_events)d.events.pop_front();
    }
    d.received=packet.serial;return true;
}
bool service_checkpoint_dialogue(const ENetEvent& e,const std::uint8_t* d,std::size_t n){
    const auto packet=remote_native_dialogue::wire::decode(d,n);if(!packet||e.channelID!=0)return false;
    if(server){const auto row=checkpoint_peers.find(e.peer);return row!=checkpoint_peers.end()&&checkpoint_dialogue_host_frame(row->second,*packet,Clock::now());}
    return e.peer==remote&&checkpoint_dialogue_guest_frame(*packet,Clock::now());
}
// Accepted original stock result only. Rebase speech on each recipient's
// exact acknowledged role at delivery, never reuse the speaker's ACK.
void checkpoint_dialogue_speech(const observer_control::Lease& lease,const native_guest_role::Frame& ack,
        const native_guest_dialogue::Outcome& outcome,Clock::time_point now)noexcept{
    namespace nd=native_guest_dialogue;namespace rd=remote_native_dialogue;
    if(!nd::accepted(outcome.status)||checkpoint_dialogue_event_sequence==UINT32_MAX)return;
    try{
        nd::Event event{ack,checkpoint_dialogue_event_sequence+1,lease.peer(),outcome.contact,outcome.selected,outcome.npc_reply,outcome.status==nd::Status::committed};
        if(!nd::valid(event))return;++checkpoint_dialogue_event_sequence;
        try{checkpoint_dialogue_host_events.push_back(event);if(checkpoint_dialogue_host_events.size()>rd::max_events)checkpoint_dialogue_host_events.pop_front();}catch(...){}
        for(auto& other:checkpoint_peers)try{
            auto& row=other.second;
            // Keep the accepted original speech for the same live role even
            // when its controller ACK temporarily aged out. Only a later
            // fresh same-owner ACK may deliver it; never extend its lifetime.
            auto recipient=checkpoint_dialogue_host_ack(row,now,false);
            if(!recipient||!row.dialogue.subscribed||!row.dialogue.reply_serial||!row.control.lane||
               row.control.lane->lease.offer().campaign!=lease.offer().campaign||row.control.lane->lease.offer().base.level!=lease.offer().base.level||
               recipient->scope.world!=ack.scope.world)continue;
            event.ack=*recipient;row.dialogue.events.push_back({event,now});if(row.dialogue.events.size()>rd::max_events)row.dialogue.events.pop_front();
        }catch(...){}
    }catch(...){}
}
// Actual successful local native stock dialogue observation; no synthetic
// host speech from a guest request. Existing canonical contact gate retained.
void publish_checkpoint_native_host_dialogue_speech(const native_guest_dialogue::Contact& contact,const std::string& line,Clock::time_point now)noexcept{
    namespace nd=native_guest_dialogue;namespace rd=remote_native_dialogue;
    if(nd::script_only(contact))return; // local UI observation is not a guest acquisition
    if(!checkpoint_attached_current()||!nd::valid(contact)||!valid_dialogue_label(line,dialogue_observed_text_max)||
       checkpoint_dialogue_event_sequence==UINT32_MAX)return;
    try{
        if(!dialogue_contact(contact,now))return;
        if(contact.agent==checkpoint_watch_host_agent&&checkpoint_watch_host_visit)
            checkpoint_watch_speech=WatchHostSpeech{contact.agent,checkpoint_watch_host_visit,line,now};
        const auto seq=checkpoint_dialogue_event_sequence+1;bool queued=false;
        for(auto& item:checkpoint_peers)try{
            auto& row=item.second;auto ack=checkpoint_dialogue_host_ack(row,now,false);
            if(!ack||!row.dialogue.subscribed||!row.dialogue.reply_serial||ack->scope.world!=ground_generation)continue;
            nd::Event event{*ack,seq,1,contact,line,{},false};if(!nd::valid(event))continue;
            row.dialogue.events.push_back({std::move(event),now});queued=true;if(row.dialogue.events.size()>rd::max_events)row.dialogue.events.pop_front();
        }catch(...){}
        if(queued)checkpoint_dialogue_event_sequence=seq;
    }catch(...){}
}
bool flush_checkpoint_dialogue(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace rd=remote_native_dialogue;namespace nd=native_guest_dialogue;
    auto& d=row.dialogue;
    try{
        if(d.pending&&d.pending->frame.intent->verb==nd::Verb::subscribe){
            // Subscription is presentation only, waits for actual native
            // provider availability; it cannot allocate or consume a choice.
            if(checkpoint_dialogue_provider_current(row,now)){
                d.response=CheckpointDialoguePeer::Completed{*d.pending,nd::Outcome{nd::Status::idle},now};d.pending.reset();
            }
        }else if(d.pending&&(now<d.pending->at||now-d.pending->at>=rd::request_ttl)){
            d.response=CheckpointDialoguePeer::Completed{*d.pending,nd::Outcome{nd::Status::stale},now};d.pending.reset();
        }
        const auto ack=checkpoint_dialogue_host_ack(row,now);if(!ack||!row.selected)return true;
        if(d.response){
            const auto& original=d.response->original.frame;
            if(!nd::receipt_ack_follows(original.intent->ack,*ack))return true;
            if(d.sent==UINT64_MAX||d.reply_sequence==UINT32_MAX)return false;
            const nd::Reply result{*ack,d.reply_sequence+1,original.intent->ordinal,d.response->outcome};
            if(!rd::follows(*original.intent,d.response->original.before,result))return false;
            rd::Frame packet{rd::Op::receipt,row.selected->offer.token,ack->scope.token,row.native.request_serial,d.sent+1,original.serial};packet.receipt=result;
            bool sent=false;if(!checkpoint_dialogue_send(peer,grant,std::move(packet),sent))return false;if(!sent)return true;
            ++d.sent;++d.reply_sequence;d.reply_serial=d.sent;d.expires=d.response->at+rd::offer_ttl;
            // Observation identity is the actual accepted native dialogue
            // start (not each changing choice token or an incoming speaker).
            if(original.intent->verb==nd::Verb::begin&&nd::has_offer(d.response->outcome.status))d.watch_visit=original.intent->ordinal;
            if(!nd::has_offer(d.response->outcome.status))d.watch_visit=0;
            d.current=std::move(d.response->outcome);d.response.reset();return true;
        }
        while(!d.events.empty()&&(now<d.events.front().at||now-d.events.front().at>=rd::event_ttl))d.events.pop_front();
        if(!d.events.empty()){
            if(d.sent==UINT64_MAX)return false;
            auto event=rd::rebase_speech(d.events.front().value,*ack,d.events.front().at,now);
            if(!event){d.events.pop_front();return true;} // never rebase across owner/role/world
            rd::Frame packet{rd::Op::event,row.selected->offer.token,ack->scope.token,row.native.request_serial,d.sent+1,0};packet.event=std::move(event);
            bool sent=false;if(!checkpoint_dialogue_send(peer,grant,std::move(packet),sent))return false;
            if(sent){++d.sent;d.events.pop_front();}
        }
        return true;
    }catch(...){return true;} // retain original native completion; retry pure receipt/optional speech only
}

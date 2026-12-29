bool Endpoint::enable_checkpoint_native_dialogue_host(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease){
    try{
        auto* row=p_->checkpoint_dialogue_owner(receipt,lease);const auto now=Clock::now();
        if(!row)return false;const auto ack=p_->checkpoint_dialogue_host_ack(*row,now);if(!ack)return false;
        row->dialogue.provider=Impl::CheckpointDialoguePeer::Provider{*ack,now};return true;
    }catch(...){return false;}
}
std::optional<native_guest_dialogue::Outcome> Endpoint::checkpoint_native_dialogue_current(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease)const{
    namespace nd=native_guest_dialogue;
    try{
        const auto* row=p_->checkpoint_dialogue_owner(receipt,lease);const auto now=Clock::now();
        if(!row||!p_->checkpoint_dialogue_provider_current(*row,now)||!row->dialogue.reply_serial)return {};
        const auto& d=row->dialogue;
        if(nd::has_offer(d.current.status)&&!d.inflight&&!d.response&&now>=d.expires)return nd::Outcome{nd::Status::stale};
        return d.current;
    }catch(...){return {};}
}
bool Endpoint::handle_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
        const std::function<native_guest_dialogue::Outcome(const native_guest_dialogue::Accepted&)>& handle){
    namespace nd=native_guest_dialogue;namespace rd=remote_native_dialogue;
    try{
        if(!handle)return false;
        const auto now=Clock::now();auto* row=p_->checkpoint_dialogue_owner(receipt,lease);
        if(!row||!p_->checkpoint_dialogue_provider_current(*row,now))return false;
        auto& d=row->dialogue;
        if(!d.pending||!d.pending->frame.intent->ordinal||d.inflight||d.response)return false;
        const auto ack=p_->checkpoint_dialogue_host_ack(*row,now);const auto& pending=*d.pending;
        const auto request=*pending.frame.intent;
        if(!ack||!nd::receipt_ack_follows(request.ack,*ack))return false;
        if(d.recovery||p_->native_party_sleep_active()||(p_->checkpoint_load_vote_blocks(*row)||p_->checkpoint_sleep_blocks(*row))||p_->checkpoint_dialogue_inventory_busy(*row)||
           now<pending.at||now-pending.at>=rd::request_ttl||
           (request.verb!=nd::Verb::begin&&now>=d.expires)){
            d.response=Impl::CheckpointDialoguePeer::Completed{std::move(*d.pending),nd::Outcome{d.recovery?nd::Status::recovery:nd::Status::stale},now};
            d.pending.reset();return false;
        }
        if(d.accepted_at!=Clock::time_point{}&&(now<d.accepted_at||now-d.accepted_at<std::chrono::milliseconds(100)))return false;
        const auto* socket=p_->checkpoint_remote_socket(lease);if(!socket||!bulk_room(socket,request.verb==nd::Verb::begin?rd::wire::limit:rd::wire::ordinary_limit))return false;
        // Copy immutable request and arrival stamp before entering native
        // code, then reserve this one original ordinal irrevocably. Never
        // keep an ENet peer/row pointer over an actual owner callback.
        const auto serial=pending.frame.serial;const auto received=native_guest_motion::millis(pending.at);
        d.inflight=std::move(d.pending);d.pending.reset();d.accepted_at=now;
        const nd::Accepted intent(lease,request,received);
        nd::Outcome result{nd::Status::stale};
        try{if(intent.live(native_guest_motion::millis()))result=handle(intent);}catch(...){result={nd::Status::recovery};}
        // A genuine native provider may retain the exact original choice
        // for its separately proven local custody settlement. Never send a
        // pending result or execute the consumed original ordinal again.
        row=p_->checkpoint_dialogue_owner(receipt,lease,false);
        if(!row||!row->dialogue.inflight||row->dialogue.response||row->dialogue.inflight->frame.serial!=serial||
           !nd::same_request(*row->dialogue.inflight->frame.intent,request))return false;
        auto& exact=row->dialogue;const auto at=Clock::now();const auto retained=p_->checkpoint_dialogue_host_ack(*row,at,false);
        if(!retained||!nd::receipt_ack_follows(request.ack,*retained))return false;
        if(nd::defer_choice(request,exact.inflight->before,result)){
            if(exact.deferred||exact.seen!=request.ordinal||exact.inflight->frame.basis!=exact.reply_serial||
               !(exact.current==exact.inflight->before))return false;
            exact.deferred=true;exact.deferred_deadline=at+rd::deferred_owner_ttl;return true;
        }
        // A real irreversible native info receipt was verified with the
        // live NPC before/after the owner call. Never report stale merely
        // because the later presentation census moved after the write.
        if(nd::script_only(result.contact)&&result.status!=nd::Status::committed&&!p_->dialogue_contact(result.contact,at))result={nd::Status::stale};
        if(!nd::follows_request(request,exact.inflight->before,result))result={nd::Status::recovery};
        exact.recovery=exact.recovery||result.status==nd::Status::recovery;
        exact.response=Impl::CheckpointDialoguePeer::Completed{std::move(*exact.inflight),std::move(result),at};exact.inflight.reset();
        // Actual committed/accepted speech only, after terminal result was
        // retained. Optional presentation failure cannot execute it again.
        p_->checkpoint_dialogue_speech(lease,*retained,exact.response->outcome,at);return true;
    }catch(...){return false;}
}
std::optional<native_guest_dialogue::Request> Endpoint::checkpoint_native_dialogue_deferred(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease)const{
    try{
        const auto now=Clock::now();const auto* row=p_->checkpoint_dialogue_owner(receipt,lease);
        if(!row||!p_->checkpoint_dialogue_provider_current(*row,now)||p_->native_party_sleep_active()||(p_->checkpoint_load_vote_blocks(*row)||p_->checkpoint_sleep_blocks(*row))||
           now>=row->dialogue.deferred_deadline)return {};
        const auto ack=p_->checkpoint_dialogue_host_ack(*row,now);
        // Fresh actual ACK permits only the native provider's independently
        // witnessed next phase, inside its own original bounded deadline.
        return ack&&p_->checkpoint_dialogue_deferred_current(*row,*ack)?row->dialogue.inflight->frame.intent:std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::checkpoint_native_dialogue_retained(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
        const native_guest_dialogue::Request& request)const{
    namespace nd=native_guest_dialogue;
    try{
        const auto* row=p_->checkpoint_dialogue_owner(receipt,lease,false);
        const auto ack=row?p_->checkpoint_dialogue_host_ack(*row,Clock::now(),false):std::nullopt;
        // Original still-live owner and exact original request only. Even
        // after action deadline or ACK issue-age gap, a provider may retain
        // its already-applied immutable terminal receipt. No action proof.
        return row&&ack&&p_->checkpoint_dialogue_deferred_current(*row,*ack)&&nd::same_request(*row->dialogue.inflight->frame.intent,request);
    }catch(...){return false;}
}
bool Endpoint::complete_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
        const native_guest_dialogue::Request& request,const native_guest_dialogue::Outcome& result){
    namespace nd=native_guest_dialogue;
    try{
        if(!checkpoint_native_dialogue_retained(receipt,lease,request)||!nd::valid(result)||result.status==nd::Status::idle)return false;
        auto* row=p_->checkpoint_dialogue_owner(receipt,lease,false);const auto now=Clock::now();
        if(!row)return false;const auto ack=p_->checkpoint_dialogue_host_ack(*row,now,false);
        if(!ack||!p_->checkpoint_dialogue_deferred_current(*row,*ack)||!nd::same_request(*row->dialogue.inflight->frame.intent,request)||
           !nd::follows_request(request,row->dialogue.inflight->before,result))return false;
        // Copy immutable final outcome BEFORE retiring the original native
        // reservation. Allocation failure retries only this receipt copy.
        auto final=result;auto& d=row->dialogue;
        d.response=Impl::CheckpointDialoguePeer::Completed{std::move(*d.inflight),std::move(final),now};
        d.inflight.reset();d.deferred=false;d.deferred_deadline={};d.recovery=d.recovery||result.status==nd::Status::recovery;
        p_->checkpoint_dialogue_speech(lease,*ack,d.response->outcome,now);return true;
    }catch(...){return false;}
}
static bool checkpoint_dialogue_same_receipt(const checkpoint_transfer::NativeReceipt& actual,const checkpoint_transfer::NativeReceipt& expected){
    return actual.side()==checkpoint_transfer::NativeSide::guest&&expected.side()==actual.side()&&actual.live()&&expected.live()&&
        actual.request_serial()==expected.request_serial()&&actual.link_lifetime().same(expected.link_lifetime())&&
        actual.owner_lifetime().same(expected.owner_lifetime())&&bootstrap::same(actual.offer(),expected.offer())&&
        actual.digest()==expected.digest()&&actual.content_digest()==expected.content_digest()&&observer_action::same(actual.member(),expected.member());
}
bool Endpoint::subscribe_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt& receipt,const native_guest_role::LocalSource& owner){
    namespace rd=remote_native_dialogue;namespace nd=native_guest_dialogue;
    try{
        const auto actual=checkpoint_native_guest_receipt();
        if(!actual||!checkpoint_dialogue_same_receipt(*actual,receipt)||!p_->checkpoint_motion_guest||
           !p_->checkpoint_motion_guest->owner.same(owner)||!owner.scene.same(receipt.install_lifetime())||!owner.socket.same(receipt.link_lifetime()))return false;
        const auto now=Clock::now();const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||!p_->remote||!p_->checkpoint_selected)return false;
        auto& d=p_->checkpoint_motion_guest->dialogue;if(d.pending||d.reply)return true;
        if(d.sent||d.ordinal)return false;
        rd::Frame packet{rd::Op::intent,receipt.offer().token,ack->scope.token,receipt.request_serial(),1,0};
        packet.intent=nd::Request{*ack,nd::Verb::subscribe,0,0,0};bool sent=false;
        if(!p_->checkpoint_dialogue_send(p_->remote,*grant,packet,sent)||!sent)return false;
        d.pending=packet;d.before=nd::Outcome{nd::Status::idle};d.sent=1;d.sent_at=now;return true;
    }catch(...){return false;}
}
std::optional<native_guest_dialogue::Outcome> Endpoint::checkpoint_native_dialogue_view(const checkpoint_transfer::NativeReceipt& receipt,
        const native_guest_role::LocalSource& owner)const{
    namespace nd=native_guest_dialogue;namespace rd=remote_native_dialogue;
    try{
        const auto actual=checkpoint_native_guest_receipt();const auto now=Clock::now();const auto ack=p_->checkpoint_dialogue_guest_ack(now);
        if(!actual||!checkpoint_dialogue_same_receipt(*actual,receipt)||!ack||!p_->checkpoint_motion_guest||
           !p_->checkpoint_motion_guest->owner.same(owner))return {};
        const auto& d=p_->checkpoint_motion_guest->dialogue;
        if(!d.reply||!nd::receipt_ack_follows(d.reply->ack,*ack))return {};
        if(nd::has_offer(d.reply->value.status)&&!d.pending&&now>=d.received_at&&now-d.received_at>=rd::offer_ttl)return nd::Outcome{nd::Status::stale};
        return d.reply->value;
    }catch(...){return {};}
}
bool Endpoint::submit_checkpoint_native_dialogue(const checkpoint_transfer::NativeReceipt& receipt,const native_guest_role::LocalSource& owner,
        native_guest_dialogue::Verb verb,std::uint64_t token,std::uint8_t row){
    namespace rd=remote_native_dialogue;namespace nd=native_guest_dialogue;
    try{
        if(verb==nd::Verb::subscribe||verb==nd::Verb::subscribe_host_speech)return false;
        const auto current=checkpoint_native_dialogue_view(receipt,owner);if(!current||current->status==nd::Status::recovery)return false;
        auto& role=*p_->checkpoint_motion_guest;auto& d=role.dialogue;const auto now=Clock::now();
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||(p_->checkpoint_load_vote_blocks_guest()||p_->checkpoint_sleep_blocks_guest())||role.gift.busy()||role.inventory.pending||d.pending||!d.reply||!d.reply_serial||d.ordinal==UINT32_MAX||d.sent==UINT64_MAX||
           (d.ordinal&&(now<d.sent_at||now-d.sent_at<std::chrono::milliseconds(100))))return false;
        if((verb==nd::Verb::begin&&nd::has_offer(current->status))||
           ((verb==nd::Verb::choose||verb==nd::Verb::cancel)&&(!nd::has_offer(current->status)||token!=current->token||
              (verb==nd::Verb::choose&&row>=current->options.size()))))return false;
        rd::Frame packet{rd::Op::intent,receipt.offer().token,ack->scope.token,receipt.request_serial(),d.sent+1,d.reply_serial};
        packet.intent=nd::Request{*ack,verb,d.ordinal+1,token,row};if(!rd::valid(packet))return false;
        auto before=*current;bool sent=false;if(!p_->checkpoint_dialogue_send(p_->remote,*grant,packet,sent)||!sent)return false;
        d.pending=std::move(packet);d.before=std::move(before);++d.sent;++d.ordinal;d.sent_at=now;return true;
    }catch(...){return false;}
}
std::vector<native_guest_dialogue::Event> Endpoint::take_checkpoint_native_dialogue_events(const checkpoint_transfer::NativeReceipt& receipt,
        const native_guest_role::LocalSource& owner){
    namespace nd=native_guest_dialogue;
    try{
        const auto actual=checkpoint_native_guest_receipt();const auto ack=p_->checkpoint_dialogue_guest_ack(Clock::now(),false);
        if(!actual||!checkpoint_dialogue_same_receipt(*actual,receipt)||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner))return {};
        auto& events=p_->checkpoint_motion_guest->dialogue.events;std::vector<nd::Event> out;
        for(auto& row:events)if(nd::receipt_ack_follows(row.ack,*ack))out.push_back(std::move(row));events.clear();return out;
    }catch(...){return {};}
}
std::vector<native_guest_dialogue::Event> Endpoint::take_checkpoint_native_dialogue_host_events(){
    try{
        auto& queue=p_->checkpoint_dialogue_host_events;if(!p_->checkpoint_attached_current()){queue.clear();return {};}
        std::vector<native_guest_dialogue::Event> out(queue.begin(),queue.end());queue.clear();return out;
    }catch(...){return {};}
}


// The host drains the accepted event before recipient ACK substitution.
// Its speaker and ACK refer to the same actual checkpoint member, not the
// legacy local observer Probe roster. Borrow only that still-current own
// signed nickname and do not infer an identity from a visual serial.
std::string Endpoint::checkpoint_dialogue_speaker_name(const native_guest_dialogue::Event& event)const{
    namespace nd=native_guest_dialogue;namespace nr=native_guest_role;namespace pn=native_player_names;
    try{
        if(!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current()||!nd::valid(event)||
           event.speaker!=event.ack.scope.token.peer)return {};
        const auto now=Clock::now();
        bool matched=false;std::string name;
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||!row.control.lane)continue;
            const auto& lane=*row.control.lane;const auto& lease=lane.lease;
            if(!lease.alive()||event.speaker!=lease.peer()||!(event.ack.scope.token==lease.offer().token))continue;
            const auto ack=p_->checkpoint_dialogue_host_ack(row,now);
            if(!ack||!nr::follows(event.ack.scope,ack->scope)||event.ack.solved.role!=ack->solved.role||
               event.ack.sequence>ack->sequence||event.ack.solved.step>ack->solved.step)continue;
            if(matched)return {}; // never choose between ambiguous owners
            matched=true;
            const auto& own=row.control.party_subscription;
            if(own&&pn::valid(*own)&&pn::follows(own->ack,event.ack)&&!own->nickname.empty()&&valid_nickname(own->nickname))
                name=own->nickname;
            else if(const auto slot=checkpoint_native_member_slot(lease,lane.member))name="P"+std::to_string(*slot);
        }
        return name;
    }catch(...){return {};}
}

bool Endpoint::begin_checkpoint_native_load_vote(const bootstrap::BaselineId& target,std::uint64_t ticket,const lifetime::Mark& pin){
    namespace rv=remote_native_load_vote;
    try{
        const auto now=Clock::now();p_->checkpoint_load_vote_refresh(now);
        if(p_->checkpoint_sleep_active()||!ticket||ticket<=p_->checkpoint_load_vote_last_ticket||!pin.alive()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current()||
           !rv::campaign_target(p_->profile,target)||
           pin.same(p_->checkpoint_attachment->owner)||pin.same(p_->checkpoint_source->native)||
           (p_->checkpoint_load_vote&&p_->checkpoint_load_vote->ballot.blocked())||!p_->checkpoint_load_vote_controls_clear(now))return false;
        auto cohort=p_->checkpoint_load_vote_cohort(now);if(!cohort)return false;
        for(const auto& row:*cohort)if(pin.same(row.link)||pin.same(row.owner)||pin.same(row.lease.body_lifetime())||pin.same(row.lease.control_lifetime()))return false;
        Impl::CheckpointHostLoadVote vote{};vote.members=std::move(*cohort);vote.attachment=p_->checkpoint_attachment->owner;
        vote.source=p_->checkpoint_source->native;vote.pin=pin;vote.current=p_->checkpoint_source->base;vote.campaign=p_->checkpoint_source->campaign;vote.world=p_->ground_generation;
        if(!vote.ballot.begin(ticket,target,vote.members.size(),now)||!p_->checkpoint_load_vote_roster_current(vote,now))return false;
        // Actual native local owner supplied the verified checkpoint pin.
        // Transport reserves only consent, never reads a path or issues a
        // stock load. Retire queued movement across this explicit boundary.
        for(auto& row:p_->checkpoint_peers)if(row.second.control.lane)row.second.control.lane->motion.suspend_through(row.second.control.lane->feedback_sequence);
        p_->checkpoint_load_vote=std::move(vote);p_->checkpoint_load_vote_last_ticket=ticket;return true;
    }catch(...){return false;}
}
std::optional<remote_native_load_vote::State> Endpoint::checkpoint_native_load_vote_state(std::uint64_t ticket)const{
    namespace rv=remote_native_load_vote;
    try{const auto now=Clock::now();p_->checkpoint_load_vote_refresh(now);const auto& vote=p_->checkpoint_load_vote;
        if(!vote||vote->ballot.ticket()!=ticket)return {};
        auto state=vote->ballot.report();
        if(state.phase==rv::Phase::unanimous&&(!p_->checkpoint_load_vote_roster_current(*vote,now)||!p_->checkpoint_load_vote_states_queued(*vote)))
            state.phase=rv::Phase::voting;
        return state; // all yes may be counted, but not executable without fresh exact cohort and complete delivery queue
    }catch(...){return {};}
}
bool Endpoint::cancel_checkpoint_native_load_vote(std::uint64_t ticket){
    auto& vote=p_->checkpoint_load_vote;if(!vote||vote->ballot.ticket()!=ticket)return false;
    if(vote->ballot.report().phase==remote_native_load_vote::Phase::cancelled)return true;
    return vote->ballot.cancel(ticket);
}
bool Endpoint::commit_checkpoint_native_load_vote(std::uint64_t ticket){
    namespace rv=remote_native_load_vote;
    try{
        const auto now=Clock::now();p_->checkpoint_load_vote_refresh(now);auto& vote=p_->checkpoint_load_vote;
        if(!vote||vote->ballot.ticket()!=ticket||vote->ballot.report().phase!=rv::Phase::unanimous||
           !vote->pin.alive()||!p_->checkpoint_load_vote_roster_current(*vote,now)||!p_->checkpoint_load_vote_controls_clear(now))return false;
        // Final unanimous receipt must have been queued to EVERY exact
        // current voter, not simply counted on host from an old roster.
        if(!p_->checkpoint_load_vote_states_queued(*vote))return false;
        return vote->ballot.consume(ticket,now); // one-shot local permission only; not a load completion
    }catch(...){return false;}
}
bool Endpoint::checkpoint_native_load_vote_active()const noexcept{
    if(p_->server){p_->checkpoint_load_vote_refresh(Clock::now());return p_->checkpoint_load_vote&&p_->checkpoint_load_vote->ballot.blocked();}
    return p_->checkpoint_load_vote_blocks_guest();
}
// Read-only absence witness for the already enrolled host's ordinary local
// load. Incomplete sockets and pending handshakes are not absent players.
// A configured credential is not a connection. No zero-member ballot is
// constructed, and no new admission or transport authority is minted.
bool Endpoint::checkpoint_native_no_guests()const noexcept{
    try{
        if(!p_->server||!is_ready()||p_->checkpoint_only||p_->dropin||p_->relay||p_->probe_host||
           !p_->local_control_address||p_->self!=1||!p_->ground_open()||p_->travel_frozen||p_->dialogue_blocked||
           !p_->host||!p_->members.empty()||!p_->probes.empty()||!p_->checkpoint_peers.empty()||
           p_->checkpoint_sleep_active()||(p_->checkpoint_load_vote&&p_->checkpoint_load_vote->ballot.blocked())||
           !p_->checkpoint_load_vote_controls_clear(Clock::now()))return false;
        const auto disconnected=[](const ENetHost* host){
            if(!host)return false;
            for(std::size_t n=0;n<host->peerCount;++n)if(host->peers[n].state!=ENET_PEER_STATE_DISCONNECTED)return false;
            return true;
        };
        if(!disconnected(p_->host))return false;
        if(p_->checkpoint_listener||p_->checkpoint_attachment||p_->checkpoint_source)
            return p_->checkpoint_attached_current()&&p_->checkpoint_source_current()&&disconnected(p_->checkpoint_listener);
        return true; // no secondary listener currently exists
    }catch(...){return false;}
}
std::optional<remote_native_load_vote::State> Endpoint::checkpoint_native_load_vote_view(const native_guest_role::LocalSource& owner)const{
    namespace rv=remote_native_load_vote;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();const auto ack=p_->checkpoint_dialogue_guest_ack(now,false);
        if(!receipt||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime()))return {};
        const auto& vote=p_->checkpoint_motion_guest->load_vote;
        if(!vote.last||!rv::follows_ack(vote.last->ack,*ack)||now<vote.received_at||now-vote.received_at>=std::chrono::milliseconds(bootstrap::observed_grace_ms))return {};
        auto state=vote.last->state;if(rv::active(state.phase)&&(now<vote.first||now-vote.first>=rv::vote_ttl))state.phase=rv::Phase::cancelled;
        return state; // local presentation only; never stock load or implied consent
    }catch(...){return {};}
}
bool Endpoint::answer_checkpoint_native_load_vote(const native_guest_role::LocalSource& owner,std::uint64_t ticket,bool consent){
    namespace rv=remote_native_load_vote;
    try{
        const auto current=checkpoint_native_load_vote_view(owner);const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!current||!receipt||!ack||!grant||!p_->remote||current->ticket!=ticket||current->phase!=rv::Phase::voting||current->local!=rv::Choice::pending)return false;
        auto& local=*p_->checkpoint_motion_guest;auto& state=local.load_vote;
        if(state.submitted!=rv::Choice::pending||state.sent==UINT64_MAX)return false;
        const auto choice=consent?rv::Choice::yes:rv::Choice::no;
        const rv::State answer{ticket,current->target,rv::Phase::voting,choice,0,0};
        rv::Frame packet{rv::Op::answer,receipt->offer().token,local.admitted.token,receipt->request_serial(),state.sent+1,*ack,answer};bool sent=false;
        if(!p_->checkpoint_load_vote_send(p_->remote,*grant,std::move(packet),sent)||!sent)return false;
        ++state.sent;state.submitted=choice;return true; // wait for actual signed host roster receipt
    }catch(...){return false;}
}

std::optional<std::vector<Endpoint::NativePartyMember>> Endpoint::checkpoint_native_condition_party()const noexcept{
    try{
        const auto now=Clock::now();
        if(checkpoint_native_load_vote_active()||!p_->checkpoint_load_vote_controls_clear(now))return {};
        return checkpoint_native_sensory_party();
    }catch(...){return {};}
}
std::optional<std::vector<Endpoint::NativePartyMember>> Endpoint::checkpoint_native_sensory_party()const noexcept{
    try{
        const auto now=Clock::now();
        const auto actual=p_->checkpoint_load_vote_cohort(now);
        if(!actual||actual->empty())return {};
        std::vector<NativePartyMember> rows;rows.reserve(actual->size());
        for(const auto& row:*actual){
            const auto ack=native_guest_role_current(row.lease);
            if(!ack||!native_guest_motion::exact_scope(row.scope,ack->scope)||ack->solved.role!=row.role)return {};
            rows.push_back({row.lease,row.member,*ack});
        }
        return rows;
    }catch(...){return {};}
}

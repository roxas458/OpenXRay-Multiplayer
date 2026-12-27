bool Endpoint::enable_native_guest_role_host(){
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin||!p_->local_control_address||!p_->observer_expected_current(Clock::now()))return false;
    p_->native_guest_role_host_enabled=true;return true;
}
void Endpoint::disable_native_guest_role_host(){
    p_->native_guest_role_host_enabled=false;p_->native_guest_action_enabled=false;p_->native_guest_action_readonly=false;p_->native_guest_action_scoped=false;
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->native_guest.role.request){
        auto& r=x.second.control->native_guest.role;r.retired=true;r.motion.retire();
    }
}
void Endpoint::retire_native_guest_role(const observer_control::Lease& lease) noexcept{
    retire_checkpoint_native_role(lease);
    for(auto& item:p_->checkpoint_peers)if(item.second.control.lane&&
        item.second.control.lane->lease.same_retirement_lifetime(lease)){
        item.second.control.lane->retired=true;item.second.control.lane->motion.retire();return;
    }
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        auto& r=x.second.control->native_guest.role;r.retired=true;r.motion.retire();return;
    }
}
std::optional<native_guest_role::Scope> Endpoint::native_guest_role_request(const observer_control::Lease& lease)const{
    if(is_checkpoint_native_lease(lease))return checkpoint_native_role_request(lease);
    if(!lease.alive())return {};
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();const auto current=p_->host_role_scope(x.first,x.second,now);const auto& r=x.second.control->native_guest.role;
        return current&&r.request&&!r.retired&&native_guest_role::follows(*r.request,*current)&&(!r.source||p_->host_role_live(x.first,x.second,now))?r.request:std::nullopt;
    }return {};
}
bool Endpoint::publish_native_guest_role(const native_guest_role::HostEvidence& proof){
    if(is_checkpoint_native_lease(proof.lease_))return publish_checkpoint_native_role(proof);
    namespace nr=native_guest_role;
    auto eligible=[&](ENetPeer* peer,Impl::Probe& p,Clock::time_point now){
        if(!p.control||!p.control->lease.same_lifetime(proof.lease_))return false;
        auto& a=p.control->native_guest;auto& r=a.role;
        const auto current=p_->host_role_scope(peer,p,now);const auto binding=observer_action_binding(p.control->lease);
        if(!current||!binding||!observer_action::same(*binding,proof.member_)||!r.request||r.retired||!a.source||!proof.source_.native(*a.source)||
           !nr::same_owner(*r.request,proof.owner_)||!nr::follows(proof.owner_,*current))return false;
        if(r.source&&(!r.source->same(proof.source_)||!p_->host_role_live(peer,p,now))){r.retired=true;return false;}
        return true;
    };
    bool found=false;for(auto& x:p_->probes)if(eligible(x.first,x.second,Clock::now())){found=true;break;}if(!found)return false;
    // Real native owner-thread proof. May retire/reenter the endpoint; no
    // probe iterator or native callback kept across it. Revalidate afterward.
    const auto sample=proof.read();const auto now=Clock::now();
    for(auto& x:p_->probes)if(eligible(x.first,x.second,now)){
        auto& r=x.second.control->native_guest.role;const auto current=p_->host_role_scope(x.first,x.second,now);
        if(!sample||!current||!proof.source_.alive()||!proof.lease_.alive()||(r.solved&&(sample->role!=r.solved->role||sample->step<r.solved->step))){
            if(r.source)r.retired=true;
            return false;
        }
        auto grant_scope=*current;
        const auto& body=x.second.control->native_guest.solved_body;
        if(body.request){
            // A paced OV1/OV2 or a blocked OV8 can leave the latest actor
            // scope ahead of the actual solved frame. A managed grant must
            // cite the exact sent physical frame from which the native
            // provider obtained this step, not an unrelated newer scope.
            if(!body.sent||!body.sent->sample||!(body.sent->solved==*sample)||
               !p_->solved_body_live(x.first,x.second,now)||!nr::follows(*r.request,body.sent->scope)||
               !nr::follows(body.sent->scope,*current))return false;
            grant_scope=body.sent->scope;
        }
        if(r.sent&&!nr::follows(r.sent->scope,grant_scope))return false;
        // An ACK on one peer can never become proof for a second native
        // controller. A live role or controller remains reserved even if
        // its packet stream is temporarily stale during native retirement.
        for(const auto& other:p_->probes)if(other.first!=x.first&&other.second.control){
            const auto& other_role=other.second.control->native_guest.role;
            if(other_role.source&&other_role.source->alive()&&
               ((other_role.solved&&other_role.solved->role==sample->role)||other_role.source->overlaps_native_role(proof.source_)))return false;
        }
        if(!r.source)r.source=proof.source_;
        if(!r.solved||sample->step>r.solved->step)r.step_at=now;
        r.solved=*sample;r.verified_at=now;
        if(r.sent&&now-r.sent_at<Impl::native_guest_refresh)return true;
        if(r.sent&&r.sent->sequence==UINT32_MAX){r.retired=true;return false;}
        if(!probe_control_room(x.first))return false;
        const nr::Frame frame{nr::Op::grant,grant_scope,r.sent?r.sent->sequence+1:1,*sample};
        if(!send_bytes(x.first,nr::wire::encode(frame)))return false;
        if(!r.sent)r.first_sent=now;
        r.sent=frame;r.sent_at=now;
        r.issued[frame.sequence%r.issued.size()]=Impl::NativeGuestStage::RoleStage::SentGrant{frame,now};
        return true;
    }return false;
}
std::optional<native_guest_role::Frame> Endpoint::native_guest_role_current(const observer_control::Lease& lease)const{
    if(is_checkpoint_native_lease(lease))return checkpoint_native_role_current(lease);
    if(!lease.alive())return {};
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();const auto& r=x.second.control->native_guest.role;
        // A newer grant can be in flight. Permission names only what this
        // exact recipient actually acknowledged, not the last grant issued.
        if(!p_->host_role_live(x.first,x.second,now)||!r.acknowledged||r.ack_sequence!=r.acknowledged->frame.sequence||
           now<r.acknowledged->at||now-r.acknowledged->at>=Impl::native_guest_view_ttl)return {};
        return r.acknowledged->frame;
    }return {};
}
bool Endpoint::native_guest_only_party_member(const observer_control::Lease& lease)const noexcept{
    try{
        if(!p_->server||!p_->dropin||!p_->host||!lease.alive()||!p_->members.empty()||p_->probes.size()!=1)return false;
        const auto& only=*p_->probes.begin();
        if(!only.first||!only.second.control||!lease.same_lifetime(only.second.control->lease)||!native_guest_role_current(lease))return false;
        // The probe map excludes peers that have not completed the ENet
        // connection/hello. They are still an ambiguous party source. Check
        // the actual host socket slots, not the Ready-member count.
        bool found=false;
        for(std::size_t n=0;n<p_->host->peerCount;++n){
            const auto* peer=&p_->host->peers[n];
            if(peer==only.first){if(peer->state!=ENET_PEER_STATE_CONNECTED)return false;found=true;}
            else if(peer->state!=ENET_PEER_STATE_DISCONNECTED)return false;
        }
        return found;
    }catch(...){return false;}
}
std::optional<std::vector<Endpoint::NativePartyMember>> Endpoint::native_guest_party_members()const noexcept{
    try{
        if(!p_->server||!p_->dropin||!p_->host||!p_->members.empty()||p_->probes.empty()||
           p_->probes.size()>bootstrap::max_managed_guests)return {};
        std::vector<NativePartyMember> out;out.reserve(p_->probes.size());
        // Enumerate the actual ENet sockets, including partial handshakes,
        // rather than merely collecting already acknowledged Probe entries.
        for(std::size_t n=0;n<p_->host->peerCount;++n){
            auto* peer=&p_->host->peers[n];
            if(peer->state==ENET_PEER_STATE_DISCONNECTED)continue;
            if(peer->state!=ENET_PEER_STATE_CONNECTED)return {};
            const auto it=p_->probes.find(peer);
            if(it==p_->probes.end()||!it->second.native_guest_capable||!it->second.control)return {};
            const auto& control=*it->second.control;const auto& actor=control.native_guest;
            const auto& lease=control.lease;
            const auto ack=native_guest_role_current(lease);
            const auto binding=observer_action_binding(lease);
            if(!ack||!binding||!actor.identity||!lease.alive()||!(ack->scope.token==lease.offer().token)||
               ack->scope.world!=lease.world()||ack->scope.grant!=control.input.key().serial||
               !(ack->scope.identity==native_guest_actor::game_identity(*actor.identity))||ack->scope.identity.member!=binding->player())return {};
            for(const auto& already:out)if(native_guest_actor::same_party_actor(already.acknowledged.scope.identity,ack->scope.identity)||
                already.acknowledged.scope.grant==ack->scope.grant||already.acknowledged.solved.role==ack->solved.role||
                already.lease.peer()==lease.peer())return {};
            out.push_back({lease,*binding,*ack});
        }
        if(out.size()!=p_->probes.size())return {};
        // Stable ordering independent of ENet's internal recycled slot index.
        std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.lease.peer()<b.lease.peer();});
        return out;
    }catch(...){return {};}
}
bool Endpoint::request_native_guest_role(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& source){
    namespace nr=native_guest_role;
    const auto actor=native_guest_actor_view(verified,local,grant);const auto game=native_guest_game_view(verified,local,grant);
    if(!actor||!game||!source.alive()||!source.socket.same(dropin_link_lifetime())||!p_->remote||p_->native_guest_role_mirror.retired())return false;
    const auto scope=nr::scope(*actor,*game);if(!scope)return false;
    const auto now=Clock::now();
    if(p_->native_guest_role_requested){
        if(!p_->native_guest_role_local||!p_->native_guest_role_local->same(source)||!nr::follows(*p_->native_guest_role_requested,*scope))return false;
        if(p_->native_guest_role_mirror.sequence()||p_->native_guest_role_attempts>=4||
           now-p_->native_guest_role_requested_at<std::chrono::milliseconds(500))return true;
    }
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,nr::wire::encode({nr::Op::request,*scope,0,{}})))return bool(p_->native_guest_role_requested);
    // Keep the original local owner/earliest scope. Retry only the
    // nonmutating request, never install a new source or advance authority.
    if(!p_->native_guest_role_requested){p_->native_guest_role_requested=scope;p_->native_guest_role_local=source;}
    p_->native_guest_role_requested_at=now;++p_->native_guest_role_attempts;return true;
}
std::optional<native_guest_role::Frame> Endpoint::native_guest_role_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& source)const{
    namespace nr=native_guest_role;
    const auto actor=native_guest_actor_view(verified,local,grant);const auto game=native_guest_game_view(verified,local,grant);
    if(!actor||!game||!p_->native_guest_role_local||!p_->native_guest_role_local->same(source)||!source.socket.same(dropin_link_lifetime()))return {};
    const auto f=p_->native_guest_role_mirror.view();
    return f&&p_->native_guest_role_requested&&nr::follows(*p_->native_guest_role_requested,f->scope)&&nr::matches(*actor,*game,f->scope)&&
        Clock::now()-p_->native_guest_role_received<Impl::native_guest_view_ttl?f:std::nullopt;
}
bool Endpoint::acknowledge_native_guest_role(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& source){
    namespace nr=native_guest_role;
    auto f=native_guest_role_view(verified,local,grant,source);if(!f||!p_->remote)return false;
    if(f->sequence==p_->native_guest_role_ack)return true; // no stale duplicate extends host TTL
    if(!probe_control_room(p_->remote))return false;
    // Reserve locally; a failed enqueue cannot extend the connection. The
    // caller just matched the actually installed native body and Game.
    auto retained=p_->managed_probe_lifetime;
    if(!retained.acknowledge(Impl::millis(p_->started),Impl::millis(Clock::now()),f->scope.grant,f->sequence))return false;
    f->op=nr::Op::acknowledge;if(!send_bytes(p_->remote,nr::wire::encode(*f)))return false;
    p_->native_guest_role_ack=f->sequence;p_->managed_probe_lifetime=retained;return true;
}
void Endpoint::release_native_guest_role(){
    p_->native_solved_body_mirror.expire();
    namespace nr=native_guest_role;
    if(p_->remote&&p_->native_guest_role_requested&&probe_control_room(p_->remote))
        send_bytes(p_->remote,nr::wire::encode({nr::Op::release,*p_->native_guest_role_requested,0,{}}));
    if(p_->native_guest_role_requested)p_->native_guest_role_mirror.expire();
    p_->native_guest_role_local.reset();
}

bool Endpoint::submit_native_guest_motion(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,
    const native_guest_role::LocalSource& source,const native_guest_motion::Wish& wish){
    namespace nm=native_guest_motion;
    const auto now=Clock::now();const auto f=native_guest_role_view(verified,local,grant,source);
    if(!f||!p_->remote||p_->sleep_blocks_guest()||!p_->native_guest_role_ack||p_->native_guest_role_ack!=f->sequence||!nm::valid(wish)||
       p_->native_guest_motion_seq==UINT32_MAX||(p_->native_guest_motion_seq&&(now<p_->native_guest_motion_sent||now-p_->native_guest_motion_sent<std::chrono::milliseconds(20)))||
       enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    const nm::Frame input{f->scope,f->sequence,f->solved,p_->native_guest_motion_seq+1,wish};
    if(!send_bytes(p_->remote,nm::wire::encode(input),2))return false;
    ++p_->native_guest_motion_seq;p_->native_guest_motion_sent=now;return true;
}
std::optional<native_guest_motion::AcceptedWish> Endpoint::take_native_guest_motion(const observer_control::Lease& lease){
    namespace nm=native_guest_motion;
    if(!lease.alive())return {};
    // Same exact real native controller Lease; never create a new local
    // actor or fall back to loopback for an attached authenticated role.
    for(auto& item:p_->checkpoint_peers)if(item.second.control.lane&&item.second.control.lane->lease.same_lifetime(lease)){
        auto& row=item.second;auto& lane=*row.control.lane;const auto now=Clock::now();
        if(!p_->checkpoint_motion_host_open(row,now)||!p_->checkpoint_host_grant(row)){lane.motion.retire();return {};}
        if(p_->native_party_sleep_active()||(p_->checkpoint_load_vote_blocks(row)||p_->checkpoint_sleep_blocks(row))){lane.motion.suspend_through(lane.feedback_sequence);return {};}
        if(!lane.acknowledged||!remote_native_motion::ack_fresh(now,lane.acknowledged->at,lane.ack_at))return {};
        auto sample=lane.motion.take(nm::millis(now));
        if(!sample||sample->frame.solved.role!=lane.solved.role||!native_guest_role::follows(sample->frame.scope,lane.scope)||
           !remote_native_motion::confirmed_wish(lane.confirmed_acks,sample->frame,now))return {};
        return nm::AcceptedWish(lease,*sample);
    }
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();auto& r=x.second.control->native_guest.role;
        const auto current=p_->host_role_scope(x.first,x.second,now);
        // The native controller polls even before the initial role ACK;
        // absence then is neutral, not a permanent retirement of this grant.
        if(r.retired){r.motion.retire();return {};}
        if(!r.acknowledged)return {};
        if(!current||!p_->host_role_live(x.first,x.second,now)){r.motion.retire();return {};}
        if(p_->sleep_blocks_host(x.second)){p_->sleep_motion_fence(x.second);return {};}
        auto sample=r.motion.take(nm::millis(now));
        // Already screened against its actual acknowledged grant at receipt;
        // a newer ACK of this same role does not retroactively lose a fresh
        // one-shot jump, nor can it renew the original sample arrival time.
        if(!sample||!r.solved||sample->frame.solved.role!=r.solved->role||!native_guest_role::follows(sample->frame.scope,*current))return {};
        return nm::AcceptedWish(lease,*sample);
    }
    return {};
}

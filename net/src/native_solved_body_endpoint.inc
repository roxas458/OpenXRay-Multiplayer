bool Endpoint::request_native_solved_body(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace ns=native_solved_body;namespace nr=native_guest_role;
    const auto actor=native_guest_actor_view(verified,local,grant);const auto game=native_guest_game_view(verified,local,grant);
    if(!actor||!game||!p_->native_guest_role_requested||!p_->native_guest_role_local||!p_->native_guest_role_local->same(owner)||!p_->remote||p_->native_solved_body_mirror.retired())return false;
    const auto current=nr::scope(*actor,*game);if(!current||!nr::follows(*p_->native_guest_role_requested,*current))return false;
    if(p_->native_solved_body_requested&&!nr::follows(*p_->native_solved_body_requested,*current))return false;
    const auto now=Clock::now();
    // The local send is not a host subscription receipt. Retry the
    // same-owner read-only request through a short source/queue gap, then
    // stop on the first actual solved frame. Separately negotiate the path
    // extension; absence of queue room for it must not become permanent.
    if(!p_->native_solved_body_mirror.sequence()&&p_->native_solved_body_attempts<4&&
       (!p_->native_solved_body_requested||now-p_->native_solved_body_requested_at>=std::chrono::milliseconds(500))){
        if(probe_control_room(p_->remote)&&send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe,*current,0,{}, {}}))){
            if(!p_->native_solved_body_requested)p_->native_solved_body_requested=current;
            p_->native_solved_body_requested_at=now;++p_->native_solved_body_attempts;
        }
    }
    if(!p_->native_solved_body_requested)return false;
    const auto last=p_->native_solved_body_mirror.view();
    if((!last||!last->sample||!last->sample->path_distance)&&p_->native_solved_path_attempts<4&&
       (!p_->native_solved_path_attempts||now-p_->native_solved_path_requested_at>=std::chrono::milliseconds(500))&&
       probe_control_room(p_->remote)&&send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe_path,*current,0,{}, {}}))){
        p_->native_solved_path_requested_at=now;++p_->native_solved_path_attempts;
    }
    // No psyche telemetry is added to legacy OV8 bytes until this separate
    // exact current-role subscription succeeds; explicit unknown is proof
    // of protocol support and stops bounded retries too.
    if((!last||!last->psyche_protocol)&&p_->native_solved_psy_attempts<4&&
       (!p_->native_solved_psy_attempts||now-p_->native_solved_psy_requested_at>=std::chrono::milliseconds(500))&&
       probe_control_room(p_->remote)&&send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe_psy,*current,0,{}, {}}))){
        p_->native_solved_psy_requested_at=now;++p_->native_solved_psy_attempts;
    }
    return true;
}
bool Endpoint::publish_native_solved_body(const native_solved_body::HostEvidence& proof){
    if(is_checkpoint_native_lease(proof.lease_))return publish_checkpoint_native_solved(proof);
    namespace ns=native_solved_body;namespace nr=native_guest_role;namespace ng=native_guest_actor;
    auto eligible=[&](ENetPeer* peer,Impl::Probe& p,Clock::time_point now){
        if(!p.control||!p.control->lease.same_lifetime(proof.lease_))return false;
        auto& a=p.control->native_guest;auto& s=a.solved_body;const auto current=p_->host_role_scope(peer,p,now);const auto binding=observer_action_binding(p.control->lease);
        if(!current||!binding||!observer_action::same(*binding,proof.member_)||!a.role.request||a.role.retired||!s.request||s.retired||!a.source||!proof.source_.native(*a.source)||
           !nr::follows(*s.request,*current)||!(current->identity==ng::game_identity(proof.identity_))||
           !(current->token==proof.identity_.offer)||current->world!=proof.identity_.world||
           (a.role.solved&&a.role.solved->role!=proof.role_))return false;
        if(s.source&&(!s.source->same(proof.source_)||!p_->solved_body_live(peer,p,now))){s.retired=true;return false;}
        return true;
    };
    bool found=false;for(auto& x:p_->probes)if(eligible(x.first,x.second,Clock::now())){found=true;break;}if(!found)return false;
    const auto sample=proof.read();const auto now=Clock::now();
    for(auto& x:p_->probes)if(eligible(x.first,x.second,now)){
        auto& a=x.second.control->native_guest;auto& s=a.solved_body;const auto current=p_->host_role_scope(x.first,x.second,now);
        if(!sample||!current||!proof.source_.alive()||!proof.lease_.alive()||
           (s.last&&(sample->solved.role!=s.last->solved.role||sample->solved.step<=s.last->solved.step||sample->sample.body_step<s.last->sample.body_step||
             sample->sample.elapsed_seconds<=s.last->sample.elapsed_seconds||!ns::follows_path(s.last->sample,sample->sample)))){if(s.source)s.retired=true;return false;}
        if(!s.source)s.source=proof.source_;
        s.last=*sample;s.verified_at=now;
        // OV1 is paced separately. Its last actually sent body, not the
        // latest unsent native pose, is the exact authoritative anchor.
        if(!a.announced||!ng::same_identity(*a.announced,proof.identity_)||!(a.announced->body==sample->sample.body)||a.announced->pitch!=sample->sample.pitch||
           (s.sent&&current->actor_sequence<=s.sent->scope.actor_sequence))return true;
        if(s.sent&&s.sent->sequence==UINT32_MAX){s.retired=true;return false;}
        if(!probe_control_room(x.first))return false;
        ns::Frame frame{ns::Op::snapshot,*current,s.sent?s.sent->sequence+1:1,sample->solved,sample->sample};
        // Preserve the old unextended OV8 wire for legacy observer clients.
        // The current authenticated checkpoint OR lane carries native HUD facts.
        frame.sample->hud_motion=ns::HudMotion::unknown;
        if(!s.path_requested)frame.sample->path_distance.reset();
        frame.psyche_protocol=s.psy_requested&&frame.sample->path_distance.has_value();
        if(!frame.psyche_protocol)frame.sample->psy_health_bits.reset();
        if(!send_bytes(x.first,ns::wire::encode(frame)))return false;
        s.sent=frame;s.sent_at=now;return true;
    }return false;
}
std::optional<native_solved_body::Frame> Endpoint::native_solved_body_published(const observer_control::Lease& lease)const{
    if(is_checkpoint_native_lease(lease))return checkpoint_native_solved_published(lease);
    if(!lease.alive())return {};
    const auto now=Clock::now();
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        const auto& s=x.second.control->native_guest.solved_body;
        if(!s.sent||now<s.sent_at||now-s.sent_at>=Impl::native_guest_source_ttl||!p_->solved_body_live(x.first,x.second,now))return {};
        return s.sent; // an exact frame sent, never the latest untransmitted native observation
    }
    return {};
}
std::optional<native_solved_body::Frame> Endpoint::native_solved_body_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    namespace ns=native_solved_body;namespace nr=native_guest_role;
    const auto actor=native_guest_actor_view(verified,local,grant);const auto game=native_guest_game_view(verified,local,grant);
    if(!actor||!game||!p_->native_solved_body_requested||!p_->native_guest_role_local||!p_->native_guest_role_local->same(owner)||!owner.socket.same(dropin_link_lifetime()))return {};
    const auto f=p_->native_solved_body_mirror.view();const auto role=p_->native_guest_role_mirror.view();
    return f&&nr::follows(*p_->native_solved_body_requested,f->scope)&&(!role||role->solved.role==f->solved.role)&&ns::matches(*actor,*game,*f)&&
        Clock::now()-p_->native_solved_body_received<Impl::native_guest_view_ttl?f:std::nullopt;
}

bool Endpoint::native_solved_body_withdrawn(const native_guest_role::LocalSource& owner)const noexcept{
    return p_->native_guest_role_local&&p_->native_guest_role_local->same(owner)&&p_->native_solved_body_requested&&p_->native_solved_body_mirror.retired();
}

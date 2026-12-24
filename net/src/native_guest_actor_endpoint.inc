bool Endpoint::enable_native_guest_actor_host(){
    if(!p_->server||!p_->dropin||!p_->local_control_address||!is_ready()||
       !p_->observer_expected_current(Clock::now()))return false;
    p_->native_guest_actor_host_enabled=true;return true;
}
void Endpoint::disable_native_guest_actor_host(){
    if(!p_->server||!p_->dropin)return;
    p_->native_guest_actor_host_enabled=false;
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->native_guest.source)x.second.control->native_guest.retired=true;
}
std::optional<personal::Binding> Endpoint::native_guest_actor_binding(const observer_control::Lease& lease)const{
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin||!p_->local_control_address||!lease.alive())return {};
    const auto now=Clock::now();
    for(const auto& x:p_->probes){const auto& peer=x.second;
        if(!peer.native_guest_capable||!peer.control||!peer.control->lease.same_lifetime(lease))continue;
        const auto& c=*peer.control;const auto& state=c.native_guest;
        if(state.retired||(state.source&&!p_->native_guest_source_current(c,now))||
           !p_->observer_paired(x.first,peer,now)||!p_->observer_action_feedback(c,now))return {};
        return p_->observer_actions_expected;
    }
    return {};
}
bool Endpoint::publish_guest_actor(const native_guest_actor::Evidence& proof){
    using namespace native_guest_actor;
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin)return false;
    auto eligible=[&](ENetPeer* peer,Impl::Probe& m,Clock::time_point now){
        if(!m.native_guest_capable||!m.control||!m.control->lease.same_lifetime(proof.lease_))return false;
        auto& c=*m.control;auto& state=c.native_guest;
        if(state.retired)return false;
        if(state.source&&(!p_->native_guest_source_current(c,now)||!p_->observer_paired(peer,m,now))){
            state.retired=true;return false;
        }
        const auto binding=observer_action_binding(c.lease);
        return binding&&observer_action::same(*binding,proof.member_)&&p_->observer_action_feedback(c,now);
    };
    bool nominated=false,sample_game=false;
    const auto before=Clock::now();
    for(auto& x:p_->probes)if(eligible(x.first,x.second,before)){
        nominated=true;const auto& g=x.second.control->native_guest.game;
        sample_game=g.requested&&!g.retired&&(g.attempt_at==Clock::time_point{}||before-g.attempt_at>=Impl::native_guest_refresh);break;
    }
    if(!nominated)return false;
    // The guarded native reads are synchronous on the same owner thread.
    // Do not retain references across either or cache a callback in ENet.
    auto row=proof.inspect();
    const auto game=sample_game&&row?proof.inspect_clock():std::nullopt;
    // Even an invalid/missing clock callback may have changed actual native
    // registry ownership without retiring every mark. Never refresh the prior
    // actor image unless it still resolves AFTER that callback.
    if(sample_game&&row)row=proof.inspect();
    const auto now=Clock::now();
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin)return false;
    for(auto& x:p_->probes){
        if(!eligible(x.first,x.second,now))continue;
        auto& c=*x.second.control;auto& s=c.native_guest;
        if(!row||!proof.source_.alive()||!proof.lease_.alive()){
            if(s.source&&s.source->same(proof.source_))s.retired=true;
            return false;
        }
        if(s.source&&(!s.source->same(proof.source_)||!s.identity||!same_identity(*s.identity,*row)))return false;
        auto permit=c.input.current(Impl::millis(now));if(!permit)return false;
        if(!s.source){s.source=proof.source_;s.identity=*row;}
        s.verified_at=now;
        bool published=s.sequence&&now-s.sent_at<Impl::native_guest_refresh;
        if(!published){
            if(s.sequence==UINT32_MAX){s.retired=true;return false;}
            if(x.first->reliableDataInTransit<12288&&enet_list_size(&x.first->outgoingCommands)<24){
                const Frame f{c.lease.offer().token,permit->key.serial,permit->key.epoch,s.sequence+1,*row};
                if(send_bytes(x.first,wire::encode(f))){++s.sequence;s.sent_at=now;published=true;}
            }
        }
        p_->publish_native_guest_game(x.first,x.second,sample_game,game,now);
        return published;
    }
    return false;
}
std::optional<native_guest_actor::View> Endpoint::native_guest_actor_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant)const{
    using namespace native_guest_actor;
    if(!p_->native_guest_actor_requested||!grant||!observer_action::matches(local,verified)||
       !observer_pairing_ready(verified)||!p_->observer_pair_claim||p_->observer_pair_claim->member!=local.player())return {};
    const auto own=observer_control_view(verified);
    const auto& f=p_->native_guest_actor_mirror.view();
    if(!own||own->grant_serial!=grant||!f||!f->row||!(f->token==verified.token)||f->grant!=grant||
       !p_->observer_permit||f->world!=p_->observer_permit->key.epoch||f->row->member!=local.player()||
       Clock::now()-p_->native_guest_actor_received>=Impl::native_guest_view_ttl)return {};
    return View{*f->row,f->grant,f->sequence};
}

bool Endpoint::request_native_guest_game(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    using namespace native_guest_actor;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote||enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    GameFrame f{GameOp::subscribe,verified.token,grant,own->world,own->sequence,0,game_identity(*own),{}};
    if(p_->native_guest_game_request){const auto& old=*p_->native_guest_game_request;
        return old.token==f.token&&old.grant==f.grant&&old.world==f.world&&old.identity==f.identity;}
    if(!send_bytes(p_->remote,game_wire::encode(f)))return false;
    p_->native_guest_game_request=f;return true;
}
std::optional<native_guest_actor::GameView> Endpoint::native_guest_game_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant)const{
    using namespace native_guest_actor;
    const auto own=native_guest_actor_view(verified,local,grant);
    const auto& f=p_->native_guest_game_mirror.view();
    if(!own||!f||!f->clock||!p_->native_guest_game_request||!matches_game(*own,*f)||
       Clock::now()-p_->native_guest_game_received>=Impl::native_guest_view_ttl)return {};
    return GameView{f->identity,f->token,f->grant,f->world,f->actor_sequence,f->sequence,*f->clock};
}

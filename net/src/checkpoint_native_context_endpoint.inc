bool Endpoint::reserve_checkpoint_native_context(const lifetime::Mark& scene,bool consent){
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;
    try{
        const auto live=checkpoint_native_live_offer();const auto completed=received_checkpoint_transfer();const auto now=Clock::now();
        auto& local=p_->checkpoint_guest_actor;auto& hold=p_->checkpoint_context_hold;
        if(!consent||!live||!completed||!completed->live()||!scene.alive()||!scene.same(p_->checkpoint_native.owner)||
           !p_->checkpoint_link||p_->checkpoint_native.phase!=Impl::CheckpointNativePhase::requested||
           hold.phase!=Impl::CheckpointContextPhase::idle||local.local||local.requested||!local.context||
           !p_->checkpoint_guest_actor_open(now))return false;
        const auto original=rw::scope(local.context->frame);const auto* grant=p_->checkpoint_guest_grant();
        if(!original||!grant)return false;
        const auto deadline=(std::min)(now+ct::native_context_timeout,p_->checkpoint_native.changed+ct::native_request_timeout);
        if(now>=deadline)return false;
        lifetime::Owner permit;
        const auto setup=local.context->frame;
        if(!p_->checkpoint_guest_signed_send(ct::Op::native_context_reserve,*grant,rw::scope_bytes(*original)))return false;
        hold.original=*original;hold.setup=setup;hold.serial=p_->checkpoint_sent_serial;hold.scene=scene;hold.reservation.emplace(std::move(permit));
        hold.deadline=deadline;hold.phase=Impl::CheckpointContextPhase::requested;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::optional<checkpoint_transfer::ContextReservation> Endpoint::checkpoint_native_context_reservation()const{
    namespace ct=checkpoint_transfer;
    try{
        const auto live=checkpoint_native_live_offer();const auto& hold=p_->checkpoint_context_hold;
        const auto now=Clock::now();const auto* grant=p_->checkpoint_guest_grant();
        if(!live||!grant||!p_->checkpoint_selected||!p_->checkpoint_link||!hold.exposed()||!hold.current(now,true)||
           !hold.original||!hold.setup||!hold.reservation||!hold.scene.same(p_->checkpoint_native.owner))return {};
        ct::ContextReservation reserved(*p_->checkpoint_selected,*live,grant->binding(),*hold.setup,hold.serial,
            hold.scene,p_->checkpoint_link->mark(),hold.reservation->mark(),hold.deadline);
        return reserved.live()?std::optional<ct::ContextReservation>(std::move(reserved)):std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::begin_checkpoint_native_context(const checkpoint_transfer::ContextReservation& reserved,bool consent){
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;
    try{
        auto& hold=p_->checkpoint_context_hold;auto& local=p_->checkpoint_guest_actor;
        if(!consent||hold.phase!=Impl::CheckpointContextPhase::reserved||local.local||local.requested||!local.context)return false;
        const auto exact=checkpoint_native_context_reservation();const auto completed=received_checkpoint_transfer();
        const auto* grant=p_->checkpoint_guest_grant();
        if(!exact||!exact->same(reserved)||!completed||!completed->live()||!grant||!hold.original||
           !p_->checkpoint_guest_signed_send(ct::Op::native_context_started,*grant,rw::scope_bytes(*hold.original)))return false;
        hold.discarded_actor=local.context->frame.actor.sequence;hold.discarded_game=local.context->frame.game.sequence;
        hold.discarded_pending=p_->checkpoint_guest_link&&p_->checkpoint_guest_link->feedback?
            p_->checkpoint_guest_link->feedback->sequence:0;
        hold.phase=Impl::CheckpointContextPhase::holding;
        p_->checkpoint_live->at.store(0,std::memory_order_release);p_->checkpoint_live.reset(); // no ordinary proof during setup
        enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::resume_checkpoint_native_context(const checkpoint_transfer::ContextReservation& reserved,bool consent){
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;
    try{
        auto& hold=p_->checkpoint_context_hold;const auto now=Clock::now();
        if(!consent||hold.phase!=Impl::CheckpointContextPhase::holding||p_->checkpoint_live||!hold.original||
           !hold.challenge.empty()||p_->checkpoint_guest_actor.local||p_->checkpoint_guest_actor.requested)return false;
        const auto exact=checkpoint_native_context_reservation();const auto* grant=p_->checkpoint_guest_grant();
        if(!exact||!exact->same(reserved)||!grant||!hold.current(now,true))return false;
        const auto nonce=remote_member_auth::fresh_challenge();if(!nonce)return false;
        auto challenge=rw::refresh_bytes({*hold.original,hold.serial,*nonce});
        if(challenge.empty()||!p_->checkpoint_guest_signed_send(ct::Op::native_context_resume,*grant,challenge))return false;
        hold.challenge=std::move(challenge);hold.challenge_deadline=(std::min)(hold.deadline,now+ct::native_load_challenge_timeout);
        hold.phase=Impl::CheckpointContextPhase::resuming;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::checkpoint_native_context_hold_current(const observer_control::Lease& lease,const lifetime::Mark& writer)const noexcept{
    try{
        const auto now=Clock::now();const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_source_current()||!writer.same(p_->checkpoint_source->native)||
           !row->context_hold.retaining()||!row->context_hold.current(now,false)||!row->pending_link||
           !row->pending_link->actor.source||row->pending_link->actor.requested)return false;
        // Retention of an already real dormant Registry owner ONLY. A
        // missing stationary ACK cannot allocate another body/role here.
        return p_->checkpoint_actor_eligible(*row,lease,nullptr,now);
    }catch(...){return false;}
}
// During post-recheck continuity only, the already existing real stationary
// Book row may re-publish its own newly read collision sample. This is not
// permission to allocate a row or use the old stationary ACK.
bool Endpoint::checkpoint_native_context_feedback_due(const observer_control::Lease& lease,const lifetime::Mark& writer)const noexcept{
    const auto* row=p_->checkpoint_remote_peer(lease);
    return row&&row->context_hold.phase==Impl::CheckpointContextPhase::awaiting_feedback&&
        checkpoint_native_context_hold_current(lease,writer);
}

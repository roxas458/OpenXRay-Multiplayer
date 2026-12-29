bool Endpoint::is_checkpoint_native_lease(const observer_control::Lease& lease)const noexcept{
    return p_->checkpoint_remote_peer(lease)!=nullptr;
}
std::optional<personal::Binding> Endpoint::checkpoint_native_actor_binding(const observer_control::Lease& lease)const{
    try{
        const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_actor_eligible(*row,lease,nullptr,Clock::now()))return {};
        const auto* grant=p_->checkpoint_host_grant(*row);return grant?std::optional<personal::Binding>(grant->binding()):std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::publish_checkpoint_native_actor(const native_guest_actor::Evidence& proof){
    namespace ng=native_guest_actor;namespace rw=checkpoint_native_role_wire;namespace ct=checkpoint_transfer;
    namespace rm=remote_native_motion;
    try{
        auto eligible=[&](){
            const auto* row=p_->checkpoint_remote_peer(proof.lease_);
            return row&&p_->checkpoint_actor_eligible(*row,proof.lease_,&proof.member_,Clock::now());
        };
        if(!eligible())return false;
        // Actual private Registry callback on its owner thread, never
        // retain a raw reference or native read callback across network poll.
        auto actual=proof.inspect();const auto clock=actual?proof.inspect_clock():std::nullopt;
        if(actual&&clock)actual=proof.inspect();
        if(!actual||!clock||!proof.source_.alive()||!eligible())return false;
        auto* row=p_->checkpoint_remote_peer(proof.lease_);auto* peer=p_->checkpoint_remote_socket(proof.lease_);
        if(!row||!peer)return false;auto& pending=*row->pending_link;auto& stage=pending.actor;
        if(stage.source&&(!stage.source->same(proof.source_)||!stage.actual||!ng::same_identity(*stage.actual,*actual)||
            !stage.clock||!ng::follows(*stage.clock,*clock))){stage.retired=true;return false;}
        if(!stage.source){
            // Exact pre-body seed location/aim; health is the actual private
            // restored CActor Evidence, never the default Book/peer value.
            if(!pending.acknowledged||pending.acknowledged->frame.body.position!=actual->body.position||
               pending.acknowledged->frame.body.yaw!=actual->body.yaw||pending.acknowledged->frame.pitch!=actual->pitch)return false;
            for(const auto& local:p_->probes)if(local.second.control){
                const auto& prior=local.second.control->native_guest;
                if(prior.source&&prior.source->alive()&&prior.identity&&
                   (prior.source->overlaps_native_owner(proof.source_)||ng::same_party_actor(ng::game_identity(*prior.identity),ng::game_identity(*actual))))return false;
            }
            for(const auto& other:p_->checkpoint_peers)if(other.first!=peer&&other.second.pending_link){
                const auto& prior=other.second.pending_link->actor;
                if(prior.source&&prior.source->alive()&&prior.actual&&
                   (prior.source->overlaps_native_owner(proof.source_)||ng::same_party_actor(ng::game_identity(*prior.actual),ng::game_identity(*actual))))return false;
            }
            if(p_->observer_serial==UINT64_MAX)return false;
            stage.source=proof.source_;stage.grant=++p_->observer_serial; // unique descriptor identity, NOT a control permit
        }
        const auto now=Clock::now();stage.actual=*actual;stage.clock=*clock;stage.verified_at=now;
        auto& hold=row->context_hold;
        if(hold.phase==Impl::CheckpointContextPhase::holding||hold.phase==Impl::CheckpointContextPhase::awaiting_ack)return true;
        const bool refreshing=hold.phase==Impl::CheckpointContextPhase::resuming;
        const bool active_ack=row->native.phase==Impl::CheckpointNativePhase::active&&row->control.lane&&
            row->control.lane->acknowledged&&p_->checkpoint_motion_host_open(*row,now);
        const auto interval=rm::descriptor_period(active_ack,stage.requested.has_value());
        if(!refreshing&&stage.context&&now-stage.sent_at<interval)return true;
        const auto sequence=stage.context?stage.context->frame.actor.sequence:0;
        if(sequence==UINT32_MAX){stage.retired=true;return false;}
        const ng::Frame actor{proof.lease_.offer().token,stage.grant,proof.lease_.world(),sequence+1,*actual};
        const ng::GameFrame game{ng::GameOp::context,actor.token,actor.grant,actor.world,actor.sequence,actor.sequence,ng::game_identity(*actual),*clock};
        const rw::Context context{actor,game};auto payload=rw::encode(context);
        auto op=ct::Op::native_actor_context;
        if(refreshing){
            auto challenge=rw::refresh(hold.challenge,false);
            if(!challenge||!hold.current(now,false)||hold.response.size()||stage.requested)return false;
            challenge->context=context;payload=rw::refresh_bytes(*challenge);op=ct::Op::native_context_rechecked;
            // Nonce reply is minted ONLY here, after the next actual owner
            // Evidence read, never by ENet polling or a cached context.
        }
        const auto* grant=p_->checkpoint_host_grant(*row);bool sent=false;
        if(!grant||payload.empty()||!p_->checkpoint_signed_send(peer,*row,*grant,op,payload,sent)||!sent)return false;
        if(refreshing){hold.response=std::move(payload);hold.phase=Impl::CheckpointContextPhase::awaiting_ack;}
        stage.context=Impl::CheckpointTimedActorContext{context,now};stage.sent_at=now;
        stage.contexts[actor.sequence%stage.contexts.size()]=stage.context;
        return true;
    }catch(...){return false;}
}
std::optional<native_guest_role::Scope> Endpoint::checkpoint_native_role_request(const observer_control::Lease& lease)const{
    namespace nr=native_guest_role;
    try{
        const auto now=Clock::now();const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_actor_eligible(*row,lease,nullptr,now))return {};
        const auto current=p_->checkpoint_actor_scope(*row,now);const auto& requested=row->pending_link->actor.requested;
        return current&&requested&&nr::follows(*requested,*current)?requested:std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::publish_checkpoint_native_solved(const native_solved_body::HostEvidence& proof){
    namespace ns=native_solved_body;namespace ng=native_guest_actor;namespace nr=native_guest_role;
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;
    try{
        auto eligible=[&](){
            const auto* row=p_->checkpoint_remote_peer(proof.lease_);
            if(!row||row->late_first||!p_->checkpoint_actor_eligible(*row,proof.lease_,&proof.member_,Clock::now()))return false;
            const auto& stage=row->pending_link->actor;const auto current=p_->checkpoint_actor_scope(*row,Clock::now());
            return stage.source&&stage.requested&&current&&nr::follows(*stage.requested,*current)&&
                proof.source_.native(*stage.source)&&current->identity==ng::game_identity(proof.identity_)&&
                current->token==proof.identity_.offer&&current->world==proof.identity_.world;
        };
        if(!eligible())return false;
        const auto actual=proof.read();if(!actual||!proof.source_.alive()||!eligible())return false;
        auto* row=p_->checkpoint_remote_peer(proof.lease_);auto* peer=p_->checkpoint_remote_socket(proof.lease_);
        if(!row||!peer)return false;auto& stage=row->pending_link->actor;const auto now=Clock::now();
        if(stage.solved_source&&(!stage.solved_source->same(proof.source_)||!stage.solved_sample||
            actual->solved.role!=stage.solved_sample->solved.role||actual->solved.step<stage.solved_sample->solved.step||
            (actual->solved.step==stage.solved_sample->solved.step&&!(actual->sample==stage.solved_sample->sample))||
            (actual->solved.step>stage.solved_sample->solved.step&&(actual->sample.body_step<stage.solved_sample->sample.body_step||
               actual->sample.elapsed_seconds<=stage.solved_sample->sample.elapsed_seconds||!ns::follows_path(stage.solved_sample->sample,actual->sample))))){
            stage.retired=true;return false;
        }
        if(!stage.solved_source)stage.solved_source=proof.source_;
        stage.solved_sample=*actual;stage.solved_at=now;
        // Only a solved sample corresponding to the actual sent actor+game
        // context may be transmitted. No newer unsent native pose is cited.
        const auto current=p_->checkpoint_actor_scope(*row,now);
        if(!current||!stage.context)return false;
        const auto own=rw::actor(stage.context->frame);const auto game=rw::game(stage.context->frame);
        if(!(own.body==actual->sample.body)||own.pitch!=actual->sample.pitch||
           (stage.solved_sent&&(current->actor_sequence<=stage.solved_sent->frame.scope.actor_sequence||
             actual->solved.step<=stage.solved_sent->frame.solved.step)))return true;
        const auto sequence=stage.solved_sent?stage.solved_sent->frame.sequence:0;
        if(sequence==UINT32_MAX){stage.retired=true;return false;}
        ns::Frame frame{ns::Op::snapshot,*current,sequence+1,actual->solved,actual->sample};
        frame.psyche_protocol=frame.sample->path_distance.has_value();
        if(!frame.psyche_protocol)frame.sample->psy_health_bits.reset();
        if(!ns::matches(own,game,frame))return false;
        const auto* grant=p_->checkpoint_host_grant(*row);bool sent=false;
        if(!grant||!p_->checkpoint_signed_send(peer,*row,*grant,ct::Op::native_solved_context,ns::wire::encode(frame),sent)||!sent)return false;
        stage.solved_sent=Impl::CheckpointTimedSolved{frame,now};return true;
    }catch(...){return false;}
}
std::optional<native_solved_body::Frame> Endpoint::checkpoint_native_solved_published(const observer_control::Lease& lease)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        const auto now=Clock::now();const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_actor_eligible(*row,lease,nullptr,now))return {};
        const auto& stage=row->pending_link->actor;const auto current=p_->checkpoint_actor_scope(*row,now);
        if(!current||!stage.requested||!stage.solved_source||!stage.solved_sent||
           now<stage.solved_sent->at||now-stage.solved_sent->at>=rm::source_ttl||
           !nr::follows(*stage.requested,stage.solved_sent->frame.scope)||!nr::follows(stage.solved_sent->frame.scope,*current))return {};
        return stage.solved_sent->frame;
    }catch(...){return {};}
}
bool Endpoint::publish_checkpoint_native_role(const native_guest_role::HostEvidence& proof){
    namespace nr=native_guest_role;namespace nm=native_guest_motion;namespace ct=checkpoint_transfer;namespace rm=remote_native_motion;
    try{
        auto eligible=[&](){
            const auto* row=p_->checkpoint_remote_peer(proof.lease_);
            if(!row||row->late_first||!p_->checkpoint_actor_eligible(*row,proof.lease_,&proof.member_,Clock::now()))return false;
            const auto& stage=row->pending_link->actor;
            return stage.source&&stage.requested&&stage.solved_source&&proof.source_.native(*stage.source)&&
                stage.solved_source->role_lifetime_matches(proof.source_.role_lifetime())&&
                nm::exact_scope(*stage.requested,proof.owner_)&&
                (row->native.phase==Impl::CheckpointNativePhase::requested||proof.source_.role_lifetime_matches(row->native.owner))&&
                checkpoint_native_solved_published(proof.lease_).has_value();
        };
        if(!eligible())return false;
        const auto actual=proof.read();if(!actual||!proof.source_.alive()||!eligible())return false;
        auto* row=p_->checkpoint_remote_peer(proof.lease_);auto* peer=p_->checkpoint_remote_socket(proof.lease_);
        if(!row||!peer)return false;auto& stage=row->pending_link->actor;const auto now=Clock::now();
        const auto solved=checkpoint_native_solved_published(proof.lease_);
        if(!solved||!(solved->solved==*actual))return false;
        if(stage.role_source&&(!stage.role_source->same(proof.source_)||!stage.role_sample||
           stage.role_sample->role!=actual->role||actual->step<stage.role_sample->step)){
            stage.retired=true;return false;
        }
        for(const auto& local:p_->probes)if(local.second.control){
            const auto& prior=local.second.control->native_guest.role;
            if(prior.source&&prior.source->alive()&&(prior.source->overlaps_native_role(proof.source_)||
               (prior.solved&&prior.solved->role==actual->role)))return false;
        }
        for(const auto& other:p_->checkpoint_peers)if(other.first!=peer&&other.second.pending_link){
            const auto& prior=other.second.pending_link->actor;
            if(prior.role_source&&prior.role_source->alive()&&(prior.role_source->overlaps_native_role(proof.source_)||
               (prior.role_sample&&prior.role_sample->role==actual->role)))return false;
        }
        if(!stage.role_source)stage.role_source=proof.source_;
        if(!stage.role_sample||actual->step>stage.role_sample->step)stage.step_at=now;
        stage.role_sample=*actual;stage.role_at=now;
        // The real existing native Registry calls this after its separate
        // actual solved-body Evidence publication. Once the independent
        // NativeReceipt and local guest subscription exist, that exact sent
        // sample + current local role proof can drive the OR transport.
        // No second artificial Registry callback or controller is required.
        if(row->native.phase==Impl::CheckpointNativePhase::active&&row->control.subscribed&&solved->sample)
            (void)p_->checkpoint_motion_publish_verified(peer,*row,proof.lease_,proof.member_,proof.source_,*stage.solved_source,
                *actual,*solved->sample,now);
        // A live independently acknowledged OR role already carries this
        // exact solver/body information. Retain the OT admission stamp
        // (never retime it); no redundant reliable role grant at 4Hz.
        if(row->native.phase==Impl::CheckpointNativePhase::active&&row->control.lane&&p_->checkpoint_motion_host_open(*row,now)){
            const auto& lane=*row->control.lane;
            if(lane.acknowledged&&rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)&&
               lane.role.same(proof.source_)&&lane.body.same(*stage.solved_source)&&
               nr::follows(lane.acknowledged->frame.scope,solved->scope)&&
               lane.acknowledged->frame.solved.role==actual->role&&lane.acknowledged->frame.solved.step<=actual->step)return true;
        }
        if(stage.role_sent&&(now-stage.role_sent_at<rm::feedback_period||actual->step<=stage.role_sent->frame.solved.step))return true;
        if(stage.role_sent&&stage.role_sent->frame.sequence==UINT32_MAX){stage.retired=true;return false;}
        const nr::Frame frame{nr::Op::grant,solved->scope,stage.role_sent?stage.role_sent->frame.sequence+1:1,*actual};
        const auto* grant=p_->checkpoint_host_grant(*row);bool sent=false;
        if(!grant||!p_->checkpoint_signed_send(peer,*row,*grant,ct::Op::native_role_grant,nr::wire::encode(frame),sent)||!sent)return false;
        stage.role_sent=Impl::CheckpointTimedRole{frame,now};stage.issued[frame.sequence%stage.issued.size()]=stage.role_sent;
        stage.role_sent_at=now;return true;
    }catch(...){return false;}
}
std::optional<native_guest_role::Frame> Endpoint::checkpoint_native_role_current(const observer_control::Lease& lease)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        const auto now=Clock::now();const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_actor_eligible(*row,lease,nullptr,now))return {};
        const auto& stage=row->pending_link->actor;const auto current=p_->checkpoint_actor_scope(*row,now);
        if(row->control.lane&&p_->checkpoint_motion_host_open(*row,now)){
            const auto& moved=*row->control.lane;
            // After the independent authenticated OR installed ACK, its
            // actual same role remains the controller witness. No stale
            // pre-receipt ACK can compete with that later physical state.
            if(moved.acknowledged&&now>=moved.ack_at&&now-moved.ack_at<rm::source_ttl&&
               now>=moved.acknowledged->at&&now-moved.acknowledged->at<rm::source_ttl&&
               current&&nr::follows(moved.acknowledged->frame.scope,*current)&&
               stage.role_sample&&moved.acknowledged->frame.solved.role==stage.role_sample->role&&
               moved.acknowledged->frame.solved.step<=stage.role_sample->step)return moved.acknowledged->frame;
            if(moved.acknowledged)return {};
        }
        if(!current||!stage.role_source||!stage.role_sample||!stage.acknowledged||
           now<stage.ack_at||now-stage.ack_at>=rm::source_ttl||now<stage.acknowledged->at||now-stage.acknowledged->at>=rm::source_ttl||
           !nr::follows(stage.acknowledged->frame.scope,*current)||stage.acknowledged->frame.solved.role!=stage.role_sample->role||
           stage.acknowledged->frame.solved.step>stage.role_sample->step)return {};
        return stage.acknowledged->frame; // actual sent grant, independently acknowledged exact sample
    }catch(...){return {};}
}
void Endpoint::retire_checkpoint_native_role(const observer_control::Lease& lease)noexcept{
    for(auto& row:p_->checkpoint_peers)if(row.second.pending_link&&row.second.pending_link->armed&&
       row.second.pending_link->armed->same_retirement_lifetime(lease)){
        row.second.pending_link->actor.retired=true;
        if(row.second.control.lane){row.second.control.lane->retired=true;row.second.control.lane->motion.retire();}
        return;
    }
}
lifetime::Mark Endpoint::checkpoint_native_live_link_lifetime()const noexcept{
    try{return checkpoint_native_live_offer()&&p_->checkpoint_link?p_->checkpoint_link->mark():lifetime::Mark{};}catch(...){return {};}
}
std::optional<native_guest_actor::View> Endpoint::checkpoint_native_actor_view()const{
    if(p_->checkpoint_context_hold.held()||!checkpoint_native_live_offer()||!p_->checkpoint_guest_actor.context)return {};
    return checkpoint_native_role_wire::actor(p_->checkpoint_guest_actor.context->frame);
}
std::optional<native_guest_actor::GameView> Endpoint::checkpoint_native_game_view()const{
    if(p_->checkpoint_context_hold.held()||!checkpoint_native_live_offer()||!p_->checkpoint_guest_actor.context)return {};
    return checkpoint_native_role_wire::game(p_->checkpoint_guest_actor.context->frame);
}
std::optional<native_guest_actor::View> Endpoint::checkpoint_native_actor_view(const native_guest_role::Scope& exact)const{
    if(!checkpoint_native_live_offer())return {};
    const auto* context=p_->checkpoint_guest_context(exact,Clock::now());
    return context?std::optional<native_guest_actor::View>(checkpoint_native_role_wire::actor(context->frame)):std::nullopt;
}
std::optional<native_guest_actor::GameView> Endpoint::checkpoint_native_game_view(const native_guest_role::Scope& exact)const{
    if(!checkpoint_native_live_offer())return {};
    const auto* context=p_->checkpoint_guest_context(exact,Clock::now());
    return context?std::optional<native_guest_actor::GameView>(checkpoint_native_role_wire::game(context->frame)):std::nullopt;
}
bool Endpoint::request_checkpoint_native_role(const native_guest_role::LocalSource& owner){
    namespace nr=native_guest_role;namespace ct=checkpoint_transfer;
    try{
        const auto native=checkpoint_native_live_offer();const auto* grant=p_->checkpoint_guest_grant();
        if(!native||!grant||p_->checkpoint_context_hold.reserved()||(p_->checkpoint_context_hold.serial&&!p_->checkpoint_context_hold.feedback_seen)||
           !owner.alive()||!p_->checkpoint_link||!owner.socket.same(p_->checkpoint_link->mark())||
           !owner.scene.same(p_->checkpoint_native.owner)||p_->checkpoint_native.phase!=Impl::CheckpointNativePhase::requested||
           !p_->checkpoint_guest_actor.context)return false;
        auto& local=p_->checkpoint_guest_actor;
        if(local.local)return local.local->same(owner)&&local.requested.has_value();
        const auto scope=checkpoint_native_role_wire::scope(local.context->frame);if(!scope)return false;
        const nr::Frame request{nr::Op::request,*scope,0,{}};
        if(!p_->checkpoint_guest_signed_send(ct::Op::native_role_interest,*grant,nr::wire::encode(request)))return false;
        local.local=owner;local.requested=*scope;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::optional<native_guest_role::Frame> Endpoint::checkpoint_native_role_view(const native_guest_role::LocalSource& owner)const{
    if((p_->checkpoint_motion_guest&&p_->checkpoint_motion_guest->acknowledged)||!checkpoint_native_live_offer()||!p_->checkpoint_guest_actor.local||!p_->checkpoint_guest_actor.local->same(owner)||
       !p_->checkpoint_guest_actor.role||!p_->checkpoint_guest_actor.role_body||
       !p_->checkpoint_guest_context(p_->checkpoint_guest_actor.role->frame.scope,Clock::now()))return {};
    return p_->checkpoint_guest_actor.role->frame;
}
std::optional<native_solved_body::Frame> Endpoint::checkpoint_native_solved_body_view(const native_guest_role::LocalSource& owner)const{
    return checkpoint_native_role_view(owner)?std::optional<native_solved_body::Frame>(p_->checkpoint_guest_actor.role_body->frame):std::nullopt;
}
bool Endpoint::acknowledge_checkpoint_native_role(const native_guest_role::LocalSource& owner,const native_guest_role::Frame& installed,
        const native_solved_body::Frame& body){
    namespace nr=native_guest_role;namespace nm=native_guest_motion;namespace rw=checkpoint_native_role_wire;namespace ct=checkpoint_transfer;
    try{
        // A first real local role ACK can lead to immediate host activation
        // and a stock common save that retires this socket. Require exact
        // durable readback of its own authenticated key beforehand. Query
        // the actual fresh role and body *after* the protected OS read.
        if(!p_->checkpoint_guest_actor.local||!p_->checkpoint_guest_actor.local->same(owner))return false;
        if(!p_->checkpoint_guest_actor.ack){
            const auto* persisted_grant=p_->checkpoint_guest_grant();
            if(!persisted_grant||!remote_member_auth::guest_persisted_current(p_->checkpoint_guest_credential,*persisted_grant))return false;
        }
        const auto actual=checkpoint_native_role_view(owner);const auto solved=checkpoint_native_solved_body_view(owner);
        const auto* grant=p_->checkpoint_guest_grant();
        if(!actual||!solved||!grant||installed.op!=nr::Op::grant||!nr::valid(installed)||
           !nm::exact_scope(actual->scope,installed.scope)||actual->sequence!=installed.sequence||
           !(actual->solved==installed.solved)||!rw::same_solved(*solved,body))return false;
        auto& local=p_->checkpoint_guest_actor;
        if(local.ack==installed.sequence)return true; // exact previously queued, never another receipt
        if(local.ack>installed.sequence)return false;
        auto ack=installed;ack.op=nr::Op::acknowledge;
        if(!p_->checkpoint_guest_signed_send(ct::Op::native_role_seen,*grant,nr::wire::encode(ack)))return false;
        local.ack=installed.sequence;local.ack_role=installed;local.ack_body=body;return true;
    }catch(...){return false;}
}

bool Endpoint::request_checkpoint_native_late_first(const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,
        const native_guest_role::Scope& role,const lifetime::Mark& actual_trial,std::uint32_t minimum_generation){
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;namespace nm=native_guest_motion;namespace nr=native_guest_role;
    try{
        const auto now=Clock::now();
        if(!request.live()||!actual_trial.alive()||!minimum_generation||minimum_generation<=request.offer().base.generation||
           !p_->checkpoint_source_current()||!p_->checkpoint_attached_current()||
           !checkpoint_native_pending_control_current(request,lease,p_->checkpoint_source->native)||
           actual_trial.same(request.link_)||actual_trial.same(request.pending_)||actual_trial.same(request.source_)||
           actual_trial.same(request.attachment_)||actual_trial.same(lease.body_lifetime())||actual_trial.same(lease.control_lifetime()))return false;
        auto* row=p_->checkpoint_remote_peer(lease);auto* peer=p_->checkpoint_remote_socket(lease);
        if(!row||!peer||peer->host!=p_->checkpoint_listener||peer->state!=ENET_PEER_STATE_CONNECTED||!row->selected||
           !row->pending_link||!p_->checkpoint_actor_eligible(*row,lease,&request.member_,now))return false;
        auto& actor=row->pending_link->actor;const auto current=p_->checkpoint_actor_scope(*row,now);
        // The native Registry must have already independently verified the
        // actual prepared trial, pristine absent member and private stock
        // bag. This transport additionally proves the real descriptor and
        // accepted exact local role intent; no solver/native role exists.
        if(!actor.source||!actor.source->distinct(actual_trial)||!actor.actual||!actor.clock||!actor.requested||
           actor.solved_source||actor.role_source||!nm::exact_scope(*actor.requested,role)||!current||!nr::follows(role,*current))return false;
        for(const auto& item:p_->checkpoint_peers)if(&item.second!=row){
            const auto& other=item.second;
            if(actual_trial.same(other.link.mark())||actual_trial.same(other.native.owner)||
               (other.native.pending&&actual_trial.same(other.native.pending->mark()))||
               (other.late_first&&actual_trial.same(other.late_first->trial)))return false;
            if(other.pending_link){const auto& pending=*other.pending_link;
                if((pending.armed&&(actual_trial.same(pending.armed->control_lifetime())||actual_trial.same(pending.armed->body_lifetime())))||
                   (pending.actor.source&&!pending.actor.source->distinct(actual_trial)))return false;}
        }
        if(!row->late_first){
            const auto nonce=remote_member_auth::fresh_challenge();if(!nonce)return false;
            const auto deadline=(std::min)(now+ct::native_late_first_timeout,row->native.changed+ct::native_request_timeout);
            if(now>=deadline)return false;
            row->late_first.emplace(Impl::CheckpointLateFirstHost{{role,request.request_serial(),minimum_generation,*nonce},actual_trial,deadline,false,false});
        }
        auto& late=*row->late_first;
        if(!late.trial.same(actual_trial)||late.notice.request!=request.request_serial()||late.notice.minimum_generation!=minimum_generation||
           !nm::exact_scope(late.notice.scope,role)||!p_->checkpoint_late_first_host_open(*row,now))return false;
        if(late.sent)return true;
        // Only this actual native owner frame may first queue the signed
        // rejoin intent. ENet poll alone cannot create a trial or enrollment.
        const auto* grant=p_->checkpoint_host_grant(*row);bool sent=false;const auto body=rw::late_first_bytes(late.notice);
        if(!grant||body.empty()||!p_->checkpoint_signed_send(peer,*row,*grant,ct::Op::native_late_first_notice,body,sent))return false;
        if(sent){late.sent=true;enet_host_flush(p_->checkpoint_listener);}return true;
    }catch(...){return false;}
}
bool Endpoint::checkpoint_native_late_first_ready(const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,
        const native_guest_role::Scope& role,const lifetime::Mark& actual_trial,std::uint32_t minimum_generation)const noexcept{
    try{
        const auto* row=p_->checkpoint_remote_peer(lease);const auto now=Clock::now();
        if(!row||!row->late_first||!p_->checkpoint_source_current()||!checkpoint_native_pending_control_current(request,lease,p_->checkpoint_source->native)||
           !p_->checkpoint_late_first_host_open(*row,now))return false;
        const auto& late=*row->late_first;
        return late.sent&&late.acknowledged&&late.trial.same(actual_trial)&&late.notice.request==request.request_serial()&&
            late.notice.minimum_generation==minimum_generation&&native_guest_motion::exact_scope(late.notice.scope,role);
    }catch(...){return false;}
}
std::optional<checkpoint_transfer::LateFirstNotice> Endpoint::checkpoint_native_late_first_view(const native_guest_role::LocalSource& owner)const{
    namespace ct=checkpoint_transfer;
    try{
        const auto now=Clock::now();const auto& actor=p_->checkpoint_guest_actor;
        if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(now)||!p_->checkpoint_late_first_guest||
           !p_->checkpoint_selected||!p_->checkpoint_link||!actor.local||!actor.local->same(owner)||
           !p_->checkpoint_late_first_guest_open(now))return {};
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return {};
        const auto& late=*p_->checkpoint_late_first_guest;
        ct::LateFirstNotice notice(*p_->checkpoint_selected,grant->binding(),late.notice,owner.scene,owner.socket,late.deadline);
        return notice.live()?std::optional<ct::LateFirstNotice>(std::move(notice)):std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::acknowledge_checkpoint_native_late_first(const native_guest_role::LocalSource& owner,const checkpoint_transfer::LateFirstNotice& notice){
    namespace ct=checkpoint_transfer;namespace rw=checkpoint_native_role_wire;
    try{
        // The signed notice ACK permits real host enrollment/save, which
        // can immediately close this link. Read the exact protected key
        // before viewing the fresh nonce and pending role scope.
        if(!p_->checkpoint_guest_actor.local||!p_->checkpoint_guest_actor.local->same(owner))return false;
        const auto* persisted_grant=p_->checkpoint_guest_grant();
        if(!persisted_grant||!remote_member_auth::guest_persisted_current(p_->checkpoint_guest_credential,*persisted_grant))return false;
        const auto exact=checkpoint_native_late_first_view(owner);const auto* grant=p_->checkpoint_guest_grant();
        if(!exact||!exact->same(notice)||!grant||!p_->checkpoint_late_first_guest||p_->checkpoint_late_first_guest->acknowledged)return false;
        auto& late=*p_->checkpoint_late_first_guest;const auto body=rw::late_first_bytes(late.notice);
        if(body.empty()||!p_->checkpoint_guest_signed_send(ct::Op::native_late_first_ack,*grant,body))return false;
        // Local explicit Join owner may now retain a bounded newer-source
        // retry intent. The connected old notice is not an enrollment proof
        // and must never be accepted as a NativeReceipt on a new socket.
        late.acknowledged=true;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}

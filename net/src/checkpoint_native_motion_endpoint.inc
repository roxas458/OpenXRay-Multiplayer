bool Endpoint::publish_checkpoint_native_motion(const checkpoint_transfer::NativeReceipt& receipt,
        const native_guest_role::HostEvidence& role,const native_solved_body::HostEvidence& body){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;namespace ns=native_solved_body;
    try{
        if(!active()||!p_->checkpoint_attached_current()||receipt.side()!=checkpoint_transfer::NativeSide::host||!receipt.live()||
           !role.lease_.alive()||!role.lease_.same_lifetime(body.lease_)||
           !receipt.link_lifetime().same(role.lease_.control_lifetime())||role.lease_.world()!=p_->ground_generation||
           !rm::matched_offer(receipt.offer(),role.lease_.offer())||!observer_action::same(receipt.member(),role.member_)||
           !observer_action::same(role.member_,body.member_)||
           !role.source_.role_lifetime_matches(receipt.owner_lifetime())||!body.source_.role_lifetime_matches(receipt.owner_lifetime())||
           !body.source_.native(role.source_.native_source())||!(role.owner_.token==role.lease_.offer().token)||
           !nr::valid(role.owner_)||role.owner_.identity.member!=receipt.member().player()||
           !(role.owner_.identity==native_guest_actor::game_identity(body.identity_))||
           !(body.identity_.offer==role.owner_.token)||body.identity_.world!=role.owner_.world)return false;
        // Exact same authenticated attached socket and actual NativeReceipt.
        // Never hold its map iterator across independent native callbacks.
        auto target=[&]()->ENetPeer*{
            if(!receipt.live()||!p_->checkpoint_source_current()||!p_->checkpoint_attached_current())return nullptr;
            for(const auto& item:p_->checkpoint_peers){
                const auto& row=item.second;
                if(!row.link.mark().same(receipt.link_))continue;
                const auto* grant=p_->checkpoint_host_grant(row);
                if(item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||!row.selected||
                   !grant||!observer_action::same(grant->binding(),receipt.member_)||!checkpoint_transfer::same(*row.selected,receipt.selected_)||
                   row.native.phase!=Impl::CheckpointNativePhase::active||!row.native.current(Clock::now())||
                   row.native.request_serial!=receipt.serial_||!row.native.owner.same(receipt.owner_)||
                   row.native.proof!=receipt.proof_.lock()||!p_->checkpoint_motion_host_open(row,Clock::now())||
                   !row.pending_link||!row.pending_link->armed||!row.pending_link->armed->same_lifetime(role.lease_)||
                   !p_->checkpoint_pending_link_open(row,Clock::now())||!row.control.subscribed||
                   !(*row.control.subscribed==role.lease_.offer().token))return nullptr;
                return item.first;
            }return nullptr;
        };
        auto* peer=target();if(!peer)return false;
        const auto actual_role=role.read();const auto actual_body=body.read();
        if(!actual_role||!actual_body||!(*actual_role==actual_body->solved)||actual_role->role!=body.role_||
           !role.lease_.alive()||!role.source_.alive()||!body.source_.alive()||target()!=peer)return false;
        auto found=p_->checkpoint_peers.find(peer);if(found==p_->checkpoint_peers.end())return false;
        auto& row=found->second;auto& transport=row.control;const auto now=Clock::now();
        // A remote role is not a second alias of an already active local
        // loopback Probe/body, nor another authenticated peer's controller.
        for(const auto& local:p_->probes)if(local.second.control){
            const auto& c=*local.second.control;const auto& r=c.native_guest.role;
            if(c.lease.control_lifetime().same(role.lease_.control_lifetime())||
               c.lease.body_lifetime().same(role.lease_.body_lifetime())||
               (r.source&&r.source->alive()&&(r.source->overlaps_native_role(role.source_)||
               (r.solved&&r.solved->role==actual_role->role))))return false;
        }
        for(const auto& other:p_->checkpoint_peers)if(other.first!=peer&&other.second.control.lane){
            const auto& lane=*other.second.control.lane;
            if(lane.lease.alive()&&(lane.role.overlaps_native_role(role.source_)||lane.solved.role==actual_role->role||
               lane.lease.body_lifetime().same(role.lease_.body_lifetime())||observer_action::same(lane.member,role.member_)))return false;
        }
        if(!transport.lane){
            transport.lane.emplace(Impl::CheckpointMotionHostLane{role.lease_,role.member_,role.source_,body.source_,
                role.owner_,*actual_role,actual_body->sample,now,now});
        }else{
            auto& lane=*transport.lane;
            if(!lane.lease.same_lifetime(role.lease_)||!lane.role.same(role.source_)||!lane.body.same(body.source_)||
               !nr::follows(lane.scope,role.owner_)||actual_role->role!=lane.solved.role||actual_role->step<lane.solved.step||
               (actual_role->step==lane.solved.step&&!(lane.sample==actual_body->sample))||
               (actual_role->step>lane.solved.step&&(actual_body->sample.body_step<lane.sample.body_step||
                 actual_body->sample.elapsed_seconds<=lane.sample.elapsed_seconds||!ns::follows_path(lane.sample,actual_body->sample)))){
                lane.retired=true;lane.motion.retire();return false;
            }
            if(actual_role->step>lane.solved.step)lane.step_at=now;
            lane.scope=role.owner_;lane.solved=*actual_role;lane.sample=actual_body->sample;lane.verified_at=now;
        }
        auto& lane=*transport.lane;
        if(!p_->checkpoint_motion_host_open(row,now)||!receipt.live())return false;
        if(p_->native_party_sleep_ticket){lane.motion.suspend_through(lane.feedback_sequence);return true;}
        if(lane.feedback_sequence&&now-lane.sent_at<rm::feedback_period)return true;
        if(lane.feedback_sequence){
            const auto& last=lane.issued[lane.feedback_sequence%lane.issued.size()];
            if(!last||last->frame.solved.step>=lane.solved.step)return true;
        }
        if(lane.feedback_sequence==UINT32_MAX||transport.sent_reliable==UINT64_MAX)return false;
        const nr::Frame grant_frame{nr::Op::grant,lane.scope,lane.feedback_sequence+1,lane.solved};
        ns::Frame solved_frame{ns::Op::snapshot,lane.scope,grant_frame.sequence,lane.solved,lane.sample};
        solved_frame.psyche_protocol=solved_frame.sample->path_distance.has_value();
        if(!solved_frame.psyche_protocol)solved_frame.sample->psy_health_bits.reset();
        const auto* grant=p_->checkpoint_host_grant(row);if(!grant)return false;
        rm::Frame packet{rm::Op::feedback,row.selected->offer.token,lane.scope.token,row.native.request_serial,transport.sent_reliable+1};
        packet.feedback=rm::Feedback{grant_frame,solved_frame};
        if(!p_->checkpoint_motion_send(peer,*grant,std::move(packet)))return false;
        ++transport.sent_reliable;lane.feedback_sequence=grant_frame.sequence;lane.sent_at=now;
        lane.issued[grant_frame.sequence%lane.issued.size()]=Impl::CheckpointMotionHostLane::Issued{grant_frame,now};
        return true;
    }catch(...){return false;}
}
bool Endpoint::bind_checkpoint_native_motion_guest(const checkpoint_transfer::NativeReceipt& receipt,const bootstrap::Offer& admitted,
        const native_guest_role::LocalSource& owner,const native_guest_role::Scope& local_role){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        const auto exact=checkpoint_native_guest_receipt();const auto native=checkpoint_native_live_offer();const auto now=Clock::now();
        if(!native||!bootstrap::same(*native,admitted)||!exact||!receipt.live()||receipt.side()!=checkpoint_transfer::NativeSide::guest||
           receipt.serial_!=exact->serial_||!receipt.link_.same(exact->link_)||!receipt.owner_.same(exact->owner_)||
           receipt.proof_.lock()!=exact->proof_.lock()||!checkpoint_transfer::same(receipt.selected_,exact->selected_)||
           !observer_action::same(receipt.member_,exact->member_)||!rm::matched_offer(receipt.offer(),admitted)||
           !owner.alive()||!owner.scene.same(receipt.install_lifetime())||!owner.socket.same(receipt.link_lifetime())||
           !nr::valid(local_role)||!(local_role.token==admitted.token)||local_role.identity.member!=receipt.member().player()||
           p_->checkpoint_motion_guest)return false;
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return false;
        Impl::CheckpointMotionGuest local{admitted,owner,local_role,now};
        rm::Frame packet{rm::Op::subscribe,receipt.offer().token,admitted.token,receipt.request_serial(),1};
        if(!p_->checkpoint_motion_send(p_->remote,*grant,std::move(packet)))return false;
        local.sent_reliable=1;p_->checkpoint_motion_guest.emplace(std::move(local));enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::optional<remote_native_motion::Feedback> Endpoint::checkpoint_native_motion_view(const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!p_->checkpoint_motion_guest_open(now)||
       !checkpoint_native_guest_receipt()||!p_->checkpoint_motion_guest->feedback)return {};
    return p_->checkpoint_motion_guest->feedback;
}
bool Endpoint::acknowledge_checkpoint_native_motion(const native_guest_role::LocalSource& owner,const remote_native_motion::Feedback& installed){
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    try{
        const auto actual=checkpoint_native_motion_view(owner);const auto* grant=p_->checkpoint_guest_grant();
        if(!actual||!grant||!rm::same(*actual,installed))return false;
        auto& local=*p_->checkpoint_motion_guest;
        if(local.sent_reliable==UINT64_MAX||(local.acknowledged&&installed.grant.sequence<=local.acknowledged->grant.sequence))return false;
        auto ack=installed.grant;ack.op=nr::Op::acknowledge;
        rm::Frame packet{rm::Op::ack,p_->checkpoint_selected->offer.token,local.admitted.token,p_->checkpoint_native.request_serial,local.sent_reliable+1};
        packet.ack=ack;
        if(!p_->checkpoint_motion_send(p_->remote,*grant,std::move(packet)))return false;
        ++local.sent_reliable;local.acknowledged=installed;local.ack_at=Clock::now();return true;
    }catch(...){return false;}
}
bool Endpoint::submit_checkpoint_native_motion(const native_guest_role::LocalSource& owner,const native_guest_motion::Wish& wish){
    namespace rm=remote_native_motion;namespace nm=native_guest_motion;
    try{
        const auto actual=checkpoint_native_motion_view(owner);const auto now=Clock::now();const auto* grant=p_->checkpoint_guest_grant();
        if(!actual||!grant||!nm::valid(wish))return false;
        auto& local=*p_->checkpoint_motion_guest;
        if(!local.acknowledged||now<local.ack_at||now-local.ack_at>=rm::source_ttl||
           local.sent_wish==UINT64_MAX||local.wish_ordinal==UINT32_MAX||
           (local.wish_ordinal&&(now<local.wish_at||now-local.wish_at<rm::wish_period)))return false;
        const auto& ack=local.acknowledged->grant;
        rm::Frame packet{rm::Op::wish,p_->checkpoint_selected->offer.token,local.admitted.token,p_->checkpoint_native.request_serial,local.sent_wish+1};
        packet.wish=nm::Frame{ack.scope,ack.sequence,ack.solved,local.wish_ordinal+1,wish};
        if(!p_->checkpoint_motion_send(p_->remote,*grant,std::move(packet)))return false;
        ++local.sent_wish;++local.wish_ordinal;local.wish_at=now;return true;
    }catch(...){return false;}
}

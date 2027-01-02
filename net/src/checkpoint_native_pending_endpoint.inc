bool Endpoint::prepare_checkpoint_native_link(const checkpoint_transfer::NativeRequest& request,const lifetime::Mark& writer,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        if(!consent||!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current()||!request.live()||
           !writer.same(p_->checkpoint_source->native)||!writer.same(request.source_)||
           !request.attachment_.same(p_->checkpoint_attachment->owner))return false;
        Impl::CheckpointPeer* target=nullptr;
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;
            if(!row.link.mark().same(request.link_))continue;
            const auto* grant=p_->checkpoint_host_grant(row);
            if(target||item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !row.selected||!grant||!observer_action::same(grant->binding(),request.member_)||
               !ct::same(*row.selected,request.selected_)||row.native.phase!=Impl::CheckpointNativePhase::requested||
               !row.native.current(Clock::now())||row.native.request_serial!=request.serial_||
               !row.native.pending||!row.native.pending->mark().same(request.pending_)||row.native.changed!=request.requested_)return false;
            target=&row;
        }
        if(!target)return false;
        // Repeated native owner frames retain the same exact pending offer.
        if(target->pending_link)return target->pending_link->writer.same(writer)&&p_->checkpoint_pending_link_open(*target,Clock::now());
        if(!p_->next||p_->next==UINT64_MAX||!agent_scan_verified())return false;
        const auto sky=environment();const auto journal=campaign_quest_baseline(request.offer().target,ground_generation());
        if(!sky||!journal)return false; // never fabricate an empty canonical host snapshot
        bootstrap::Snapshot snapshot;snapshot.sky=*sky;
        for(const auto& row:p_->agent_roster_host.rows)snapshot.agents.push_back(p_->campaign.agents().at(row.first));
        std::map<JournalKey,QuestState> tasks;
        for(const auto& row:journal->rows){
            if(!row.objective){
                if(tasks.size()>=max_campaign_quests)return false;
                QuestState q;q.revision=journal->revision;q.phase=row.phase;q.task=row.key.task;
                if(!tasks.emplace(row.key,std::move(q)).second)return false;
            }else{
                auto existing=tasks.find(row.key);
                if(existing==tasks.end()||row.objective!=existing->second.objectives.size()+1||row.objective>max_campaign_objectives)return false;
                existing->second.objectives.push_back(row.phase);
            }
        }
        for(auto& task:tasks){task.second.id=snapshot.quests.size()+1;snapshot.quests.push_back(std::move(task.second));}
        // Separate random live observation session, not the checkpoint
        // token or a gameplay player id. It is an actual host-authored view.
        const auto nonce=remote_member_auth::fresh_challenge();if(!nonce)return false;
        std::uint64_t session=0;for(unsigned i=0;i<8;++i)session|=std::uint64_t((*nonce)[i])<<(i*8);
        if(!session||session==request.offer().token.session)return false;
        bootstrap::Host stage(session);const auto& selected=request.offer();
        if(!stage.publish(selected.target,selected.base,snapshot,selected.campaign,bootstrap::Basis::live_after_save))return false;
        const auto now=Clock::now();const auto offered=stage.offer(p_->next,selected.target,Impl::millis(now));
        if(!offered||!remote_native_motion::matched_offer(selected,*offered)||!request.live()||
           !p_->checkpoint_source_current()||!writer.same(p_->checkpoint_source->native))return false;
        target->pending_link.emplace(Impl::CheckpointPendingLink{std::move(stage),*offered,writer,now});
        ++p_->next;return true;
    }catch(...){return false;}
}
observer_control::Links Endpoint::checkpoint_native_pending_links()const{
    observer_control::Links result{};
    try{
        if(!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current())return result;
        result.world=ground_generation();const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||!row.pending_link||
               !row.pending_link->confirmed||!row.pending_link->observed||!row.pending_link->host.emitted(row.pending_link->offer.token)||
               !p_->checkpoint_pending_link_open(row,now)||!p_->checkpoint_host_grant(row))continue;
            if(result.size>=bootstrap::max_managed_guests)return {};
            // Exact stable link remains in the Book across actual role
            // approval. Never allocate a Lease, body, permit or Session here.
            result.members[result.size++]={row.pending_link->offer,row.link.mark(),result.world};
        }
        std::sort(result.members.begin(),result.members.begin()+result.size,[](const auto& a,const auto& b){return a.offer.token.peer<b.offer.token.peer;});
        return result;
    }catch(...){return {};}
}
bool Endpoint::arm_checkpoint_native_pending_control(const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,
        const lifetime::Mark& writer,bool consent){
    try{
        if(!consent||!request.live()||!lease.alive()||!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current()||
           !writer.same(p_->checkpoint_source->native)||!writer.same(request.source_)||!request.attachment_.same(p_->checkpoint_attachment->owner)||
           !request.link_lifetime().same(lease.control_lifetime())||lease.body_lifetime().same(writer)||
           lease.body_lifetime().same(request.link_)||lease.body_lifetime().same(request.pending_)||
           lease.body_lifetime().same(request.attachment_)||lease.world()!=ground_generation())return false;
        Impl::CheckpointPendingLink* target=nullptr;
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;
            if(row.pending_link&&row.pending_link->armed&&row.pending_link->armed->body_lifetime().same(lease.body_lifetime())&&
               !row.link.mark().same(request.link_))return false;
            if(!row.link.mark().same(request.link_))continue;
            const auto* grant=p_->checkpoint_host_grant(row);
            if(target||item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||!row.selected||
               !grant||!observer_action::same(grant->binding(),request.member_)||!checkpoint_transfer::same(*row.selected,request.selected_)||
               row.native.phase!=Impl::CheckpointNativePhase::requested||row.native.request_serial!=request.serial_||
               !row.native.pending||!row.native.pending->mark().same(request.pending_)||
               !row.pending_link||!row.pending_link->observed||!row.pending_link->confirmed||
               !row.pending_link->host.emitted(row.pending_link->offer.token)||!row.pending_link->writer.same(writer)||
               !p_->checkpoint_pending_link_open(row,Clock::now())||!bootstrap::same(row.pending_link->offer,lease.offer()))return false;
            target=&*row.pending_link;
        }
        if(!target)return false;
        if(target->armed)return target->armed->same_lifetime(lease);
        for(const auto& local:p_->probes)if(local.second.control&&
           (local.second.control->lease.body_lifetime().same(lease.body_lifetime())||
            local.second.control->lease.control_lifetime().same(lease.control_lifetime())))return false;
        target->armed=lease;return true; // actual Book receipt only, not a role or input permit
    }catch(...){return false;}
}
std::optional<personal::Binding> Endpoint::checkpoint_native_member_binding(const observer_control::Lease& lease,
        const lifetime::Mark& writer)const noexcept{
    try{
        if(!lease.alive()||!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current()||
           !writer.same(p_->checkpoint_source->native)||lease.world()!=ground_generation())return {};
        std::optional<personal::Binding> member;
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(!row.pending_link||!row.pending_link->armed||!row.pending_link->armed->same_lifetime(lease))continue;
            const auto* grant=p_->checkpoint_host_grant(row);
            if(member||item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !grant||!row.pending_link->writer.same(writer)||!row.pending_link->confirmed||!row.pending_link->observed||
               !row.pending_link->host.emitted(row.pending_link->offer.token)||!p_->checkpoint_pending_link_open(row,Clock::now())||
               !lease.control_lifetime().same(row.link.mark())||!observer_action::matches(grant->binding(),lease.offer()))return {};
            member=grant->binding();
        }
        return member;
    }catch(...){return {};}
}
bool Endpoint::checkpoint_native_pending_control_current(const checkpoint_transfer::NativeRequest& request,
        const observer_control::Lease& lease,const lifetime::Mark& writer)const noexcept{
    try{
        if(!request.live()||!request.link_lifetime().same(lease.control_lifetime())||!request.source_.same(writer))return false;
        const auto member=checkpoint_native_member_binding(lease,writer);
        if(!member||!observer_action::same(*member,request.member_))return false;
        for(const auto& row:p_->checkpoint_peers)if(row.second.link.mark().same(request.link_))
            return row.second.native.phase==Impl::CheckpointNativePhase::requested&&row.second.native.request_serial==request.serial_&&
                row.second.native.pending&&row.second.native.pending->mark().same(request.pending_)&&row.second.selected&&
                checkpoint_transfer::same(*row.second.selected,request.selected_)&&row.second.pending_link&&
                row.second.pending_link->armed&&row.second.pending_link->armed->same_lifetime(lease);
        return false;
    }catch(...){return false;}
}
std::optional<bootstrap::Offer> Endpoint::checkpoint_native_live_offer()const{
    try{
        if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(Clock::now())||
           !p_->checkpoint_guest_link||!p_->checkpoint_guest_link->observer.complete()||!p_->checkpoint_guest_link->confirmed||
           !p_->checkpoint_selected||!p_->checkpoint_guest_grant()||
           !remote_native_motion::matched_offer(p_->checkpoint_selected->offer,p_->checkpoint_guest_link->offer))return {};
        return p_->checkpoint_guest_link->offer;
    }catch(...){return {};}
}
bool Endpoint::publish_checkpoint_native_pending_feedback(const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,
        const lifetime::Mark& writer,const companion_input::BodyPose& body,std::int16_t pitch){
    namespace ct=checkpoint_transfer;namespace rm=remote_native_motion;
    try{
        if(!companion_input::valid(body)||pitch<-8900||pitch>8900||
           !checkpoint_native_pending_control_current(request,lease,writer))return false;
        const auto now=Clock::now();
        for(auto& row:p_->checkpoint_peers){
            auto& peer=row.second;
            if(!peer.pending_link||!peer.pending_link->armed||!peer.pending_link->armed->same_lifetime(lease))continue;
            auto& pending=*peer.pending_link;const auto* grant=p_->checkpoint_host_grant(peer);
            if(!grant||!p_->checkpoint_pending_link_open(peer,now)||!request.live()||
               !pending.writer.same(writer)||pending.sequence==UINT32_MAX)return false;
            if(peer.context_hold.held())return true; // no stale stationary ACK or queued stream during frontend setup
            if(pending.sequence&&now-pending.feedback_at<rm::feedback_period)return true; // no ACK implied
            const ct::PendingFeedback sample{pending.offer.token,request.request_serial(),pending.sequence+1,body,pitch};
            bool sent=false;
            if(!p_->checkpoint_signed_send(row.first,peer,*grant,ct::Op::native_pending_feedback,ct::pending_feedback_bytes(sample),sent)||!sent)return false;
            pending.sequence=sample.sequence;pending.feedback_at=now;
            pending.feedback[sample.sequence%pending.feedback.size()]=Impl::CheckpointPendingLink::Issued{sample,now};
            // The listener was already serviced this frame: do not hold the
            // sample back until the next, possibly slow, owner frame.
            enet_host_flush(p_->checkpoint_listener);
            return true;
        }
        return false;
    }catch(...){return false;}
}
bool Endpoint::checkpoint_native_pending_feedback_current(const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,
        const lifetime::Mark& writer,const companion_input::BodyPose& body,std::int16_t pitch)const noexcept{
    namespace rm=remote_native_motion;
    try{
        if(!companion_input::valid(body)||pitch<-8900||pitch>8900||
           !checkpoint_native_pending_control_current(request,lease,writer))return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(!row.pending_link||!row.pending_link->armed||!row.pending_link->armed->same_lifetime(lease))continue;
            const auto& pending=*row.pending_link;
            if(row.context_hold.held()||row.context_hold.phase==Impl::CheckpointContextPhase::awaiting_feedback||
               !p_->checkpoint_pending_link_open(row,now)||!pending.acknowledged||
               !pending.writer.same(writer)||now<pending.ack_at||now-pending.ack_at>=rm::pending_ack_ttl||
               now<pending.acknowledged->at||now-pending.acknowledged->at>=rm::pending_ack_ttl)return false;
            const auto& actual=pending.acknowledged->frame;
            return actual.live==pending.offer.token&&actual.request==request.request_serial()&&
                actual.body==body&&actual.pitch==pitch;
        }
        return false;
    }catch(...){return false;}
}
Endpoint::PendingAckStatus Endpoint::checkpoint_native_pending_ack_status(const observer_control::Lease& lease)const noexcept{
    PendingAckStatus out{};
    try{
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(!row.pending_link||!row.pending_link->armed||!row.pending_link->armed->same_lifetime(lease))continue;
            const auto& pending=*row.pending_link;
            out={pending.sequence,pending.seen_ack,pending.acknowledged?pending.acknowledged->frame.sequence:0,pending.answer_ms};
            break;
        }
    }catch(...){}
    return out;
}
std::optional<checkpoint_transfer::PendingFeedback> Endpoint::checkpoint_native_pending_feedback_view()const{
    try{
        const auto live=checkpoint_native_live_offer();const auto now=Clock::now();
        if(!live||p_->checkpoint_context_hold.held()||(p_->checkpoint_context_hold.serial&&!p_->checkpoint_context_hold.feedback_seen)||
           p_->checkpoint_native.phase!=Impl::CheckpointNativePhase::requested||
           !p_->checkpoint_guest_link||!p_->checkpoint_guest_link->feedback||
           now<p_->checkpoint_guest_link->feedback_at||now-p_->checkpoint_guest_link->feedback_at>=remote_native_motion::source_ttl)return {};
        return p_->checkpoint_guest_link->feedback;
    }catch(...){return {};}
}

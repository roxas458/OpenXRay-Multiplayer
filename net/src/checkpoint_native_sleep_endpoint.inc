std::optional<std::uint64_t> Endpoint::request_checkpoint_native_sleep(const std::vector<observer_control::Lease>& expected,std::uint8_t hours){
    namespace ns=native_party_sleep;
    try{
        const auto now=Clock::now();p_->checkpoint_sleep_refresh(now);
        if(!ns::valid_hours(hours)||p_->checkpoint_sleep_active()||checkpoint_native_load_vote_active()||
           p_->checkpoint_sleep_last_ticket==UINT64_MAX||!p_->checkpoint_load_vote_controls_clear(now))return {};
        auto cohort=p_->checkpoint_load_vote_cohort(now);
        if(!cohort||expected.size()!=cohort->size())return {};
        for(const auto& row:*cohort)if(std::count_if(expected.begin(),expected.end(),[&](const auto& lease){return lease.same_lifetime(row.lease);})!=1)return {};
        Impl::CheckpointHostSleep sleep{};sleep.ticket=p_->checkpoint_sleep_last_ticket+1;sleep.hours=hours;
        sleep.members=std::move(*cohort);sleep.attachment=p_->checkpoint_attachment->owner;sleep.source=p_->checkpoint_source->native;
        sleep.base=p_->checkpoint_source->base;sleep.campaign=p_->checkpoint_source->campaign;sleep.world=p_->ground_generation;
        if(!p_->checkpoint_sleep_roster_current(sleep,now))return {};
        for(std::size_t n=0;n<sleep.members.size();++n)if(!sleep.ballots[n].request(sleep.ticket,hours,now))return {};
        p_->checkpoint_sleep_last_ticket=sleep.ticket;p_->checkpoint_sleep=std::move(sleep);
        for(auto& row:p_->checkpoint_peers)if(row.second.control.lane)row.second.control.lane->motion.suspend_through(row.second.control.lane->feedback_sequence);
        return p_->checkpoint_sleep_last_ticket;
    }catch(...){return {};}
}
std::optional<native_party_sleep::Vote> Endpoint::checkpoint_native_sleep_vote(const observer_control::Lease& lease,std::uint64_t ticket)const noexcept{
    try{
        const auto now=Clock::now();p_->checkpoint_sleep_refresh(now);const auto& sleep=p_->checkpoint_sleep;
        if(!sleep||sleep->ticket!=ticket)return {};
        for(std::size_t n=0;n<sleep->members.size();++n)if(sleep->members[n].lease.same_lifetime(lease)){
            auto vote=sleep->ballots[n].current(now);
            // Host-only readiness view: an already accepted exact choice
            // remains stored, but cannot open the next native UI boundary
            // until every original member has a fresh role proof again.
            if(vote==native_party_sleep::Vote::consented&&!p_->checkpoint_sleep_roster_current(*sleep,now))
                vote=native_party_sleep::Vote::pending;
            return vote;
        }
    }catch(...){}
    return {};
}
bool Endpoint::cancel_checkpoint_native_sleep(std::uint64_t ticket)noexcept{
    return p_->checkpoint_sleep_cancel(ticket);
}
bool Endpoint::begin_checkpoint_native_sleep(const std::vector<observer_control::Lease>& expected,std::uint64_t ticket){
    namespace ns=native_party_sleep;
    try{
        const auto now=Clock::now();p_->checkpoint_sleep_refresh(now);auto& sleep=p_->checkpoint_sleep;
        if(!sleep||sleep->ticket!=ticket||expected.size()!=sleep->members.size()||
           !p_->checkpoint_sleep_roster_current(*sleep,now)||!p_->checkpoint_load_vote_controls_clear(now))return false;
        std::vector<ns::Ballot*> votes;
        for(std::size_t n=0;n<sleep->members.size();++n){
            if(std::count_if(expected.begin(),expected.end(),[&](const auto& lease){return lease.same_lifetime(sleep->members[n].lease);})!=1)return false;
            votes.push_back(&sleep->ballots[n]);
        }
        // Every independent actual signed yes must already be published to
        // its original recipient before the native owner consumes quorum.
        for(const auto& row:p_->checkpoint_peers){const auto member=p_->checkpoint_sleep_member(row.second,*sleep);
            if(!member||!row.second.control.sleep.last||!(*row.second.control.sleep.last==sleep->ballots[*member].state())||
               sleep->ballots[*member].current(now)!=ns::Vote::consented)return false;}
        return ns::transition_party(votes,[&](ns::Ballot& ballot){return ballot.begin(ticket,now);});
    }catch(...){return false;}
}
bool Endpoint::finish_checkpoint_native_sleep(const std::vector<observer_control::Lease>& expected,std::uint64_t ticket){
    namespace ns=native_party_sleep;
    try{
        const auto now=Clock::now();p_->checkpoint_sleep_refresh(now);auto& sleep=p_->checkpoint_sleep;
        if(!sleep||sleep->ticket!=ticket||expected.size()!=sleep->members.size()||!p_->checkpoint_sleep_roster_current(*sleep,now))return false;
        std::vector<ns::Ballot*> votes;
        for(std::size_t n=0;n<sleep->members.size();++n){
            if(std::count_if(expected.begin(),expected.end(),[&](const auto& lease){return lease.same_lifetime(sleep->members[n].lease);})!=1||
               sleep->ballots[n].state().vote!=ns::Vote::executing)return false;
            votes.push_back(&sleep->ballots[n]);
        }
        return ns::transition_party(votes,[&](ns::Ballot& ballot){return ballot.finish(ticket,true);});
    }catch(...){return false;}
}
std::optional<native_party_sleep::State> Endpoint::checkpoint_native_sleep_view(const native_guest_role::LocalSource& owner)const{
    namespace rs=remote_native_sleep;namespace ns=native_party_sleep;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();const auto ack=p_->checkpoint_dialogue_guest_ack(now,false);
        if(!receipt||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime()))return {};
        const auto& vote=p_->checkpoint_motion_guest->sleep;
        if(!vote.last||!rs::follows_ack(vote.last->ack,*ack)||now<vote.received_at||now-vote.received_at>=std::chrono::milliseconds(bootstrap::observed_grace_ms))return {};
        auto state=vote.last->state;
        if((state.vote==ns::Vote::pending||state.vote==ns::Vote::consented)&&(now<vote.first||now-vote.first>=ns::vote_ttl))state.vote=ns::Vote::cancelled;
        return state;
    }catch(...){return {};}
}
bool Endpoint::answer_checkpoint_native_sleep(const native_guest_role::LocalSource& owner,std::uint64_t ticket,bool consent){
    namespace rs=remote_native_sleep;namespace ns=native_party_sleep;
    try{
        const auto current=checkpoint_native_sleep_view(owner);const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!current||!receipt||!ack||!grant||!p_->remote||current->ticket!=ticket||current->vote!=ns::Vote::pending)return false;
        auto& local=*p_->checkpoint_motion_guest;auto& state=local.sleep;
        if(state.submitted!=ns::Vote::pending||state.sent==UINT64_MAX)return false;
        auto answer=*current;answer.vote=consent?ns::Vote::consented:ns::Vote::declined;
        rs::Frame packet{rs::Op::answer,receipt->offer().token,local.admitted.token,receipt->request_serial(),state.sent+1,*ack,answer};
        bool sent=false;if(!p_->checkpoint_sleep_send(p_->remote,*grant,std::move(packet),sent)||!sent)return false;
        ++state.sent;state.submitted=answer.vote;return true;
    }catch(...){return false;}
}

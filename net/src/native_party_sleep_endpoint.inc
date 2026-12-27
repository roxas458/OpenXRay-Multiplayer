std::optional<std::uint64_t> Endpoint::request_native_party_sleep(const observer_control::Lease& lease,std::uint8_t hours){
    return request_native_party_sleep(std::vector<observer_control::Lease>{lease},hours);
}
std::optional<std::uint64_t> Endpoint::request_native_party_sleep(const std::vector<observer_control::Lease>& leases,std::uint8_t hours){
    namespace ns=native_party_sleep;
    const auto party=native_guest_party_members();
    if(!ns::valid_hours(hours)||!party||party->size()!=leases.size()||p_->native_party_sleep_ticket==UINT64_MAX)return {};
    std::vector<observer_control::Lease> roster;roster.reserve(party->size());
    std::vector<ns::Ballot*> owners;owners.reserve(party->size());
    const auto now=Clock::now();
    for(const auto& member:*party){
        if(std::count_if(leases.begin(),leases.end(),[&](const auto& lease){return member.lease.same_lifetime(lease);})!=1)return {};
        for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(member.lease)){
            const auto ack=p_->sleep_host_ack(row.first,row.second,now);auto& stage=row.second.control->native_guest.sleep;
            if(!ack||!stage.request||!ns::follows(*stage.request,*ack)||!p_->sleep_mutation_clear(row.second)||stage.sequence==UINT32_MAX)return {};
            if(stage.ballot.blocked())p_->sleep_motion_fence(row.second);
            stage.ballot.expire(now,true);
            // Every owner's previous terminal result must be queued before
            // a new shared ticket can replace it.
            if(ns::terminal(stage.ballot.state().vote)&&(!stage.sent||!(*stage.sent==stage.ballot.state())))return {};
            roster.push_back(member.lease);owners.push_back(&stage.ballot);
        }
    }
    if(owners.size()!=party->size())return {};
    const auto ticket=p_->native_party_sleep_ticket+1;
    if(!ns::transition_party(owners,[&](auto& ballot){return ballot.request(ticket,hours,now);}))return {};
    p_->native_party_sleep_members.swap(roster);p_->native_party_sleep_ticket=ticket;
    for(auto& row:p_->probes)p_->sleep_motion_fence(row.second);
    return ticket;
}
std::optional<native_party_sleep::Vote> Endpoint::native_party_sleep_vote(const observer_control::Lease& lease,std::uint64_t ticket)const{
    if(!lease.alive()||!ticket)return {};
    const auto now=Clock::now();
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto& stage=row.second.control->native_guest.sleep;
        if(stage.ballot.state().ticket!=ticket||!p_->sleep_roster_current(now)||!p_->host_role_live(row.first,row.second,now))return {};
        return stage.ballot.current(now);
    }return {};
}
bool Endpoint::begin_native_party_sleep(const observer_control::Lease& lease,std::uint64_t ticket){
    return begin_native_party_sleep(std::vector<observer_control::Lease>{lease},ticket);
}
bool Endpoint::begin_native_party_sleep(const std::vector<observer_control::Lease>& leases,std::uint64_t ticket){
    namespace ns=native_party_sleep;
    const auto now=Clock::now();const auto party=native_guest_party_members();
    if(!ticket||ticket!=p_->native_party_sleep_ticket||!party||party->size()!=leases.size()||!p_->sleep_roster_current(now))return false;
    std::vector<ns::Ballot*> owners;owners.reserve(party->size());
    for(const auto& member:*party){
        if(std::count_if(leases.begin(),leases.end(),[&](const auto& lease){return member.lease.same_lifetime(lease);})!=1)return false;
        for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(member.lease)){
            const auto ack=p_->sleep_host_ack(row.first,row.second,now);auto& stage=row.second.control->native_guest.sleep;
            if(!ack||!stage.request||!ns::follows(*stage.request,*ack)||!p_->sleep_mutation_clear(row.second))return false;
            if(stage.ballot.blocked())p_->sleep_motion_fence(row.second);
            owners.push_back(&stage.ballot);
        }
    }
    return owners.size()==party->size()&&ns::transition_party(owners,[&](auto& ballot){return ballot.begin(ticket,now);});
}
bool Endpoint::finish_native_party_sleep(const std::vector<observer_control::Lease>& leases,std::uint64_t ticket){
    namespace ns=native_party_sleep;
    const auto now=Clock::now();const auto party=native_guest_party_members();
    if(!ticket||ticket!=p_->native_party_sleep_ticket||!party||party->size()!=leases.size()||!p_->sleep_roster_current(now))return false;
    std::vector<ns::Ballot*> owners;owners.reserve(party->size());
    for(const auto& member:*party){
        if(std::count_if(leases.begin(),leases.end(),[&](const auto& lease){return member.lease.same_lifetime(lease);})!=1)return false;
        for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(member.lease))
            owners.push_back(&row.second.control->native_guest.sleep.ballot);
    }
    if(owners.size()!=party->size()||!ns::transition_party(owners,[&](auto& ballot){return ballot.finish(ticket,true);}))return false;
    for(auto& row:p_->probes)p_->sleep_motion_fence(row.second);
    return true;
}
bool Endpoint::finish_native_party_sleep(const observer_control::Lease& lease,std::uint64_t ticket,bool committed){
    if(committed)return finish_native_party_sleep(std::vector<observer_control::Lease>{lease},ticket);
    if(!ticket||!lease.alive())return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        // Negative-only cleanup targets this old lease/ticket even during
        // a roster or current ACK gap; never commit a subset of a party.
        if(!row.second.control->native_guest.sleep.ballot.finish(ticket,false))return false;
        p_->sleep_motion_fence(row.second);return true;
    }
    return false;
}
bool Endpoint::native_party_sleep_blocked(const observer_control::Lease& lease)const{
    if(!lease.alive())return false;
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease))return p_->sleep_blocks_host(row.second);
    return false;
}
bool Endpoint::subscribe_native_party_sleep(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace ns=native_party_sleep;
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto now=Clock::now();
    const auto ack=p_->dialogue_guest_ack(now);
    if(!role||!ack||!p_->remote||!native_guest_dialogue::same_ack(*role,*ack))return false;
    auto& request=p_->native_party_sleep_request;
    if(request&&!ns::follows(*request,*ack))return false;
    if(p_->native_party_sleep_mirror.confirmed()||p_->native_party_sleep_attempts>=4||
       (request&&now-p_->native_party_sleep_requested_at<std::chrono::milliseconds(700)))return true;
    const auto bytes=ns::wire::encode({*ack,ns::Op::subscribe,0,{}});
    if(bytes.empty()||!probe_control_room(p_->remote)||!send_bytes(p_->remote,bytes))return false;
    if(!request)request=*ack;
    ++p_->native_party_sleep_attempts;p_->native_party_sleep_requested_at=now;return true;
}
std::optional<native_party_sleep::State> Endpoint::native_party_sleep_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    const auto role=native_guest_role_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(Clock::now());
    if(!role||!ack||!p_->native_party_sleep_request||!native_guest_dialogue::same_ack(*role,*ack))return {};
    return p_->native_party_sleep_mirror.view(*ack);
}
bool Endpoint::native_party_sleep_answered()const{return p_->native_party_sleep_mirror.answered();}
bool Endpoint::answer_native_party_sleep(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,
    const native_guest_role::LocalSource& owner,std::uint64_t ticket,bool yes){
    namespace ns=native_party_sleep;
    const auto view=native_party_sleep_view(verified,local,grant,owner);const auto ack=p_->dialogue_guest_ack(Clock::now());
    if(!view||!ack||!p_->remote||view->ticket!=ticket||view->vote!=ns::Vote::pending||p_->native_party_sleep_mirror.answered()||
       !probe_control_room(p_->remote,ns::wire::size))return false;
    auto answer=*view;answer.vote=yes?ns::Vote::consented:ns::Vote::declined;
    const auto bytes=ns::wire::encode({*ack,ns::Op::answer,0,answer});
    if(bytes.empty()||!send_bytes(p_->remote,bytes))return false;
    return p_->native_party_sleep_mirror.mark_answer(ticket);
}

std::optional<std::uint64_t> Endpoint::request_native_party_sleep(const observer_control::Lease& lease,std::uint8_t hours){
    namespace ns=native_party_sleep;
    if(!ns::valid_hours(hours)||!native_guest_only_party_member(lease)||p_->native_party_sleep_ticket==UINT64_MAX)return {};
    const auto now=Clock::now();
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto ack=p_->sleep_host_ack(row.first,row.second,now);auto& stage=row.second.control->native_guest.sleep;
        if(!ack||!stage.request||!ns::follows(*stage.request,*ack)||!p_->sleep_mutation_clear(row.second)||stage.sequence==UINT32_MAX)return {};
        if(stage.ballot.blocked())p_->sleep_motion_fence(row.second);
        stage.ballot.expire(now,true);
        // Keep the terminal result until the original exact recipient has
        // been queued its historical receipt. No new ticket erases it.
        if(ns::terminal(stage.ballot.state().vote)&&(!stage.sent||!(*stage.sent==stage.ballot.state())))return {};
        const auto ticket=p_->native_party_sleep_ticket+1;
        if(!stage.ballot.request(ticket,hours,now))return {};
        p_->sleep_motion_fence(row.second);
        p_->native_party_sleep_ticket=ticket;return ticket;
    }
    return {};
}
std::optional<native_party_sleep::Vote> Endpoint::native_party_sleep_vote(const observer_control::Lease& lease,std::uint64_t ticket)const{
    if(!lease.alive()||!ticket)return {};
    const auto now=Clock::now();
    for(const auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto& stage=row.second.control->native_guest.sleep;
        if(stage.ballot.state().ticket!=ticket||!p_->sleep_only_socket(row.first)||!p_->host_role_live(row.first,row.second,now))return {};
        return stage.ballot.current(now);
    }return {};
}
bool Endpoint::begin_native_party_sleep(const observer_control::Lease& lease,std::uint64_t ticket){
    if(!ticket||!native_guest_only_party_member(lease))return false;
    const auto now=Clock::now();
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto ack=p_->sleep_host_ack(row.first,row.second,now);auto& stage=row.second.control->native_guest.sleep;
        if(!ack||!stage.request||!native_party_sleep::follows(*stage.request,*ack)||!p_->sleep_mutation_clear(row.second))return false;
        if(stage.ballot.blocked())p_->sleep_motion_fence(row.second);
        return stage.ballot.begin(ticket,now);
    }return false;
}
bool Endpoint::finish_native_party_sleep(const observer_control::Lease& lease,std::uint64_t ticket,bool committed){
    if(!ticket||!lease.alive())return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        if(!row.second.control->native_guest.sleep.ballot.finish(ticket,committed))return false;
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

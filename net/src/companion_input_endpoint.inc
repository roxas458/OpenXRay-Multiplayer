// OC-v1 is an explicitly selected loopback extension. Registered native actors
// and private resident bodies are distinct domains and never share control.
bool Endpoint::control_alive(const companion::Evidence& actor)const{
    // Independent, fresh native owner-thread inspection. The host implementation
    // permanently withdraws evidence on observed story OR companion CSE death.
    return actor.authority_.endpoint==this&&actor.authority_.world==ground_generation()&&
           !actor.instance_.expired()&&actor.valid_&&actor.valid_(actor);
}
bool Endpoint::enable_control_host(std::uint64_t unique_session){
    if(!unique_session||!p_->server||!p_->local_control_address||p_->dropin||!ground_generation()||
       p_->travel_frozen||p_->control_session)return false;
    p_->control_session=unique_session;return true;
}
bool Endpoint::request_control(){
    if(p_->server||!p_->local_control_address||p_->dropin||!ground_generation()||p_->control_guest)return false;
    if(!send_bytes(p_->remote,companion_input::wire::encode({companion_input::Op::hello})))return false;
    p_->control_guest=true;return true;
}
bool Endpoint::arm_control(const companion::Lease& lease,const companion::Evidence& actor,const personal::Binding& who){
    if(!p_->control_session||!companion_matches(lease,lease.peer_,actor,who)||!control_alive(actor))return false;
    const auto it=p_->member_by_id(lease.peer_);if(it==p_->members.end())return false;
    auto& m=it->second;
    if(!p_->control_loopback(it->first))return false;
    if(!m.control_wanted||m.input||m.resident_input||m.previous_resident||p_->control_serial==UINT64_MAX||
       (m.previous_input&&m.previous_input->same_lifetime(lease)))return false;
    const companion_input::Key key{p_->control_session,++p_->control_serial,ground_generation()};
    m.input.emplace(Impl::BoundInput{lease,actor,who,companion_input::Slot(key)});
    m.previous_input=lease;return true;
}
bool Endpoint::has_control()const{
    return !p_->server&&!p_->dropin&&p_->control_guest&&p_->guest_permit&&ground_generation()&&
        p_->guest_permit->key.epoch==ground_generation()&&Clock::now()-p_->permit_at<std::chrono::milliseconds(companion_input::window_ms);
}
bool Endpoint::submit_control(const companion_input::Move& m){
    const auto now=Clock::now();
    if(!has_control()||!companion_input::valid(m)||p_->input_seq==UINT32_MAX||
       (p_->input_seq&&now-p_->guest_move_at<std::chrono::milliseconds(20))||
       enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    if(!send_bytes(p_->remote,companion_input::wire::encode({companion_input::Op::move,*p_->guest_permit,p_->input_seq+1,m}),2))return false;
    ++p_->input_seq;p_->guest_move_at=now;return true;
}
bool Endpoint::submit_use(){
    const auto now=Clock::now();
    if(!has_control()||p_->use_seq==UINT32_MAX||(p_->use_seq&&now-p_->guest_use_at<std::chrono::milliseconds(200))||
       enet_list_size(&p_->remote->outgoingCommands)>=24||p_->remote->reliableDataInTransit>=12288)return false;
    if(!send_bytes(p_->remote,companion_input::wire::encode({companion_input::Op::use,*p_->guest_permit,p_->use_seq+1,{}})))return false;
    ++p_->use_seq;p_->guest_use_at=now;return true;
}
std::optional<companion_input::Intent> Endpoint::read_control(const companion::Lease& lease,const companion::Evidence& actor,const personal::Binding& who){
    if(!p_->control_session)return {};
    auto it=p_->member_by_id(lease.peer_);if(it==p_->members.end()||!it->second.input)return {};
    auto& m=it->second;
    if(!p_->validate_input(*this,m)){p_->retire_input(it->first,m);return {};}
    if(!m.input->lease.same_lifetime(lease)||!companion_matches(lease,m.id,actor,who)||!control_alive(actor))return {};
    return m.input->input.take(Impl::millis(Clock::now()));
}
bool Endpoint::retire_control(const companion::Lease& lease){
    if(!p_->control_session)return false;
    auto it=p_->member_by_id(lease.peer_);if(it==p_->members.end()||!it->second.input||!it->second.input->lease.same_lifetime(lease))return false;
    p_->retire_input(it->first,it->second);return true;
}

bool Endpoint::arm_resident_control(const resident::ControlLease& lease){
    if(!p_->server||!p_->control_session||!lease.alive()||lease.world()!=ground_generation()||p_->travel_frozen)return false;
    auto it=p_->member_by_id(lease.peer());if(it==p_->members.end())return false;
    auto& m=it->second;
    if(!m.ready||!m.control_wanted||m.input||m.previous_input||!p_->control_loopback(it->first)||
       it->first->state!=ENET_PEER_STATE_CONNECTED||!lease.link_.socket.same(m.resident_socket.mark()))return false;
    if(m.resident_input)return resident_control_active(lease);
    // A withdrawn but still-live body cannot be armed again, nor can a
    // second Book claim the same connection while the previous body lives.
    if((m.previous_resident&&m.previous_resident->alive())||p_->control_serial==UINT64_MAX)return false;
    const companion_input::Key key{p_->control_session,++p_->control_serial,ground_generation()};
    m.resident_input.emplace(Impl::BoundResidentInput{lease,companion_input::Slot(key)});
    m.previous_resident=lease;return true;
}
bool Endpoint::resident_control_active(const resident::ControlLease& lease)const{
    if(!p_->server||!lease.alive())return false;
    auto it=p_->member_by_id(lease.peer());if(it==p_->members.end())return false;
    const auto& m=it->second;
    return m.resident_input&&m.resident_input->lease.same_lifetime(lease)&&p_->validate_resident_input(*this,it->first,m);
}
std::optional<companion_input::Move> Endpoint::read_resident_control(const resident::ControlLease& lease){
    if(!resident_control_active(lease))return {};
    auto it=p_->member_by_id(lease.peer());
    const auto i=it->second.resident_input->input.take(Impl::millis(Clock::now()));
    return i?i->move:std::nullopt;
}
bool Endpoint::retire_resident_control(const resident::ControlLease& lease){
    if(!p_->server)return false;
    auto it=p_->member_by_id(lease.peer());if(it==p_->members.end())return false;
    auto& m=it->second;
    if(!m.resident_input||!m.resident_input->lease.same_lifetime(lease))return false;
    p_->retire_input(it->first,m);return true;
}
bool Endpoint::publish_resident_feedback(const resident::ControlLease& lease,const companion_input::BodyPose& body){
    if(!companion_input::valid(body)||!resident_control_active(lease))return false;
    auto it=p_->member_by_id(lease.peer());auto& r=*it->second.resident_input;
    const auto now=Clock::now();
    if(r.feedback_seq==UINT32_MAX||(r.feedback_seq&&now-r.feedback_at<std::chrono::milliseconds(50))||
       enet_list_size(&it->first->outgoingCommands)>=24)return false;
    const auto permit=r.input.current(Impl::millis(now));if(!permit)return false;
    if(!send_bytes(it->first,companion_input::wire::encode({companion_input::Op::feedback,*permit,r.feedback_seq+1,{},body}),2))return false;
    ++r.feedback_seq;r.feedback_at=now;return true;
}
std::optional<companion_input::BodyPose> Endpoint::resident_control_view()const{
    if(!has_control()||!p_->guest_feedback||!p_->guest_permit||
       !(p_->guest_feedback->permit.key==p_->guest_permit->key)||
       Clock::now()-p_->guest_feedback_at>=std::chrono::milliseconds(companion_input::hold_ms))return {};
    return p_->guest_feedback->body;
}

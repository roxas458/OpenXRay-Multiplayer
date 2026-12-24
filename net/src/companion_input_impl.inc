bool local_control_address=false,control_guest=false;
std::uint64_t control_session=0,control_serial=0;
std::optional<companion_input::Permit> guest_permit;
std::uint64_t guest_serial=0,guest_session=0;
std::optional<companion_input::Packet> guest_feedback;
Clock::time_point guest_feedback_at{};
std::uint32_t guest_feedback_seq=0;
Clock::time_point permit_at{},guest_move_at{},guest_use_at{};
std::uint32_t input_seq=0,use_seq=0;
bool control_loopback(ENetPeer* peer) const{
    const auto loop=ENET_HOST_TO_NET_32(0x7f000001u);
    return host&&peer&&peer->address.host==loop&&(!server||host->address.host==loop);
}
bool validate_input(Endpoint& owner,Member& m) const{
    return m.input&&control_session&&m.control_wanted&&!dropin&&m.input->input.key().epoch==owner.ground_generation()&&
        owner.companion_matches(m.input->lease,m.id,m.input->actor,m.input->member)&&owner.control_alive(m.input->actor);
}
bool validate_resident_input(const Endpoint& owner,ENetPeer* peer,const Member& m) const{
    const auto world=owner.ground_generation();
    if(!m.resident_input||!control_session||!m.ready||!m.control_wanted||dropin||travel_frozen||!world||
       !control_loopback(peer)||peer->state!=ENET_PEER_STATE_CONNECTED)return false;
    const auto& r=*m.resident_input;
    const auto& lease=r.lease;
    return lease.alive()&&lease.peer()==m.id&&lease.world()==world&&r.input.key().epoch==world&&
        lease.link_.socket.same(m.resident_socket.mark());
}
void retire_input(ENetPeer* peer,Member& m){
    auto retire=[&](auto& bound){
        if(!bound)return;
        const auto k=bound->input.key();bound->input.stop();bound.reset();
        (void)send_bytes(peer,companion_input::wire::encode({companion_input::Op::stop,{k,1}}));
    };
    retire(m.input);retire(m.resident_input);
}
void service_input(Endpoint& owner,const ENetEvent& e,const ENetPacket& packet){
    using namespace companion_input;
    if(dropin||!local_control_address||!control_loopback(e.peer)||(!server&&!control_guest))return;
    const auto decoded=wire::decode(packet.data,packet.dataLength);if(!decoded)return;
    const auto& f=*decoded;
    if(e.channelID!=((f.op==Op::move||f.op==Op::feedback)?2u:0u))return;
    if(server){
        const auto it=members.find(e.peer);
        if(it==members.end()||!it->second.ready||e.peer->state!=ENET_PEER_STATE_CONNECTED)return;
        auto& m=it->second;
        // Keep only the opt-in bit for this actual ready connection. A
        // faster guest may ask before the owner has created a body. This
        // does not issue a permit or enable any host control path.
        if(f.op==Op::hello){if(ground_open()&&!travel_frozen)m.control_wanted=true;return;}
        if(!control_session)return;
        if(m.resident_input){
            // Detached native bodies accept axes only. Never a use action,
            // guest feedback/position, or control for a different incarnation.
            if(f.op!=Op::move||!(f.permit.key==m.resident_input->input.key()))return;
            const Input sample{f.permit,f.seq,f.axes};const auto ms=millis(Clock::now());
            if(!m.resident_input->input.screen(sample,ms,false))return;
            if(!validate_resident_input(owner,e.peer,m)){retire_input(e.peer,m);return;}
            (void)m.resident_input->input.move(sample,ms);return;
        }
        if(!m.input||(f.op!=Op::move&&f.op!=Op::use)||!(f.permit.key==m.input->input.key()))return;
        const Input sample{f.permit,f.seq,f.axes};const auto ms=millis(Clock::now());
        // Reject stale/window/sequence/rate mismatches before expensive native
        // inspection. No accepted intent is stored without the full lease check.
        if(!m.input->input.screen(sample,ms,f.op==Op::use))return;
        if(!validate_input(owner,m)){retire_input(e.peer,m);return;}
        if(f.op==Op::move)(void)m.input->input.move(sample,ms);else (void)m.input->input.use(sample,ms);
        return;
    }
    if(!control_guest||e.peer!=remote||!sent_ready)return;
    if(f.op==Op::stop){
        if(guest_permit&&guest_permit->key==f.permit.key){guest_permit.reset();guest_feedback.reset();}
        return;
    }
    if(f.op==Op::feedback){
        if(owner.has_control()&&guest_permit&&f.permit==*guest_permit&&f.seq>guest_feedback_seq){
            guest_feedback=f;guest_feedback_seq=f.seq;guest_feedback_at=Clock::now();
        }
        return;
    }
    if(f.op!=Op::permit||!owner.ground_generation()||f.permit.key.epoch!=owner.ground_generation()||
       (guest_session&&f.permit.key.session!=guest_session)||f.permit.key.serial<guest_serial)return;
    if(f.permit.key.serial==guest_serial&&(!guest_permit||f.permit.window<=guest_permit->window))return;
    if(f.permit.key.serial>guest_serial){input_seq=use_seq=guest_feedback_seq=0;guest_feedback.reset();guest_move_at=guest_use_at={};guest_serial=f.permit.key.serial;}
    guest_session=f.permit.key.session;guest_permit=f.permit;permit_at=Clock::now();
}
void flush_input(Endpoint& owner,ENetPeer* peer,Member& m,Clock::time_point now){
    using namespace companion_input;
    if(!m.input&&!m.resident_input)return;
    if(m.input?!validate_input(owner,m):!validate_resident_input(owner,peer,m)){retire_input(peer,m);return;}
    if(peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=24)return;
    auto& slot=m.input?m.input->input:m.resident_input->input;
    auto permit=slot.issue(millis(now));
    if(permit&&!send_bytes(peer,wire::encode({Op::permit,*permit})))retire_input(peer,m);
}

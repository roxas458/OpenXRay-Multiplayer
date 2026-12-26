// Sleep is an independent ordered vote lane, NOT a global world barrier.
// Keep real role/clock observations and ACKs alive throughout the vote.
bool sleep_only_socket(ENetPeer* peer)const{
    if(!host||!members.empty()||probes.size()!=1)return false;
    bool found=false;
    for(std::size_t n=0;n<host->peerCount;++n){
        const auto* p=&host->peers[n];
        if(p==peer){if(p->state!=ENET_PEER_STATE_CONNECTED)return false;found=true;}
        else if(p->state!=ENET_PEER_STATE_DISCONNECTED)return false;
    }
    return found;
}
// Reserve only the already-admitted, exact sole live native owner during
// its existing host ticket. New ordinary joins must wait until the ticket
// finishes/cancels, rather than invalidate the original native clock/wake
// postconditions. This is not a relaxation of sleep_only_socket, admission
// authority for the old owner, or a new barrier on the general game world.
ENetPeer* sleep_admission_owner(Clock::time_point now)const{
    namespace ns=native_party_sleep;
    if(!server||!host||probes.size()!=1||!members.empty())return nullptr;
    const auto& row=*probes.begin();
    if(!row.first||row.first->state!=ENET_PEER_STATE_CONNECTED||!row.second.control||!row.second.control->lease.alive()||
       !ns::active(row.second.control->native_guest.sleep.ballot.current(now))||!host_role_live(row.first,row.second,now))return nullptr;
    return row.first;
}
void discard_sleep_handshakes(Clock::time_point now,ENetPeer* in_service=nullptr){
    const auto owner=sleep_admission_owner(now);if(!owner)return;
    // ENet can expose ACKNOWLEDGING_CONNECT / CONNECTION_PENDING before
    // dispatching CONNECT. Reset only unadmitted slots, never an existing
    // Probe or the current event (its normal service owns packet cleanup).
    for(std::size_t n=0;n<host->peerCount;++n){
        auto* peer=&host->peers[n];
        if(peer!=owner&&peer!=in_service&&peer->state!=ENET_PEER_STATE_DISCONNECTED&&probes.find(peer)==probes.end())
            enet_peer_disconnect_now(peer,0);
    }
}
std::optional<native_guest_role::Frame> sleep_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    return sleep_only_socket(peer)?quest_marker_host_ack(peer,p,now):std::nullopt;
}
// A delayed reliable answer may reference an actual issued grant whose
// ACK age expired, even while the original native role is alive. Identify
// the existing grant only to retain that one vote; never refresh its ACK.
std::optional<native_guest_role::Frame> sleep_answer_issued(ENetPeer* peer,const Probe& p,
    const native_guest_role::Frame& answer,Clock::time_point now)const{
    if(!sleep_only_socket(peer)||!host_role_live(peer,p,now))return {};
    const auto current=host_role_scope(peer,p,now);const auto& role=p.control->native_guest.role;
    if(!current||!role.acknowledged||!role.solved||!native_guest_role::follows(answer.scope,*current)||
       answer.solved.role!=role.solved->role||answer.solved.step>role.solved->step)return {};
    if(native_guest_dialogue::same_ack(role.acknowledged->frame,answer))return role.acknowledged->frame;
    for(const auto& issued:role.issued)if(issued&&now>=issued->at&&native_guest_dialogue::same_ack(issued->frame,answer))return issued->frame;
    return {};
}
bool sleep_mutation_clear(const Probe& p)const{
    namespace na=native_guest_action;namespace nd=native_guest_dialogue;
    if(!p.control||!ground_open()||travel_frozen)return false;
    const auto& a=p.control->native_guest.managed_action;const auto& d=p.control->native_guest.dialogue;
    return !a.recovery&&!a.deferred&&!a.handling&&(!a.pending||na::subscription(a.pending->verb))&&
        (!a.response||!a.response->first)&&!d.pending&&!d.handling&&!d.deferred&&(!d.response||!d.response->first)&&
        !nd::has_offer(d.current.status)&&d.current.status!=nd::Status::recovery;
}
bool sleep_blocks_guest()const{return native_party_sleep_mirror.blocked();}
bool sleep_blocks_host(const Probe& p)const{return p.control&&p.control->native_guest.sleep.ballot.blocked();}
// Snapshot the real highest issued role grant before leaving or progressing
// the existing sleep boundary. This does not revoke the observer, extend
// its lease/ACK, or affect OC neutral heartbeat/stock clock observations.
void sleep_motion_fence(Probe& p){
    if(!p.control)return;
    auto& role=p.control->native_guest.role;
    role.motion.suspend_through(role.sent?role.sent->sequence:0);
}
void flush_native_party_sleep(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace ns=native_party_sleep;
    if(!p.control)return;
    auto& stage=p.control->native_guest.sleep;
    if(!stage.request)return;
    // Expire only an unstarted vote. A transient ACK gap retains its original
    // deadline; a new peer/socket/role makes the old vote ineligible. Actual
    // executing stock work remains fenced until the native owner resolves it.
    if(stage.ballot.blocked())sleep_motion_fence(p);
    stage.ballot.expire(now,sleep_only_socket(peer)&&host_role_live(peer,p,now));
    // Settlement still uses a fresh independently admitted ACK and the
    // original sole-owner proof. Terminal withdrawal may nevertheless be
    // published to the original owner when the party changed.
    if(const auto current=sleep_host_ack(peer,p,now);current&&ns::follows(*stage.request,*current))
        (void)stage.ballot.confirm_answer(*current,now);
    const auto ack=quest_marker_host_ack(peer,p,now);
    if(!ack||!ns::follows(*stage.request,*ack)||stage.sequence==UINT32_MAX)return;
    const auto& state=stage.ballot.state();
    if(stage.sent&&*stage.sent==state)return;
    const auto bytes=ns::wire::encode({*ack,ns::Op::snapshot,stage.sequence+1,state});
    if(!bytes.empty()&&probe_control_room(peer,bytes.size())&&send_bytes(peer,bytes)){++stage.sequence;stage.sent=state;}
}
bool service_native_party_sleep(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace ns=native_party_sleep;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=ns::wire::decode(d,n);if(!f)return true;
    if(server){
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;
        auto& p=it->second;const auto ack=sleep_host_ack(e.peer,p,now);
        auto& stage=p.control->native_guest.sleep;
        if(f->op==ns::Op::subscribe){
            if(ack&&native_guest_dialogue::same_ack(f->ack,*ack)&&!stage.request)stage.request=*ack;
            return true;
        }
        if(f->op!=ns::Op::answer||!stage.request||!ns::follows(*stage.request,f->ack))return true;
        const auto issued=sleep_answer_issued(e.peer,p,f->ack,now);if(!issued)return true;
        // One exact ticket/hours answer survives the short issued-ACK age
        // gap. No provider or clock operation here; no guest resend needed.
        // Normal immediate ACKs can settle now, aged/future copies await the
        // independent actual ACK in flush without renewing the deadline.
        if(stage.ballot.blocked())sleep_motion_fence(p);
        if(stage.ballot.retain_answer(*f,*issued,now)&&ack&&ns::follows(*stage.request,*ack))
            (void)stage.ballot.confirm_answer(*ack,now);
        return true;
    }
    if(e.peer!=remote||!native_party_sleep_request||f->op!=ns::Op::snapshot||!action_guest_retained(f->ack))return true;
    const auto retained=native_guest_role_mirror.view();if(!retained)return true;
    (void)native_party_sleep_mirror.apply(*native_party_sleep_request,*retained,*f);return true;
}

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
std::optional<native_guest_role::Frame> sleep_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    return sleep_only_socket(peer)?quest_marker_host_ack(peer,p,now):std::nullopt;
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
void flush_native_party_sleep(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace ns=native_party_sleep;
    if(!p.control)return;
    auto& stage=p.control->native_guest.sleep;
    if(!stage.request)return;
    // Expire only an unstarted vote. A transient ACK gap retains its original
    // deadline; a new peer/socket/role makes the old vote ineligible. Actual
    // executing stock work remains fenced until the native owner resolves it.
    stage.ballot.expire(now,sleep_only_socket(peer)&&host_role_live(peer,p,now));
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
        if(!ack||!native_guest_dialogue::same_ack(f->ack,*ack))return true;
        auto& stage=p.control->native_guest.sleep;
        if(f->op==ns::Op::subscribe){
            if(!stage.request)stage.request=*ack;
            return true;
        }
        if(f->op!=ns::Op::answer||!stage.request||!ns::follows(*stage.request,*ack))return true;
        // An answer never calls the native provider or advances the clock.
        // Consume one exact ticket/hours once. No resend on loss or decline.
        (void)stage.ballot.answer(f->state,now);return true;
    }
    if(e.peer!=remote||!native_party_sleep_request||f->op!=ns::Op::snapshot||!action_guest_retained(f->ack))return true;
    const auto retained=native_guest_role_mirror.view();if(!retained)return true;
    (void)native_party_sleep_mirror.apply(*native_party_sleep_request,*retained,*f);return true;
}

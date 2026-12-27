// Included inside the independent drop-in transport, after Probe, its exact
// baseline and challenge state. No OX Member is ever consulted or created.
bool observer_host_enabled=false,observer_guest_enabled=false;
std::uint64_t observer_serial=0,observer_guest_serial=0;
std::optional<bootstrap::Token> observer_requested;
std::optional<companion_input::Permit> observer_permit;
std::optional<observer_control::View> observer_view;
observer_control::FeedbackCrossing observer_feedback_crossing;
Clock::time_point observer_permit_at{},observer_view_at{},observer_move_at{};
std::uint32_t observer_move_seq=0,observer_feedback_seq=0;
void reset_observer_guest(){
    observer_feedback_crossing.clear();clear_observer_action_guest();
    observer_requested.reset();observer_permit.reset();observer_view.reset();observer_guest_serial=0;
    observer_move_seq=observer_feedback_seq=0;observer_permit_at=observer_view_at=observer_move_at={};
}
bool observer_loopback(ENetPeer* peer) const{
    const auto loop=ENET_HOST_TO_NET_32(0x7f000001u);
    return dropin&&host&&peer&&peer->state==ENET_PEER_STATE_CONNECTED&&peer->address.host==loop&&(!server||host->address.host==loop);
}
bool observer_offer_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    return server&&probe_host&&observer_loopback(peer)&&p.control_capability&&p.control_offer&&p.offered&&
        p.control_offer->token==*p.offered&&p.requested&&p.query_mark&&now>=p.last_response&&now-p.last_response<probe_ttl&&
        probe_host->emitted(*p.offered)&&ground_open()&&!travel_frozen;
}
bool observer_lease_current(ENetPeer* peer,const Probe& p,const observer_control::Lease& lease,Clock::time_point now)const{
    return observer_host_enabled&&observer_offer_current(peer,p,now)&&p.control_link&&lease.alive()&&lease.world()==ground_generation&&
        lease.link_.socket.same(p.control_link->mark())&&bootstrap::same(lease.offer(),*p.control_offer);
}
bool observer_guest_current(const bootstrap::Token& token,Clock::time_point now)const{
    return !server&&observer_guest_enabled&&observer_loopback(remote)&&observer_requested&&*observer_requested==token&&
        remote_offer&&remote_offer->token==token&&probe_guest&&probe_guest->complete()&&live_confirmed&&!sent_ready&&!self&&
        now>=probe_confirmed&&now-probe_confirmed<probe_ttl&&now>=last_probe_frame&&now-last_probe_frame<probe_ttl;
}
void retire_observer(ENetPeer* peer,Probe& p){
    if(!p.control)return;
    const auto token=p.control->lease.offer().token;const auto key=p.control->input.key();
    const auto& role=p.control->native_guest.role;
    const bool managed=p.native_guest_capable&&(role.request||role.source);
    p.control->input.stop();p.control.reset();
    // Once a native role has been requested the immutable offer is
    // one-shot. Its old body must not recreate a control link from a
    // delayed hello. Unmanaged observer rearming remains unchanged.
    if(managed){p.control_link.reset();p.prior_control.reset();p.control_offer.reset();}
    (void)send_bytes(peer,observer_control::wire::encode({token,{companion_input::Op::stop,{key,1}}}));
}
void revoke_observer(ENetPeer* peer,Probe& p){
    retire_observer(peer,p);p.control_link.reset();p.prior_control.reset();p.control_offer.reset();
}
bool service_observer(const ENetEvent& event,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    using namespace companion_input;
    const auto f=observer_control::wire::decode(d,n);if(!f||!observer_loopback(event.peer))return true;
    const auto op=f->input.op;
    if(event.channelID!=((op==Op::move||op==Op::feedback)?2u:0u))return true;
    if(server){
        auto it=probes.find(event.peer);if(it==probes.end())return true;auto& m=it->second;
        if(!observer_offer_current(event.peer,m,now)||!(f->token==*m.offered))return true;
        if(op==Op::hello){if(!m.control_link)m.control_link.emplace();return true;} // request only, no permit/body
        if(op!=Op::move||!m.control||!(f->input.permit.key==m.control->input.key()))return true;
        const Input sample{f->input.permit,f->input.seq,f->input.axes};
        if(!m.control->input.screen(sample,millis(now),false))return true;
        if(!observer_lease_current(event.peer,m,m.control->lease,now)){retire_observer(event.peer,m);return true;}
        (void)m.control->input.move(sample,millis(now));return true;
    }
    if(event.peer!=remote||!observer_guest_current(f->token,now))return true;
    const auto k=f->input.permit.key;
    if(op==Op::stop){
        observer_feedback_crossing.clear_for(k);
        if(observer_permit&&observer_permit->key==k){observer_permit.reset();observer_view.reset();observer_feedback_crossing.clear();clear_observer_action_guest();}
        return true;
    }
    if(op==Op::permit){
        if(k.serial<observer_guest_serial||(k.serial==observer_guest_serial&&(!observer_permit||f->input.permit.window<=observer_permit->window)))return true;
        if(k.serial>observer_guest_serial){clear_observer_action_guest();observer_guest_serial=k.serial;observer_move_seq=observer_feedback_seq=0;observer_view.reset();observer_move_at={};}
        observer_permit=f->input.permit;observer_permit_at=now;
        if(const auto promoted=observer_feedback_crossing.confirm(f->token,*observer_permit,observer_feedback_seq,now)){
            observer_feedback_seq=promoted->sequence;
            if(promoted->observation){observer_view=promoted->observation->view;observer_view_at=promoted->observation->at;}
        }
        return true;
    }
    if(op==Op::feedback){
        const bool current=observer_permit&&now>=observer_permit_at&&now-observer_permit_at<std::chrono::milliseconds(window_ms);
        if(current&&f->input.permit==*observer_permit&&f->input.seq>observer_feedback_seq){
            observer_feedback_seq=f->input.seq;observer_view=observer_control::View{f->input.body,f->pitch,f->input.seq,k.serial};observer_view_at=now;
        }else if(current||(!observer_permit&&!observer_guest_serial)){
            // Channel two can already carry the actual next-window body
            // while channel zero repairs its permit. Retain the observation
            // only; the independently received exact permit confirms it.
            (void)observer_feedback_crossing.stage(f->token,observer_permit,!observer_guest_serial,observer_feedback_seq,*f,now);
        }
    }
    return true;
}
void flush_observer(ENetPeer* peer,Probe& p,Clock::time_point now){
    using namespace companion_input;
    if(p.control_link&&!observer_offer_current(peer,p,now)){
        // The entire offer lease expires, not just its input grant. A stale
        // body cannot later be rearmed on a resumed query or reused socket.
        retire_observer(peer,p);p.control_link.reset();p.prior_control.reset();
        p.control_offer.reset();return;
    }
    if(!p.control)return;
    if(!observer_lease_current(peer,p,p.control->lease,now)){retire_observer(peer,p);return;}
    if(!probe_control_room(peer))return;
    auto permit=p.control->input.issue(millis(now));
    if(permit&&!send_bytes(peer,observer_control::wire::encode({p.control->lease.offer().token,{Op::permit,*permit}})))retire_observer(peer,p);
}

// Independent reliable read-only stream. Actual owner role is verified on
// both ends; no generic authority, task ID lookup or guest-supplied position.
std::optional<native_guest_role::Frame> quest_marker_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!host_role_live(peer,p,now))return {};
    const auto current=host_role_scope(peer,p,now);if(!current)return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||!r.ack_sequence||r.ack_sequence!=r.acknowledged->frame.sequence||!r.solved||
       now<r.acknowledged->at||now-r.acknowledged->at>=native_guest_view_ttl||
       !nr::follows(r.acknowledged->frame.scope,*current)||
       r.acknowledged->frame.solved.role!=r.solved->role||r.acknowledged->frame.solved.step>r.solved->step)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
bool flush_native_quest_markers(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace qm=native_quest_markers;
    const auto ack=quest_marker_host_ack(peer,p,now);if(!ack)return true;
    auto& stage=p.control->native_guest.quest_markers;
    if(!stage.request||!qm::follows(*stage.request,*ack)||stage.sequence==UINT32_MAX)return true;
    const auto& source=native_quest_marker_source;
    const bool ready=ground_open()&&!travel_frozen&&source.book&&source.book==journal_host.book()&&
        source.book==p.observer_journal.sent&&!p.observer_journal.active&&source.book->epoch==ground_generation&&
        now>=source.sampled&&now-source.sampled<std::chrono::milliseconds(qm::ttl_ms)&&
        journal_observed!=Clock::time_point{}&&now-journal_observed<probe_ttl;
    if(stage.sequence&&stage.available==ready&&now-stage.sent<std::chrono::milliseconds(400))return true;
    qm::Frame f{*ack,qm::Op::snapshot,stage.sequence+1,0,level(),0,false,{}};
    if(ready){f.revision=source.book->revision;f.available=true;f.source=source.source;
        f.age=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-source.sampled).count());}
    const auto bytes=qm::wire::encode(f);if(bytes.empty()||!probe_scene_room(peer,bytes.size()))return true;
    if(!send_bytes(peer,bytes))return false;
    ++stage.sequence;stage.available=ready;stage.sent=now;return true;
}
bool service_native_quest_markers(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace qm=native_quest_markers;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=qm::wire::decode(d,n);
    if(server){
        if(!f||f->op!=qm::Op::subscribe||f->level!=level())return true;
        const auto it=probes.find(e.peer);if(it==probes.end())return true;
        auto& p=it->second;const auto ack=quest_marker_host_ack(e.peer,p,now);
        if(!ack||!native_guest_dialogue::same_ack(f->ack,*ack))return true;
        auto& stage=p.control->native_guest.quest_markers;
        if(!stage.request)stage.request=f->ack;
        return true;
    }
    if(e.peer!=remote||!native_quest_marker_request)return true;
    if(!f||f->op!=qm::Op::snapshot||!remote_offer||f->level!=remote_offer->base.level||!action_guest_retained(f->ack))return true;
    // A newer OV4 grant may already be in the same reliable dispatch,
    // before the owner can acknowledge it. The snapshot can name the
    // previous real ACK. Retain the exact already acknowledged owner
    // observation (including withdrawal); never mint permission from the
    // newer, not-yet-ACKed role. Native_quest_markers_view still requires
    // a current actual ACK and the same complete verified JournalPtr.
    const auto retained=native_guest_role_mirror.view();if(!retained)return true;
    // Journal pages and this snapshot share ordered channel 0.
    const auto book=observer_journal_mirror.view();
    (void)native_quest_marker_mirror.apply(*native_quest_marker_request,*retained,*f,book,native_guest_motion::millis(now));
    return true;
}

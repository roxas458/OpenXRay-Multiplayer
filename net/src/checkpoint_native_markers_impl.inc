// Signed read-only QM1 lane, exact attached OR receipt plus the same
// complete ordered canonical OK edition. Existing OV14 source/mirror reused.
bool checkpoint_markers_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_markers::Frame frame,bool& sent){
    namespace rm=remote_native_markers;namespace ra=remote_member_auth;sent=false;
    const auto payload=rm::wire::payload(frame);if(!peer||payload.empty())return false;
    if(!bulk_room(peer,payload.size()+32)||!probe_scene_room(peer,payload.size()+32))return true;
    const auto tag=grant.sign(rm::host_to_guest(frame)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    if(!send_bytes(peer,rm::wire::encode(frame),0))return false;sent=true;return true;
}
bool service_checkpoint_markers(const ENetEvent& event,const std::uint8_t* data,std::size_t size){
    namespace rm=remote_native_markers;namespace qm=native_quest_markers;namespace ra=remote_member_auth;
    const auto packet=rm::wire::decode(data,size);if(!packet||event.channelID!=0)return false;
    const auto payload=rm::wire::payload(*packet);if(payload.empty())return false;
    const auto now=Clock::now();const auto& frame=packet->marker;
    if(server){
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end()||frame.op!=qm::Op::subscribe)return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!row.control.journal_subscription||
           !(packet->checkpoint==row.selected->offer.token)||packet->request!=row.native.request_serial||frame.level!=level()||
           !grant->verify(ra::Direction::guest_to_host,packet->serial,payload.data(),payload.size(),packet->tag))return false;
        return checkpoint_read_admit(row,frame.ack,packet->serial,row.control.marker_read_serial,row.control.marker_subscription,now);
    }
    if(event.peer!=remote||frame.op!=qm::Op::snapshot||!checkpoint_motion_guest||!checkpoint_selected)return false;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_dialogue_guest_ack(now,false,false);auto& local=*checkpoint_motion_guest;
    if(!grant||!ack||!local.marker_subscription||!(packet->checkpoint==checkpoint_selected->offer.token)||
       packet->request!=checkpoint_native.request_serial||frame.level!=local.admitted.base.level||
       packet->serial!=std::uint64_t(local.marker_received_serial)+1||!qm::follows(*local.marker_subscription,frame.ack)||!qm::follows(frame.ack,*ack)||
       !grant->verify(ra::Direction::host_to_guest,packet->serial,payload.data(),payload.size(),packet->tag))return false;
    // Same reliable channel after complete journal parts, never apply a
    // marker for an omitted/different canonical edition or guest task.
    const auto book=local.journal_mirror.view();
    if(!local.marker_mirror.apply(*local.marker_subscription,*ack,frame,book,native_guest_motion::millis(now)))return false;
    local.marker_displayable=checkpoint_dialogue_guest_ack(now,false).has_value();
    local.marker_received_serial=frame.sequence;return true;
}
bool flush_checkpoint_markers(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now,bool& blocked){
    namespace qm=native_quest_markers;blocked=false;
    auto& transport=row.control;
    if(!transport.marker_subscription)return true;
    const auto ack=checkpoint_dialogue_host_ack(row,now);
    if(!ack||!row.selected||!qm::follows(*transport.marker_subscription,*ack))return true;
    const auto& source=native_quest_marker_source;const auto current=journal_host.book();
    const bool ready=ground_open()&&!travel_frozen&&source.book&&source.book==current&&
        source.book==transport.journal_cursor.sent&&!transport.journal_cursor.active&&!current->omitted&&source.book->epoch==ground_generation&&
        now>=source.sampled&&now-source.sampled<std::chrono::milliseconds(qm::ttl_ms)&&
        journal_observed!=Clock::time_point{}&&now>=journal_observed&&now-journal_observed<remote_native_journal::view_ttl&&
        qm::matches(*current,source.source);
    if(transport.marker_sequence&&transport.marker_available==ready&&transport.marker_book==(ready?current:JournalPtr{})&&
       now>=transport.marker_sent&&now-transport.marker_sent<std::chrono::milliseconds(400))return true;
    if(transport.marker_sequence==UINT32_MAX)return false;
    qm::Frame frame{*ack,qm::Op::snapshot,transport.marker_sequence+1,0,level(),0,false,{}};
    if(ready){frame.revision=current->revision;frame.available=true;frame.source=source.source;
        frame.age=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-source.sampled).count());}
    remote_native_markers::Frame packet{row.selected->offer.token,ack->scope.token,row.native.request_serial,frame.sequence,std::move(frame)};
    bool sent=false;if(!checkpoint_markers_send(peer,grant,std::move(packet),sent))return false;
    if(sent){++transport.marker_sequence;transport.marker_available=ready;transport.marker_book=ready?current:JournalPtr{};transport.marker_sent=now;}else blocked=true;
    return true;
}

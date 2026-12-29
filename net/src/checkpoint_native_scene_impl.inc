// OY owns only a disposable signed presentation, never a generic inner
// packet dispatch, observer admission, gameplay command or stock NetID.
bool checkpoint_scene_host_open(const CheckpointPeer& row,Clock::time_point now)const noexcept{
    const auto* grant=checkpoint_host_grant(row);
    if(!grant||!row.selected||!row.confirmed||row.phase!=checkpoint_transfer::Phase::complete||
       row.native.phase!=CheckpointNativePhase::active||!row.native.current(now)||
       !row.control.lane||!row.control.subscribed||!row.pending_link||!row.pending_link->armed||
       !checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now))return false;
    const auto& lane=*row.control.lane;
    return lane.acknowledged&&now>=lane.ack_at&&now-lane.ack_at<remote_native_motion::source_ttl&&
        row.pending_link->armed->same_lifetime(lane.lease)&&*row.control.subscribed==lane.scope.token&&
        observer_action::same(lane.member,grant->binding())&&
        lane.acknowledged->frame.scope.identity.member==lane.member.player();
}
bool checkpoint_scene_guest_open(Clock::time_point now)const noexcept{
    if(!checkpoint_selected||!checkpoint_link||!checkpoint_motion_guest||!checkpoint_motion_guest_open(now)||
       checkpoint_native.phase!=CheckpointNativePhase::active||!checkpoint_native.current(now)||
       checkpoint_phase!=checkpoint_transfer::Phase::complete||!checkpoint_guest_grant())return false;
    const auto& local=*checkpoint_motion_guest;
    return local.acknowledged&&now>=local.ack_at&&now-local.ack_at<remote_native_motion::source_ttl&&
        local.owner.scene.same(checkpoint_native.owner)&&local.owner.socket.same(checkpoint_link->mark())&&
        remote_native_motion::matched_offer(checkpoint_selected->offer,local.admitted);
}
// A read subscription can arrive with the same actual OR grant that the
// preceding ordered ACK had to discard after a retransmission. An old read
// is not a protocol fault. Reuse the motion lane's own bounded history only
// to discard it; never install a subscription or renew the host's ACK here.
static bool checkpoint_scene_read_retry(const CheckpointMotionHostLane& lane,
        const native_guest_role::Frame& requested,Clock::time_point now){
    namespace nr=native_guest_role;namespace rm=remote_native_motion;
    if(!lane.acknowledged||requested.op!=nr::Op::grant)return false;
    auto ack=requested;ack.op=nr::Op::acknowledge;
    return rm::classify_ack(ack,lane.scope,lane.solved,lane.first_issued_sequence,lane.feedback_sequence,
        lane.acknowledged->frame.sequence,lane.issued,now).kind==rm::AckDisposition::stale;
}
bool checkpoint_scene_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_live_scene::Frame frame){
    namespace rs=remote_live_scene;namespace ra=remote_member_auth;
    if(!peer||rs::channel(frame.op)>=peer->channelCount)return false;
    const auto payload=rs::wire::payload(frame);if(payload.empty())return false;
    const bool display=frame.op==rs::Op::snapshot;
    std::optional<enet_uint32> flags;
    if(display){flags=checkpoint_disposable_budget::display_flags(peer,rs::channel(frame.op),payload.size()+32,16);if(!flags)return false;}
    else if(!bulk_room(peer,payload.size()+32))return false;
    const auto tag=grant.sign(display?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    auto bytes=rs::wire::encode(frame);if(bytes.empty())return false;
    if(!display)return send_bytes(peer,bytes,rs::channel(frame.op));
    // A complete dense roster plus poses is one disposable ENet packet.
    // Fragment loss cannot publish a roster-only prefix or block channel 0.
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rs::channel(frame.op)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
bool service_checkpoint_native_scene(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rs=remote_live_scene;namespace ra=remote_member_auth;
    const auto frame=rs::wire::decode(d,n);if(!frame||event.channelID!=rs::channel(frame->op))return false;
    const auto payload=rs::wire::payload(*frame);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        if(frame->op!=rs::Op::subscribe)return false; // no guest scene/roster/pose authority
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true; // expired read intent, never create role
        auto& lane=*row.control.lane;
        if(!rs::same_grant(lane.acknowledged->frame,frame->role))return checkpoint_scene_read_retry(lane,frame->role,now);
        auto& state=row.control;
        if(frame->serial<=state.scene_request_serial)return true;
        if(state.scene_subscription&&!rs::follows_grant(*state.scene_subscription,frame->role))return false;
        if(!state.scene_subscription)state.scene_subscription=frame->role;
        state.scene_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rs::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.scene_subscription||!checkpoint_scene_guest_open(now))return true;
    if(frame->serial<=local.scene_mirror.sequence())return true; // authenticated disposable replay/ordering
    if(!rs::follows_grant(*local.scene_subscription,frame->role)||
       !rs::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    if(!local.scene_mirror.apply(*frame,campaign_level_id(local.admitted.target.adapter),now))return false;
    const auto fresh=local.scene_mirror.fresh(now);const auto serial=std::uint32_t(local.scene_mirror.sequence());
    return local.detail_mirror.on_scene(fresh,serial,now)&&local.death_mirror.on_scene(fresh,serial,now);
}

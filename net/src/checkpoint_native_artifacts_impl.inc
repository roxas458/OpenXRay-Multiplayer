// AP1: independent signed read-only stock artifact projection.
bool checkpoint_artifact_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_artifacts::Frame frame){
    namespace rs=remote_artifacts;namespace ra=remote_member_auth;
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
    // A small complete disposable observation cannot block role/control.
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),*flags);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rs::channel(frame.op)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
// Only immediate stock owner capture calls this path. Every complete
// packet replaces all prior near rows; missing/hidden actors are withdrawn
// rather than retained from an older observation or checkpoint.
void publish_checkpoint_artifacts(bool complete,const native_world_props::Rows& actual,const native_world_props::VisibleIds& visible)noexcept{
    namespace ap=remote_artifacts;
    try{
        const auto now=Clock::now();
        if(!checkpoint_attached_current()||!checkpoint_source_current())return;
        if(!native_world_props::valid(actual)||!native_world_props::valid_visible_ids(visible,actual))complete=false;
        for(auto& item:checkpoint_peers){
            auto& row=item.second;auto& state=row.control;
            if(item.first->host!=checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !state.artifact_subscription||!checkpoint_scene_host_open(row,now)||state.artifact_sequence==UINT32_MAX)continue;
            const auto& proof=state.lane->acknowledged->frame;
            if(!remote_live_scene::follows_grant(*state.artifact_subscription,proof))continue;
            const auto* grant=checkpoint_host_grant(row);if(!grant)continue;
            const auto& center=state.lane->sample.body.position;
            if(!corpse_pose::valid_position(center))continue;
            ap::Frame frame{ap::Op::snapshot,row.selected->offer.token,row.native.request_serial,
                state.artifact_sequence+1,proof,complete,complete?ap::nearest(actual,center):native_world_props::Rows{}};
            if(checkpoint_artifact_send(item.first,*grant,std::move(frame)))++state.artifact_sequence;
        }
    }catch(...){/* Optional presentation never retires an actual role. */}
}
bool service_checkpoint_artifacts(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rs=remote_artifacts;namespace ra=remote_member_auth;
    const auto frame=rs::wire::decode(d,n);if(!frame||event.channelID!=rs::channel(frame->op))return false;
    const auto payload=rs::wire::payload(*frame);if(payload.empty())return false;
    const auto now=Clock::now();
    if(server){
        if(frame->op!=rs::Op::subscribe)return false; // no guest visibility or collection authority
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true; // expired read intent, never create role
        auto& lane=*row.control.lane;
        if(!remote_live_scene::same_grant(lane.acknowledged->frame,frame->role))
            return checkpoint_scene_read_retry(lane,frame->role,now); // stale read intent, no admission
        auto& state=row.control;
        if(frame->serial<=state.artifact_request_serial)return true;
        if(state.artifact_subscription&&!remote_live_scene::follows_grant(*state.artifact_subscription,frame->role))return false;
        if(!state.artifact_subscription)state.artifact_subscription=frame->role;
        state.artifact_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rs::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.artifact_subscription||!checkpoint_scene_guest_open(now))return true;
    if(frame->serial<=local.artifact_mirror.sequence())return true; // authenticated disposable replay/ordering
    if(!remote_live_scene::follows_grant(*local.artifact_subscription,frame->role)||
       !remote_live_scene::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    return local.artifact_mirror.apply(*frame,now);
}

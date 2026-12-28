// OG companion visuals share neither OY's fragmented scene sequence nor a
// stock player slot. This same channel carries only OR wishes in the opposite
// direction. The MTU-sized packet remains unsequenced and independently signed.
bool checkpoint_party_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_live_scene::party::Frame frame){
    namespace rp=remote_live_scene::party;namespace ra=remote_member_auth;
    if(!peer||rp::channel(frame.op)>=peer->channelCount)return false;
    const auto payload=rp::wire::payload(frame);if(payload.empty())return false;
    const bool display=frame.op==rp::Op::snapshot;
    if(display?(peer->mtu<=64||payload.size()+32>peer->mtu-64||enet_list_size(&peer->outgoingCommands)>=24):!bulk_room(peer,payload.size()+32))return false;
    const auto tag=grant.sign(display?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        frame.serial,payload.data(),payload.size());if(!tag)return false;frame.tag=*tag;
    auto bytes=rp::wire::encode(frame);if(bytes.empty())return false;
    if(!display)return send_bytes(peer,bytes,rp::channel(frame.op));
    auto* packet=enet_packet_create(bytes.data(),bytes.size(),ENET_PACKET_FLAG_UNSEQUENCED);
    if(!packet)return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(rp::channel(frame.op)),packet)!=0){enet_packet_destroy(packet);return false;}
    return true;
}
bool service_checkpoint_native_party(const ENetEvent& event,const std::uint8_t* d,std::size_t n){
    namespace rp=remote_live_scene::party;namespace rs=remote_live_scene;namespace ra=remote_member_auth;
    const auto frame=rp::wire::decode(d,n);if(!frame||event.channelID!=rp::channel(frame->op))return false;
    const auto payload=rp::wire::payload(*frame);if(payload.empty())return false;const auto now=Clock::now();
    if(server){
        if(frame->op!=rp::Op::subscribe)return false; // no peer body/gear/other-name authority
        const auto found=checkpoint_peers.find(event.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;const auto* grant=checkpoint_host_grant(row);
        if(!grant||!row.selected||!(frame->checkpoint==row.selected->offer.token)||frame->request!=row.native.request_serial||
           !grant->verify(ra::Direction::guest_to_host,frame->serial,payload.data(),payload.size(),frame->tag))return false;
        if(!checkpoint_scene_host_open(row,now))return true;
        auto& state=row.control;const auto& proof=state.lane->acknowledged->frame;
        if(!rs::same_grant(proof,frame->role))return checkpoint_scene_read_retry(*state.lane,frame->role,now);
        if(frame->serial<=state.party_request_serial)return true;
        if(state.party_subscription){
            const auto& prior=*state.party_subscription;
            if(!native_player_names::follows(prior.ack,frame->names->ack)||frame->names->proposal<prior.proposal||
               (frame->names->proposal==prior.proposal&&frame->names->nickname!=prior.nickname))return false;
        }
        // Only this authenticated member's own validated display choice.
        // A nickname never determines a role, grant, slot or native ID.
        state.party_subscription=*frame->names;state.party_request_serial=frame->serial;return true;
    }
    if(event.peer!=remote||frame->op!=rp::Op::snapshot||!checkpoint_selected||!checkpoint_motion_guest||
       !(frame->checkpoint==checkpoint_selected->offer.token)||frame->request!=checkpoint_native.request_serial)return false;
    const auto* grant=checkpoint_guest_grant();
    if(!grant||!grant->verify(ra::Direction::host_to_guest,frame->serial,payload.data(),payload.size(),frame->tag))return false;
    auto& local=*checkpoint_motion_guest;
    if(!local.party_subscription||!checkpoint_scene_guest_open(now))return true;
    if(frame->serial<=local.party_mirror.sequence())return true;
    const auto& requested=*local.party_subscription;
    if(frame->names->proposal<requested.proposal)return true; // delayed previous display choice only
    if(frame->names->proposal!=requested.proposal||frame->names->nickname!=requested.nickname||
       !native_player_names::follows(requested.ack,frame->names->ack)||
       !rs::follows_grant(frame->role,local.acknowledged->grant)||
       frame->role.scope.identity.member!=grant->binding().player())return false;
    return local.party_mirror.apply(*frame,now);
}

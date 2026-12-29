bool checkpoint_bag_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_bag::Frame packet,bool& sent){
    namespace rb=remote_native_bag;namespace ra=remote_member_auth;sent=false;
    const auto body=rb::wire::payload(packet);
    if(!peer||body.empty())return false;
    if(!bulk_room(peer,body.size()+32))return true;
    const auto tag=grant.sign(packet.op==rb::Op::snapshot?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        packet.serial,body.data(),body.size());
    if(!tag)return false;packet.tag=*tag;
    if(!send_bytes(peer,rb::wire::encode(packet),0))return false;
    sent=true;return true;
}
bool checkpoint_bag_verify(const remote_member_auth::Grant& grant,const remote_native_bag::Frame& packet,bool host_side)const{
    namespace rb=remote_native_bag;namespace ra=remote_member_auth;
    if((packet.op==rb::Op::snapshot)==host_side)return false;
    const auto body=rb::wire::payload(packet);
    return !body.empty()&&grant.verify(host_side?ra::Direction::guest_to_host:ra::Direction::host_to_guest,
        packet.serial,body.data(),body.size(),packet.tag);
}
bool service_checkpoint_bag(const ENetEvent& e,const std::uint8_t* d,std::size_t n){
    namespace rb=remote_native_bag;
    const auto f=rb::wire::decode(d,n);if(!f||e.channelID!=0)return false;
    const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(e.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;auto& state=row.bag_edition;
        const auto* grant=checkpoint_host_grant(row);const auto ack=checkpoint_inventory_host_ack(row,now);
        if(!grant||!row.selected||!(f->checkpoint==row.selected->offer.token)||f->request!=row.native.request_serial||
           f->ack.scope.identity.member!=grant->binding().player()||
           !checkpoint_bag_verify(*grant,*f,true)||state.read||state.received==UINT64_MAX||f->serial!=state.received+1)return false;
        if(checkpoint_ordered_ack(row,f->ack,ack,now)==remote_native_motion::AckDisposition::invalid)return false;
        state.received=f->serial;state.read=*f;state.read_at=now;return true;
    }
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_inventory_guest_ack(now,false,false);
    if(e.peer!=remote||!grant||!ack||!checkpoint_selected||!checkpoint_motion_guest||
       !(f->checkpoint==checkpoint_selected->offer.token)||f->request!=checkpoint_native.request_serial||
       f->ack.scope.identity.member!=grant->binding().player()||!checkpoint_bag_verify(*grant,*f,false))return false;
    auto& state=checkpoint_motion_guest->bag_edition;
    if(!state.pending||state.received==UINT64_MAX||f->serial!=state.received+1||f->basis!=state.pending->serial||
       !rb::follows(state.pending->ack,f->ack)||!rb::follows(f->ack,*ack)||
       !state.mirror.receive(*f,*ack,now))return false;
    // Do not renew a visible OH edition on receipt during an expired
    // local role ACK, even though its authenticated sequence was consumed.
    if(!checkpoint_inventory_guest_ack(now,false))state.mirror.withdraw();
    state.received=f->serial;state.reply_basis=f->basis;state.pending.reset();return true;
}
bool flush_checkpoint_bag(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace rb=remote_native_bag;
    auto& state=row.bag_edition;if(!state.read)return true;
    const auto ack=checkpoint_inventory_host_ack(row,now);if(!ack)return true;
    if(!row.selected||state.sent==UINT64_MAX)return false;
    if(!rb::follows(state.read->ack,*ack))return true; // wait real ACK recovery
    rb::Frame packet{rb::Op::snapshot,row.selected->offer.token,row.native.request_serial,state.sent+1,state.read->serial,*ack};
    const auto* source=state.editions.current();
    // Revoked, stale, pending-action, prior-role or unproved child means
    // UNAVAILABLE, not a purported zero inventory or cached checkpoint.
    if(source&&state.stamp&&source->valid()&&now>=state.stamp->at&&now-state.stamp->at<rb::provider_ttl&&
       rb::follows(state.read->ack,state.stamp->ack)&&rb::follows(state.stamp->ack,*ack)&&
       !row.inventory.pending&&!row.inventory.inflight&&!row.inventory.response&&!row.inventory.recovery){
        packet.ack=state.stamp->ack;packet.edition=state.editions.id();packet.image=source->image;
        packet.source_age_ms=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-state.stamp->at).count());
    }
    // ENet receives the read before the next native owner frame. Give
    // that frame a bounded opportunity to publish the post-action proof;
    // never answer every read as unavailable just because poll ran first.
    if(!packet.image&&now>=state.read_at&&now-state.read_at<rb::provider_ttl)return true;
    std::optional<CheckpointBagPeer::Published> published;
    if(packet.image){
        published=CheckpointBagPeer::Published{*source,packet.serial,packet.edition,now};
        if(state.published&&published->edition==state.published->edition&&
           published->source.same(state.published->source)){
            published->prior_serial=state.published->serial;
            published->prior_at=state.published->at;
        }
    }
    bool sent=false;if(!checkpoint_bag_send(peer,grant,std::move(packet),sent))return false;
    if(sent){++state.sent;state.read.reset();state.published=std::move(published);}return true;
}

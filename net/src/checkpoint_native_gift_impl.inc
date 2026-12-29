bool checkpoint_gift_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_gift::Frame packet,bool& sent){
    namespace rg=remote_native_gift;namespace ra=remote_member_auth;sent=false;
    const auto body=rg::wire::payload(packet);
    if(!peer||body.empty())return false;
    if(!bulk_room(peer,body.size()+32))return true;
    const auto tag=grant.sign(packet.op==rg::Op::receipt?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        packet.serial,body.data(),body.size());
    if(!tag)return false;packet.tag=*tag;
    if(!send_bytes(peer,rg::wire::encode(packet),0))return false;sent=true;return true;
}
bool checkpoint_gift_verify(const remote_member_auth::Grant& grant,const remote_native_gift::Frame& f,bool host_side)const{
    namespace rg=remote_native_gift;namespace ra=remote_member_auth;
    if((f.op==rg::Op::receipt)==host_side)return false;
    const auto body=rg::wire::payload(f);
    return !body.empty()&&grant.verify(host_side?ra::Direction::guest_to_host:ra::Direction::host_to_guest,
        f.serial,body.data(),body.size(),f.tag);
}
bool service_checkpoint_gift(const ENetEvent& e,const std::uint8_t* d,std::size_t n){
    namespace rg=remote_native_gift;namespace rb=remote_native_bag;
    const auto f=rg::wire::decode(d,n);if(!f||e.channelID!=0)return false;const auto now=Clock::now();
    if(server){
        const auto found=checkpoint_peers.find(e.peer);if(found==checkpoint_peers.end())return false;
        auto& row=found->second;auto& state=row.gift;const auto* grant=checkpoint_host_grant(row);
        const auto ack=checkpoint_inventory_host_ack(row,now);
        if(!grant||!row.selected||!(f->checkpoint==row.selected->offer.token)||f->request!=row.native.request_serial||
           f->ack.scope.identity.member!=grant->binding().player()||!checkpoint_gift_verify(*grant,*f,true)||
           state.pending||state.inflight||state.response||state.received==UINT64_MAX||f->serial!=state.received+1)return false;
        const auto proof=checkpoint_ordered_ack(row,f->ack,ack,now);
        if(proof==remote_native_motion::AckDisposition::invalid)return false;
        state.received=f->serial;
        const auto& pub=row.bag_edition.published;
        // Exact previous private readback, not a requester-supplied item.
        // Another live gift (including one targeting this source) serializes
        // actual custody; no autonomous native execution in packet receipt.
        const bool another=std::any_of(checkpoint_peers.begin(),checkpoint_peers.end(),[&](const auto& peer){
            return &peer.second!=&row&&peer.second.gift.busy();});
        if(proof!=remote_native_motion::AckDisposition::fresh||state.recovery||another||!pub||!pub->matches(f->choice.basis,f->choice.edition,now)||!pub->source.valid()||!rg::selectable_for(pub->source.image,f->choice.logical,f->choice.target)||
           row.inventory.pending||row.inventory.inflight||row.inventory.response||row.inventory.recovery||
           native_party_sleep_active()||checkpoint_load_vote_blocks(row)||checkpoint_sleep_blocks(row)||checkpoint_dialogue_blocks_inventory(row,now)){
            state.response=CheckpointGiftPeer::Completed{*f,state.recovery?rg::Status::recovery:rg::Status::denied};return true;
        }
        state.pending=CheckpointGiftPeer::Pending{{*f,pub->source},now};return true;
    }
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_inventory_guest_ack(now,false,false);
    if(e.peer!=remote||!grant||!ack||!checkpoint_selected||!checkpoint_motion_guest||
       !(f->checkpoint==checkpoint_selected->offer.token)||f->request!=checkpoint_native.request_serial||
       f->ack.scope.identity.member!=grant->binding().player()||!checkpoint_gift_verify(*grant,*f,false))return false;
    auto& local=*checkpoint_motion_guest;auto& state=local.gift;
    if(!state.pending||state.received==UINT64_MAX||f->serial!=state.received+1||f->reply_to!=state.pending->serial||
       !(f->choice==state.pending->choice)||!rb::follows(state.pending->ack,f->ack)||!rb::follows(f->ack,*ack))return false;
    state.received=f->serial;state.result=f->status;state.pending.reset();
    if(f->status!=rg::Status::denied)local.bag_edition.mirror.withdraw(); // only an independent fresh OH image can repaint
    return true;
}
bool flush_checkpoint_gift(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace rg=remote_native_gift;
    auto& state=row.gift;
    if(state.pending&&(now<state.pending->at||now-state.pending->at>=rg::ttl)){
        state.response=CheckpointGiftPeer::Completed{state.pending->accepted.request,rg::Status::denied};state.pending.reset();
    }
    if(!state.response)return true;
    const auto ack=checkpoint_inventory_host_ack(row,now);if(!ack)return true;
    if(!row.selected||state.sent==UINT64_MAX)return false;
    const auto& result=*state.response;const auto& original=result.original;
    if(!remote_native_bag::follows(original.ack,*ack))return true;
    rg::Frame packet{rg::Op::receipt,row.selected->offer.token,row.native.request_serial,state.sent+1,original.serial,*ack,original.choice,result.status};
    bool sent=false;if(!checkpoint_gift_send(peer,grant,std::move(packet),sent))return false;
    if(sent){++state.sent;state.response.reset();}return true;
}

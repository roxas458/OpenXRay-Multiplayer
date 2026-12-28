bool Endpoint::handle_checkpoint_native_gift(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
        const std::function<remote_native_gift::Status(const remote_native_gift::Accepted&)>& handle){
    namespace rg=remote_native_gift;namespace rb=remote_native_bag;
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);if(!row||!handle)return false;
        auto& state=row->gift;if(!state.pending||state.inflight||state.response||state.recovery)return false;
        const auto now=Clock::now();const auto pending=*state.pending;const auto& request=pending.accepted.request;
        state.pending.reset();const auto ack=p_->checkpoint_inventory_host_ack(*row,now);
        if(!ack||!rb::follows(request.ack,*ack)||now<pending.at||now-pending.at>=rg::ttl||
           row->inventory.pending||row->inventory.inflight||row->inventory.response||row->inventory.recovery||
           p_->native_party_sleep_active()||p_->checkpoint_load_vote_blocks(*row)||p_->checkpoint_sleep_blocks(*row)||p_->checkpoint_dialogue_blocks_inventory(*row,now)){
            state.response=Impl::CheckpointGiftPeer::Completed{request,rg::Status::denied};return false;
        }
        state.inflight=request;rg::Status status=rg::Status::recovery;
        try{status=handle(pending.accepted);}catch(...){}
        row=p_->checkpoint_inventory_owner(receipt,lease,false);if(!row||!row->gift.inflight)return false;
        if(status==rg::Status::pending&&request.choice.target.slot==1){
            // Exact actual host-public factory result retained by the
            // native owner; only actual later actor0 readback settles it.
            row->bag_edition.stamp.reset();row->bag_edition.published.reset();return true;
        }
        return complete_checkpoint_native_gift(receipt,lease,status);
    }catch(...){return false;}
}
bool Endpoint::complete_checkpoint_native_gift(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,
        remote_native_gift::Status status){
    namespace rg=remote_native_gift;
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);
        if(!row||!row->gift.inflight||row->gift.response)return false;
        auto& latest=row->gift;const auto request=*latest.inflight;latest.inflight.reset();
        if(status!=rg::Status::applied&&status!=rg::Status::denied)status=rg::Status::recovery;
        latest.recovery=status==rg::Status::recovery;latest.response=Impl::CheckpointGiftPeer::Completed{request,status};
        if(status!=rg::Status::denied){row->bag_edition.stamp.reset();row->bag_edition.published.reset();}
        return true;
    }catch(...){return false;}
}
bool Endpoint::checkpoint_native_gift_target_clear(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease)const{
    try{
        const auto* row=p_->checkpoint_inventory_owner(receipt,lease);const auto now=Clock::now();
        return row&&!row->gift.busy()&&!row->inventory.pending&&!row->inventory.inflight&&!row->inventory.response&&!row->inventory.recovery&&
            !p_->native_party_sleep_active()&&!p_->checkpoint_load_vote_blocks(*row)&&!p_->checkpoint_sleep_blocks(*row)&&!p_->checkpoint_dialogue_blocks_inventory(*row,now);
    }catch(...){return false;}
}
bool Endpoint::revoke_checkpoint_native_gift_target_bag(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease){
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);if(!row)return false;
        row->bag_edition.stamp.reset();row->bag_edition.published.reset();row->inventory.stamp.reset();return true;
    }catch(...){return false;}
}
bool Endpoint::submit_checkpoint_native_gift(const native_guest_role::LocalSource& owner,const remote_native_gift::Choice& choice){
    namespace rg=remote_native_gift;
    try{
        const auto view=checkpoint_native_bag_view(owner);
        if(!view||view->edition!=choice.edition||!rg::valid(choice)||!rg::selectable_for(view->image,choice.logical,choice.target))return false;
        const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||!p_->remote||!p_->checkpoint_selected||!p_->checkpoint_motion_guest)return false;
        auto& local=*p_->checkpoint_motion_guest;auto& state=local.gift;
        if(!local.bag_edition.mirror.matches(choice.basis,choice.edition,*ack,now)||state.busy()||local.inventory.pending||state.sent==UINT64_MAX||p_->checkpoint_dialogue_blocks_inventory_guest(now)||p_->checkpoint_load_vote_blocks_guest()||p_->checkpoint_sleep_blocks_guest())return false;
        rg::Frame packet{rg::Op::intent,p_->checkpoint_selected->offer.token,p_->checkpoint_native.request_serial,state.sent+1,0,*ack,choice};
        bool sent=false;if(!p_->checkpoint_gift_send(p_->remote,*grant,packet,sent)||!sent)return false;
        ++state.sent;state.pending=packet;state.result=rg::Status::none;return true;
    }catch(...){return false;}
}
std::optional<remote_native_gift::Status> Endpoint::checkpoint_native_gift_view(const native_guest_role::LocalSource& owner)const{
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt()||
       !p_->checkpoint_inventory_guest_ack(Clock::now()))return {};
    // Window closure cannot turn an already-sent signed transfer into
    // a fresh idle action. Pending is local presentation, never a receipt
    // and never an encodable OP status.
    const auto& gift=p_->checkpoint_motion_guest->gift;
    return gift.pending?remote_native_gift::Status::pending:gift.result;
}

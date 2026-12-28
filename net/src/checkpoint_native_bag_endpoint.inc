bool Endpoint::checkpoint_native_bag_read_pending(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease)const{
    try{const auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);return row&&row->bag_edition.read.has_value();}
    catch(...){return false;}
}
bool Endpoint::stamp_checkpoint_native_bag_host(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease,const std::optional<remote_native_bag::Source>& actual){
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);if(!row)return false;
        auto& state=row->bag_edition;state.stamp.reset();
        if(!actual)return true; // explicit withdrawal does not reset editions
        const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_host_ack(*row,now);
        if(!ack||row->inventory.pending||row->inventory.inflight||row->inventory.response||row->inventory.recovery||
           !state.editions.observe(*actual))return false;
        // The current real owner capture changed. Neither recent OH
        // source may authorise an intent, even before the next reply.
        if(state.published&&state.published->edition!=state.editions.id())state.published.reset();
        state.stamp=Impl::CheckpointBagPeer::Stamp{*ack,now};return true;
    }catch(...){return false;}
}
bool Endpoint::subscribe_checkpoint_native_bag(const native_guest_role::LocalSource& owner){
    namespace rb=remote_native_bag;
    try{
        if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt())return false;
        const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_guest_ack(now);
        const auto* grant=p_->checkpoint_guest_grant();if(!ack||!grant||!p_->checkpoint_selected||!p_->remote)return false;
        auto& state=p_->checkpoint_motion_guest->bag_edition;
        if(state.pending)return true; // one read at a time; missing response expires presentation
        if(state.sent==UINT64_MAX||(state.sent_at!=Clock::time_point{}&&now-state.sent_at<rb::read_period))return false;
        rb::Frame request{rb::Op::subscribe,p_->checkpoint_selected->offer.token,p_->checkpoint_native.request_serial,state.sent+1,0,*ack};
        bool sent=false;if(!p_->checkpoint_bag_send(p_->remote,*grant,request,sent)||!sent)return false;
        ++state.sent;state.pending=request;state.sent_at=now;return true;
    }catch(...){return false;}
}
std::optional<remote_native_bag::View> Endpoint::checkpoint_native_bag_view(const native_guest_role::LocalSource& owner)const{
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt())return {};
    const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_guest_ack(now);
    if(!ack)return {};
    return p_->checkpoint_motion_guest->bag_edition.mirror.view(*ack,now);
}

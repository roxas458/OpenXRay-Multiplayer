bool Endpoint::request_checkpoint_native_markers(const native_guest_role::LocalSource& owner){
    namespace rm=remote_native_markers;namespace qm=native_quest_markers;
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();
        if(!receipt||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime())||!p_->remote)return false;
        auto& local=*p_->checkpoint_motion_guest;if(local.marker_subscription)return true;
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!local.journal_subscription||!ack||!grant)return false;
        rm::Frame packet{receipt->offer().token,local.admitted.token,receipt->request_serial(),1,
            {*ack,qm::Op::subscribe,0,0,local.admitted.base.level,0,false,{}}};
        bool sent=false;if(!p_->checkpoint_markers_send(p_->remote,*grant,std::move(packet),sent)||!sent)return false;
        local.marker_subscription=*ack;return true;
    }catch(...){return false;}
}
native_quest_markers::View Endpoint::checkpoint_native_markers_view(const native_guest_role::LocalSource& owner)const{
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();const auto ack=p_->checkpoint_dialogue_guest_ack(now);
        if(!receipt||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime()))return {};
        const auto& local=*p_->checkpoint_motion_guest;const auto book=checkpoint_native_journal_view(owner);
        if(!local.marker_subscription||!book)return {};
        return local.marker_mirror.fresh(*ack,book,local.admitted.base.level,native_guest_motion::millis(now));
    }catch(...){return {};}
}

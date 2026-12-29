bool Endpoint::request_checkpoint_native_journal(const native_guest_role::LocalSource& owner){
    namespace rj=remote_native_journal;
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();
        if(!receipt||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime())||!p_->remote)return false;
        auto& local=*p_->checkpoint_motion_guest;if(local.journal_last_ack||rj::waiting_for_read(local.journal_read_serial,local.journal_requested_at,now))return true;
        if(local.journal_read_serial==UINT64_MAX)return false;
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();if(!ack||!grant)return false;
        rj::Frame packet{rj::Op::subscribe,receipt->offer().token,local.admitted.token,receipt->request_serial(),local.journal_read_serial+1,*ack};bool sent=false;
        if(!p_->checkpoint_journal_send(p_->remote,*grant,std::move(packet),sent)||!sent)return false;
        if(!local.journal_subscription)local.journal_subscription=*ack;
        ++local.journal_read_serial;local.journal_requested_at=now;return true;
    }catch(...){return false;}
}
JournalPtr Endpoint::checkpoint_native_journal_view(const native_guest_role::LocalSource& owner)const{
    namespace rj=remote_native_journal;
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();const auto ack=p_->checkpoint_dialogue_guest_ack(now,false);
        if(!receipt||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime()))return {};
        const auto& local=*p_->checkpoint_motion_guest;const auto book=local.journal_mirror.view();
        if(!local.journal_subscription||!local.journal_last_ack||!rj::follows_ack(*local.journal_subscription,*local.journal_last_ack)||
           !rj::follows_ack(*local.journal_last_ack,*ack)||!book||book->omitted||
           book->epoch!=ack->scope.world||local.journal_received==Clock::time_point{}||now<local.journal_received||now-local.journal_received>=rj::view_ttl)return {};
        return book; // read-only host-authored rows, never a stock guest task manager
    }catch(...){return {};}
}

// Actual original host UI only. Its complete original option copy is
// compared to the already host-owned dialogue offer, not published by peers.
void Endpoint::observe_checkpoint_host_dialogue(const DialogueOffer& sample)noexcept{
    try{
        const auto now=Clock::now();const auto& live=p_->offer;
        if(!p_->checkpoint_watch_host_position(now)||p_->offer_owner||!sample.npc||sample.level!=p_->level()||
           live.npc!=sample.npc||live.dialogue!=sample.dialogue||live.npc_label!=sample.npc_label||live.options!=sample.options||
           !valid_dialogue_offer(live))return;
        if(!p_->checkpoint_watch_host_visit||p_->checkpoint_watch_host_agent!=sample.npc||p_->checkpoint_watch_host_seen==Clock::time_point{}||
           now<p_->checkpoint_watch_host_seen||now-p_->checkpoint_watch_host_seen>=std::chrono::milliseconds(500)){
            if(p_->checkpoint_watch_host_visit==UINT64_MAX)return;
            ++p_->checkpoint_watch_host_visit;p_->checkpoint_watch_speech.reset();
        }
        p_->checkpoint_watch_host_seen=now;p_->checkpoint_watch_host_generation=live.generation;p_->checkpoint_watch_host_agent=sample.npc;
    }catch(...){}
}
void Endpoint::end_checkpoint_host_dialogue_watch()noexcept{
    p_->checkpoint_watch_host_seen={};p_->checkpoint_watch_host_generation=0;p_->checkpoint_watch_host_agent=0;p_->checkpoint_watch_speech.reset();
}
std::optional<remote_dialogue_watch::Conversation> Endpoint::checkpoint_host_dialogue_watch(const std::optional<remote_dialogue_watch::Key>& key)const{
    try{const auto now=Clock::now();if(p_->offer.npc||p_->offer_owner)return {};
        const auto from=p_->checkpoint_watch_host_position(now);return from?p_->checkpoint_watch_select(1,*from,key,now):std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::set_checkpoint_native_dialogue_watch(const native_guest_role::LocalSource& owner,bool joined){
    namespace cw=remote_dialogue_watch;
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();
        if(!receipt||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime())||!p_->remote)return false;
        auto& local=*p_->checkpoint_motion_guest;auto& state=local.watch;if(state.joined==joined)return true;
        const auto ack=p_->checkpoint_dialogue_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||state.request==UINT64_MAX)return false;
        cw::Frame packet{joined?cw::Op::join:cw::Op::leave,receipt->offer().token,local.admitted.token,receipt->request_serial(),state.request+1,0,0,*ack};
        bool sent=false;if(!p_->checkpoint_watch_send(p_->remote,*grant,std::move(packet),sent)||!sent)return false;
        ++state.request;state.joined=joined;state.skipping=false;state.mirror.clear();return true;
    }catch(...){return false;}
}
std::optional<remote_dialogue_watch::Conversation> Endpoint::checkpoint_native_dialogue_watch(const native_guest_role::LocalSource& owner)const{
    try{
        const auto receipt=checkpoint_native_guest_receipt();const auto now=Clock::now();const auto ack=p_->checkpoint_dialogue_guest_ack(now);
        if(!receipt||!ack||!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||
           !owner.scene.same(receipt->install_lifetime())||!owner.socket.same(receipt->link_lifetime()))return {};
        const auto& local=*p_->checkpoint_motion_guest;return local.watch.joined?local.watch.mirror.fresh(now):std::nullopt;
    }catch(...){return {};}
}

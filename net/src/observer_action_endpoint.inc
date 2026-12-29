bool Endpoint::enable_observer_actions_host(const personal::Binding& expected_local){
    return configure_observer_actions(&expected_local,1);
}
bool Endpoint::enable_observer_party_actions_host(const std::vector<personal::Binding>& expected_local){
    return configure_observer_actions(expected_local.data(),expected_local.size());
}
bool Endpoint::configure_observer_actions(const personal::Binding* expected,std::size_t count){
    // Full locally verified roster, never a remote claim, nickname, token or
    // packet. Invalid/unknown membership fails closed rather than retaining
    // partially updated authority.
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!p_->local_control_address||
       !is_ready()||!ground_generation()||!expected||!count||count>bootstrap::max_guests){
        disable_observer_actions_host();return false;
    }
    for(std::size_t i=0;i<count;++i){
        const auto& b=expected[i];
        if(b.manifest()!=p_->profile.manifest||b.campaign()!=p_->entity_campaign||b.player()==b.campaign()){
            disable_observer_actions_host();return false;
        }
        for(std::size_t j=0;j<i;++j)if(expected[j].player()==b.player()){
            disable_observer_actions_host();return false;
        }
    }
    const auto now=Clock::now();
    if(!p_->observer_expected_current(now))p_->disable_observer_actions();
    // Equivalent repeated owner-frame refresh: no allocating/rebinding in
    // the common case, and list order cannot revoke a healthy peer.
    bool same_set=p_->observer_actions_expected.size()==count;
    if(same_set)for(std::size_t i=0;i<count;++i){
        const auto current=p_->observer_expected_member(expected[i].player(),now);
        if(!current||!observer_action::same(*current,expected[i])){same_set=false;break;}
    }
    if(!same_set)p_->observer_actions_expected.assign(expected,expected+count);
    p_->observer_actions_at=now;
    // Removing a member revokes its exact old pair immediately. Other
    // members keep their own lease, pending action, grant and ACK history.
    if(!same_set)for(auto& x:p_->probes)p_->expire_observer_actions(x.first,x.second,now);
    return true;
}
void Endpoint::disable_observer_actions_host(){
    if(p_->server&&p_->dropin)p_->disable_observer_actions();
}
std::optional<personal::Binding> Endpoint::observer_action_binding(const observer_control::Lease& lease)const{
    if(!observer_control_active(lease))return {};
    const auto now=Clock::now();
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)&&
       p_->observer_paired(x.first,x.second,now))return x.second.control->actions.binding;
    return {};
}
bool Endpoint::handle_observer_action(const observer_control::Lease& lease,
    const std::function<observer_action::Outcome(const personal::Binding&,observer_action::Kind)>& handle){
    using namespace observer_action;
    const auto expected=observer_action_binding(lease);if(!expected||!handle)return false;
    const auto now=Clock::now();
    std::optional<Frame> request;bool fresh=false;
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        auto& c=*x.second.control;auto& state=c.actions;if(!state.pending)return false;
        request=state.pending;state.pending.reset(); // irrevocably consume before any native callback
        fresh=now>=state.request_at&&now-state.request_at<Impl::observer_action_hold&&
            c.input.accepts(request->permit,Impl::millis(now))&&p_->observer_action_feedback(c,now)&&
            probe_control_room(x.first);
        break;
    }
    if(!request)return false;
    Outcome outcome;
    if(fresh){try{outcome=handle(*expected,request->receipt.kind);}catch(...){outcome={};}}
    if(!valid(request->receipt.kind,outcome))outcome={};
    // A native callback can seal/replace a world. Never send its result to a
    // successor Offer, a different body, or a now-unpaired viewer.
    const auto rechecked=observer_action_binding(lease);
    if(!rechecked||!same(*expected,*rechecked))return fresh;
    request->op=Op::receipt;request->receipt.result=outcome.result;
    request->receipt.medkits=outcome.medkits;request->receipt.inventory_known=outcome.inventory_known;
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        if(!p_->send_observer_action(x.first,*request))p_->unpair_observer(x.first,x.second);
        break;
    }
    return fresh;
}
bool Endpoint::request_observer_pairing(const bootstrap::Offer& verified,const personal::Binding& local){
    using namespace observer_action;const auto now=Clock::now();
    if(!p_->observer_actions_guest||!observer_control_view(verified)||!matches(local,verified)||
       p_->observer_pair_claim||!p_->observer_permit||!probe_control_room(p_->remote))return false;
    Frame f{verified.token,*p_->observer_permit,Op::claim};f.member=local.player();
    if(!p_->send_observer_action(p_->remote,f))return false;
    p_->observer_pair_claim=f;p_->observer_pair_answered=p_->observer_pair_accepted=false;p_->observer_action_sent=now;
    p_->observer_pair_started=p_->observer_pair_sent_at=now;p_->observer_pair_attempts=1;p_->observer_pair_sent_permits[0]=f.permit;return true;
}
bool Endpoint::retry_observer_pairing(const bootstrap::Offer& verified,const personal::Binding& local){
    using namespace observer_action;const auto now=Clock::now();const auto& claim=p_->observer_pair_claim;
    if(!p_->observer_actions_guest||!observer_control_view(verified)||!matches(local,verified)||!claim||
       !(claim->token==verified.token)||claim->member!=local.player()||p_->observer_pair_answered||p_->observer_pair_accepted||
       !p_->observer_permit||!(claim->permit.key==p_->observer_permit->key)||!p_->observer_pair_attempts||
       p_->observer_pair_attempts>=Impl::observer_pair_attempt_limit||now<p_->observer_pair_started||now-p_->observer_pair_started>=std::chrono::seconds(5)||
       now<p_->observer_pair_sent_at||now-p_->observer_pair_sent_at<std::chrono::milliseconds(200)||
       p_->observer_permit->window<=p_->observer_pair_sent_permits[p_->observer_pair_attempts-1].window||!probe_control_room(p_->remote))return false;
    // No new local claim/sequence; refresh only the transport window used
    // to deliver this original candidate intent. Remember each actual send
    // so a delayed answer to an earlier one does not disappear in WAN jitter.
    Frame retry=*claim;retry.permit=*p_->observer_permit;
    if(!p_->send_observer_action(p_->remote,retry))return false;
    p_->observer_pair_sent_permits[p_->observer_pair_attempts++]=retry.permit;p_->observer_pair_sent_at=now;return true;
}
bool Endpoint::observer_pairing_ready(const bootstrap::Offer& verified)const{
    return p_->observer_actions_guest&&p_->observer_pair_claim&&p_->observer_pair_accepted&&observer_control_view(verified)&&
        p_->observer_pair_claim->token==verified.token&&p_->observer_permit&&p_->observer_pair_claim->permit.key==p_->observer_permit->key;
}
bool Endpoint::submit_observer_action(const bootstrap::Offer& verified,observer_action::Kind kind){
    using namespace observer_action;const auto now=Clock::now();
    if(!observer_pairing_ready(verified)||!valid(kind)||p_->observer_action_sequence==UINT32_MAX)return false;
    if(p_->observer_action_pending){
        if(now-p_->observer_action_sent<Impl::observer_action_wait)return false;
        p_->observer_action_pending.reset();
    }
    if(p_->observer_action_sequence&&now-p_->observer_action_sent<Impl::observer_action_rate)return false;
    Frame f{verified.token,*p_->observer_permit,Op::request};f.receipt.sequence=p_->observer_action_sequence+1;f.receipt.kind=kind;
    if(!p_->send_observer_action(p_->remote,f))return false;
    p_->observer_action_pending=f;p_->observer_action_result.reset();++p_->observer_action_sequence;p_->observer_action_sent=now;return true;
}
std::optional<observer_action::Receipt> Endpoint::observer_action_receipt(const bootstrap::Offer& verified)const{
    return observer_pairing_ready(verified)&&p_->observer_action_result&&
        Clock::now()-p_->observer_action_received<std::chrono::seconds(5)?p_->observer_action_result:std::nullopt;
}

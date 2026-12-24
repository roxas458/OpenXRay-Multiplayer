bool Endpoint::enable_observer_actions_host(const personal::Binding& expected_local){
    // No claim, nickname, token, or packet can enable this method. The native
    // adapter supplies the separate local package lineage/member binding.
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!p_->local_control_address||
       !is_ready()||!ground_generation()||expected_local.manifest()!=p_->profile.manifest||
       expected_local.campaign()!=p_->entity_campaign||expected_local.player()==expected_local.campaign()){
        disable_observer_actions_host();return false;
    }
    const auto now=Clock::now();
    if(p_->observer_actions_expected&&(!observer_action::same(*p_->observer_actions_expected,expected_local)||
       !p_->observer_expected_current(now)))p_->disable_observer_actions();
    p_->observer_actions_expected=expected_local;p_->observer_actions_at=now;return true;
}
void Endpoint::disable_observer_actions_host(){
    if(p_->server&&p_->dropin)p_->disable_observer_actions();
}
std::optional<personal::Binding> Endpoint::observer_action_binding(const observer_control::Lease& lease)const{
    if(!observer_control_active(lease))return {};
    const auto now=Clock::now();
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)&&
       p_->observer_paired(x.first,x.second,now))return p_->observer_actions_expected;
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
            x.first->reliableDataInTransit<12288&&enet_list_size(&x.first->outgoingCommands)<24;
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
       p_->observer_pair_claim||!p_->observer_permit||enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    Frame f{verified.token,*p_->observer_permit,Op::claim};f.member=local.player();
    if(!p_->send_observer_action(p_->remote,f))return false;
    p_->observer_pair_claim=f;p_->observer_pair_answered=p_->observer_pair_accepted=false;p_->observer_action_sent=now;return true;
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

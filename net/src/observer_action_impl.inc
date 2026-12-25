static constexpr auto observer_config_ttl=std::chrono::milliseconds(1500);
static constexpr auto observer_action_hold=std::chrono::milliseconds(companion_input::hold_ms);
static constexpr auto observer_action_rate=std::chrono::milliseconds(200);
static constexpr auto observer_action_wait=std::chrono::milliseconds(1100);
bool observer_expected_current(Clock::time_point now)const{
    return observer_host_enabled&&!observer_actions_expected.empty()&&now>=observer_actions_at&&
        now-observer_actions_at<observer_config_ttl&&observer_actions_expected.front().campaign()==entity_campaign;
}
const personal::Binding* observer_expected_member(const personal::Guid& member,Clock::time_point now)const{
    if(!observer_expected_current(now))return nullptr;
    for(const auto& expected:observer_actions_expected)if(expected.player()==member)return &expected;
    return nullptr;
}
bool observer_action_feedback(const BoundObserverInput& c,Clock::time_point now)const{
    return c.feedback_seq&&now>=c.feedback_at&&now-c.feedback_at<observer_action_hold;
}
bool observer_paired(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.action_capability||!p.control||!p.control->actions.binding||
       !observer_lease_current(peer,p,p.control->lease,now))return false;
    const auto& binding=*p.control->actions.binding;
    const auto* expected=observer_expected_member(binding.player(),now);
    return expected&&observer_action::same(*expected,binding)&&observer_action::matches(binding,p.control->lease.offer());
}
bool send_observer_action(ENetPeer* peer,const observer_action::Frame& frame){
    return probe_control_room(peer)&&send_bytes(peer,observer_action::wire::encode(frame));
}
void unpair_observer(ENetPeer* peer,Probe& p){
    if(!p.control)return;
    auto& c=*p.control;c.actions.pairing_approved=false; // retire also an unsent accepted decision
    if(!c.actions.binding)return;
    c.actions.binding.reset();c.actions.pending.reset();
    if(!send_observer_action(peer,{c.lease.offer().token,{c.input.key(),1},observer_action::Op::unpair}))
        retire_observer(peer,p); // no more permit refresh if reliable withdrawal cannot be queued
}
void disable_observer_actions(){
    observer_actions_expected.clear();observer_actions_at={};
    for(auto& x:probes)unpair_observer(x.first,x.second);
}
void expire_observer_actions(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.control)return;
    auto& c=*p.control;auto& state=c.actions;
    if(state.binding){if(!observer_paired(peer,p,now))unpair_observer(peer,p);return;}
    if(state.pairing_approved){
        const auto* expected=state.pairing_member?observer_expected_member(*state.pairing_member,now):nullptr;
        if(!expected||!observer_lease_current(peer,p,c.lease,now)||!observer_action::matches(*expected,c.lease.offer()))state.pairing_approved=false;
    }
}
bool service_observer_action(const ENetEvent& event,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    using namespace observer_action;
    const auto f=wire::decode(d,n);
    if(!f||event.channelID!=0||!observer_loopback(event.peer))return true;
    if(server){
        auto it=probes.find(event.peer);if(it==probes.end())return true;
        auto& m=it->second;if(!m.action_capability||!m.control)return true;
        auto& c=*m.control;auto& state=c.actions;
        if(!(f->token==c.lease.offer().token)||!observer_lease_current(event.peer,m,c.lease,now)||
           !c.input.accepts(f->permit,millis(now)))return true;
        if(f->op==Op::claim){
            // Exactly one candidate identity/decision per grant. A retry
            // on a fresh accepted permit only asks for that same decision,
            // never another member, native role or starter inventory.
            if(!state.attempted){state.attempted=true;state.pairing_member=f->member;state.pairing_approved=true;}
            if(!state.pairing_member||*state.pairing_member!=f->member||state.pairing_replies>=observer_pair_attempt_limit||
               f->permit.window<=state.pairing_reply_window)return true;
            const auto* expected=observer_expected_member(f->member,now);
            bool accept=state.pairing_approved&&expected&&observer_action::matches(*expected,c.lease.offer());
            if(accept&&state.binding)accept=observer_paired(event.peer,m,now)&&same(*state.binding,*expected);
            else if(accept){
                accept=observer_action_feedback(c,now);
                // A latched approved candidate reserves its member even if
                // the first reply did not fit. Only an actual retirement or
                // explicit local roster revocation releases that decision.
                if(accept)for(const auto& x:probes)if(x.first!=event.peer&&x.second.control){
                    const auto& other=x.second.control->actions;
                    if((other.binding&&other.binding->player()==expected->player())||
                       (other.pairing_approved&&other.pairing_member&&*other.pairing_member==expected->player())){
                        accept=false;break;
                    }
                }
            }
            if(!accept)state.pairing_approved=false; // a real denial is final on this grant
            Frame reply{f->token,f->permit,Op::pair_result};reply.paired=accept;
            // Only the first successful affirmative reply creates a binding.
            // Further exact retries may re-send the result but do not rebind.
            if(send_observer_action(event.peer,reply)){
                state.pairing_reply_window=f->permit.window;++state.pairing_replies;
                if(accept&&!state.binding)state.binding=*expected;
            }
            return true;
        }
        if(f->op!=Op::request||!observer_paired(event.peer,m,now))return true;
        if(f->receipt.sequence<=state.sequence)return true;
        state.sequence=f->receipt.sequence; // consumed even if rate-limited/paused
        if(state.pending||!observer_action_feedback(c,now)||(state.request_at!=Clock::time_point{}&&
           (now<state.request_at||now-state.request_at<observer_action_rate))){
            Frame reply=*f;reply.op=Op::receipt;reply.receipt.result=Result::busy;
            (void)send_observer_action(event.peer,reply);return true;
        }
        state.pending=*f;state.request_at=now;return true;
    }
    if(!observer_actions_guest||event.peer!=remote||!observer_guest_current(f->token,now)||!observer_permit||
       !(f->permit.key==observer_permit->key))return true;
    if(f->op==Op::pair_result&&observer_pair_claim&&observer_pair_claim->token==f->token&&
       observer_pair_claim->permit.key==f->permit.key&&observer_pair_attempts<=observer_pair_sent_permits.size()&&
       std::any_of(observer_pair_sent_permits.begin(),observer_pair_sent_permits.begin()+observer_pair_attempts,[&](const auto& permit){return permit==f->permit;})){
        // An older actually sent permit belongs to this SAME stable intent;
        // the first definitive result wins. A revoked grant cannot revive.
        if(!observer_pair_answered){observer_pair_answered=true;observer_pair_accepted=f->paired;}
    }else if(f->op==Op::unpair){observer_pair_answered=true;unpair_observer_guest();}
    else if(f->op==Op::receipt&&observer_pair_accepted&&observer_action_pending&&
            observer_action_pending->permit==f->permit&&observer_action_pending->receipt.sequence==f->receipt.sequence&&
            observer_action_pending->receipt.kind==f->receipt.kind&&now>=observer_action_sent&&now-observer_action_sent<observer_action_wait){
        observer_action_result=f->receipt;observer_action_received=now;observer_action_pending.reset();
    }
    return true;
}

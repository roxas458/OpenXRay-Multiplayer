bool Endpoint::enable_native_guest_action_host(native_guest_action::Caps capabilities){
    if(!capabilities||(capabilities&~native_guest_action::weapon_caps)||p_->native_guest_action_scoped)return false;
    if(!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address||!is_ready()||!ground_generation())return false;
    p_->native_guest_action_enabled=capabilities;p_->native_guest_action_readonly=false;return true;
}
bool Endpoint::enable_native_guest_action_readonly_host(){
    if(p_->native_guest_action_scoped||!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address||!is_ready()||!ground_generation())return false;
    // Keep ACK/ordinal history and read-only inventory subscriptions alive.
    // The global ordinary capability mask is not a per-role authority.
    p_->native_guest_action_enabled=native_guest_action::use_medkit_cap;p_->native_guest_action_readonly=true;return true;
}
bool Endpoint::set_native_guest_action_readonly_host(const observer_control::Lease& lease,bool refresh_weapon){
    namespace na=native_guest_action;using Mode=Impl::ActionStage::ScopeMode;
    if(!lease.alive()||!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        p_->enter_scoped_action_host();
        auto& a=row.second.control->native_guest.managed_action;
        p_->clear_action_provider_stamps(a);a.scoped_channel=true;
        const auto ack=native_guest_role_current(lease);if(!ack||a.recovery)return false;
        a.scoped=Impl::ActionStage::ScopeStamp{Mode::readonly,na::Caps(refresh_weapon?na::refresh_weapon_cap:0),*ack,Clock::now(),{}};
        return true;
    }return false;
}
bool Endpoint::set_native_guest_action_host(const observer_control::Lease& lease,native_guest_action::Caps capabilities,bool independent_medicine,bool independent_ground){
    namespace na=native_guest_action;using Mode=Impl::ActionStage::ScopeMode;
    if(!lease.alive()||!p_->server||!p_->dropin||!p_->native_guest_role_host_enabled||!p_->local_control_address)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        p_->enter_scoped_action_host();
        auto& a=row.second.control->native_guest.managed_action;
        // Any failed revalidation immediately withdraws this lane's old
        // capability/provider stamps without discarding its real receipts.
        p_->clear_action_provider_stamps(a);a.scoped_channel=true;
        if((independent_ground&&!independent_medicine)||(capabilities&~na::weapon_caps))return false;
        const auto ack=native_guest_role_current(lease);if(!ack||a.recovery)return false;
        if(independent_medicine){
            constexpr na::Caps private_base=na::use_medkit_cap|na::refresh_weapon_cap;
            constexpr na::Caps ground_base=na::pickup_medkit_cap|na::pickup_bandage_cap|na::drop_medkit_cap|na::drop_bandage_cap|na::take_box_medkit_cap|na::take_box_bandage_cap|na::equip_pm_cap|na::holster_pm_cap;
            if(capabilities&~(private_base|(independent_ground?ground_base:0)))return false;
            auto party=native_guest_party_members();if(!party||(independent_ground&&party->size()<2))return false;
            bool matched=false;
            for(const auto& member:*party)if(member.lease.same_lifetime(lease)&&
               native_guest_role::same_owner(member.acknowledged.scope,ack->scope)&&member.acknowledged.solved.role==ack->solved.role)matched=true;
            if(!matched)return false;
            a.scoped=Impl::ActionStage::ScopeStamp{independent_ground?Mode::private_ground:Mode::private_medicine,capabilities,*ack,Clock::now(),std::move(*party)};
            if(!p_->action_private_current(row.first,row.second,Clock::now())){a.scoped.reset();return false;}
            return true;
        }
        if(!p_->action_physical_single(row.first,row.second))return false;
        a.scoped=Impl::ActionStage::ScopeStamp{capabilities?Mode::single:Mode::readonly,capabilities,*ack,Clock::now(),{}};
        return true;
    }return false;
}
bool Endpoint::set_native_guest_combat_host(const observer_control::Lease& lease,bool ready,bool flight_ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;
        a.combat_ready_at={};a.flight_ready=false;
        if(!ready)return true;
        if(!p_->action_shared_single_current(row.first,row.second,Clock::now())||a.recovery||!native_guest_only_party_member(lease))return false;
        a.combat_ready_at=Clock::now();a.flight_ready=flight_ready;return true;
    }return false;
}
bool Endpoint::set_native_guest_treatment_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.treatment_ready_at={};
        if(!ready)return true;
        if(!p_->action_medicine_current(row.first,row.second,Clock::now())||a.recovery||!native_guest_role_current(lease))return false;
        a.treatment_ready_at=Clock::now();return true;
    }return false;
}
// A fresh actual native provider stamp is local per-role, not a global
// capability inherited by another client. No item or amount is supplied.
bool Endpoint::set_native_guest_extended_supply_host(const observer_control::Lease& lease,std::uint8_t mask,bool allow_drop){
    if(mask>15||!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.extended_ready_at={};a.extended_ready_mask=0;a.extended_drop_ready=false;
        if(!mask)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&
            !p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.extended_ready_at=Clock::now();a.extended_ready_mask=mask;a.extended_drop_ready=allow_drop;return true;
    }return false;
}
bool Endpoint::set_native_guest_consumption_host(const observer_control::Lease& lease,std::uint8_t mask){
    if(mask>15||!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.consumption_ready_at={};a.consumption_ready_mask=0;
        if(!mask)return true;
        if(!p_->action_medicine_current(row.first,row.second,Clock::now())||a.recovery||!native_guest_role_current(lease))return false;
        a.consumption_ready_at=Clock::now();a.consumption_ready_mask=mask;return true;
    }return false;
}
// Two independent optional native providers, same exact lease/role checks.
// A stamp is not a request or proof of a later mutation; it expires quickly.
bool Endpoint::set_native_guest_jacket_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.jacket_ready_at={};
        if(!ready)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&!p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.jacket_ready_at=Clock::now();return true;
    }return false;
}
bool Endpoint::set_native_guest_expanded_boxes_host(const observer_control::Lease& lease,std::uint8_t mask){
    if(mask>15||!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.expanded_boxes_ready_at={};a.expanded_boxes_ready_mask=0;
        if(!mask)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&
            !p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.expanded_boxes_ready_at=Clock::now();a.expanded_boxes_ready_mask=mask;return true;
    }return false;
}
// A distinct actual passive outfit promotion provider; not the pickup
// readiness stamp and never a general native inventory/slot capability.
bool Endpoint::set_native_guest_jacket_drop_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.jacket_drop_ready_at={};
        if(!ready)return true;
        if(!p_->action_shared_single_current(row.first,row.second,Clock::now())||a.recovery||!native_guest_role_current(lease))return false;
        a.jacket_drop_ready_at=Clock::now();return true;
    }return false;
}
// Exact actual passive Echo pickup provider, independently stamped on the
// current managed owner; never a detector operating/equipped capability.
bool Endpoint::set_native_guest_echo_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.echo_ready_at={};
        if(!ready)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&!p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.echo_ready_at=Clock::now();return true;
    }return false;
}
// Independent exact native passive Echo promotion; never a pickup or a
// generalized equipment mutation or detector activation capability.
bool Endpoint::set_native_guest_echo_drop_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.echo_drop_ready_at={};
        if(!ready)return true;
        if(!p_->action_shared_single_current(row.first,row.second,Clock::now())||a.recovery||!native_guest_role_current(lease))return false;
        a.echo_drop_ready_at=Clock::now();return true;
    }return false;
}
bool Endpoint::set_native_guest_echo_active_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.echo_active_ready_at={};
        if(!ready)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&!p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.echo_active_ready_at=Clock::now();return true;
    }return false;
}
// Distinct one-unit passive original artefact source. A stamp is not a
// pickup or a belt/effect grant, and never applies to another native owner.
bool Endpoint::set_native_guest_medusa_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.medusa_ready_at={};
        if(!ready)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&!p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.medusa_ready_at=Clock::now();return true;
    }return false;
}
bool Endpoint::set_native_guest_jacket_active_host(const observer_control::Lease& lease,bool ready){
    if(!lease.alive()||!p_->server)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;a.jacket_active_ready_at={};
        if(!ready)return true;
        if((!p_->action_shared_single_current(row.first,row.second,Clock::now())&&!p_->action_ground_current(row.first,row.second,Clock::now()))||a.recovery||!native_guest_role_current(lease))return false;
        a.jacket_active_ready_at=Clock::now();return true;
    }return false;
}
bool Endpoint::subscribe_native_guest_action(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    const auto now=Clock::now();auto role=native_guest_role_view(verified,local,grant,owner);
    if(!role||!p_->remote||p_->native_guest_role_ack!=role->sequence)return false;
    if(p_->native_guest_action_ordinal||p_->native_guest_action_outstanding)return true;
    const auto& prior=p_->native_guest_action_response;
    const bool idle=prior&&prior->value.status==na::Status::idle;
    const bool settled=idle&&(prior->jacket_active||p_->native_guest_action_upgrade_attempts>=30);
    const auto last=p_->native_guest_action_subscribed_at;
    if(last!=Clock::time_point{}&&now>=last&&now-last<std::chrono::milliseconds(idle?1000:500))return true;
    role->op=nr::Op::acknowledge;
    // A preferred subscription can cross an ACK gap. Before the first
    // action, retry only read-only newer vocabularies after older idle
    // fallback, at most three rounds of nine. No mutation is reissued.
    const auto attempts=p_->native_guest_action_subscribe_attempts;
    const auto verb=settled?na::current_subscription(*prior):idle?na::jacket_active_upgrade_candidate(*prior,p_->native_guest_action_upgrade_attempts):na::jacket_active_candidate(attempts);
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,na::wire::encode(na::Request{*role,verb,0})))return false;
    p_->native_guest_action_subscribed_at=now;
    if(idle){if(!settled)++p_->native_guest_action_upgrade_attempts;}
    else if(attempts<na::jacket_active_last_attempt)++p_->native_guest_action_subscribe_attempts;
    return true;
}
std::optional<native_guest_action::Outcome> Endpoint::native_guest_action_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner)const{
    namespace na=native_guest_action;
    const auto now=Clock::now();const auto role=native_guest_role_view(verified,local,grant,owner);
    const auto& response=p_->native_guest_action_response;
    if(!role||!response||!p_->action_guest_owns(response->ack,now))return {};
    // Do not allow speculative retries after timeout. A mutation might
    // already be committed; only its matching receipt/new role clears it.
    if(p_->native_guest_action_outstanding){
        // A stock world drop can need its native ALife/Level appearance
        // witness for up to eight seconds. Waiting is not a new request.
        const auto verb=p_->native_guest_action_outstanding->verb;
        const auto limit=na::world_verb(verb)?std::chrono::seconds(10):std::chrono::seconds(3);
        return na::Outcome{now-p_->native_guest_action_sent<limit?na::Status::waiting:na::Status::recovery};
    }
    auto value=response->value;
    if(p_->action_dialogue_blocks_guest()){value.capabilities=0;value.extended_mask=0;value.consume_mask=0;value.jacket_pickup_available=false;value.box_mask=0;value.jacket_drop_available=false;value.echo_pickup_available=false;value.echo_drop_available=false;value.echo_activation_available=false;value.medusa_pickup_available=false;value.jacket_activation_available=false;} // historical state remains visible; no stale action hints during E/choice
    return value;
}
bool Endpoint::submit_native_guest_action(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant,const native_guest_role::LocalSource& owner,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    const auto now=Clock::now();auto role=native_guest_role_view(verified,local,grant,owner);
    const auto view=native_guest_action_view(verified,local,grant,owner);
    if(!role||p_->native_guest_role_ack!=role->sequence||!view||view->status==na::Status::recovery||!p_->remote||!na::action_available(verb,*view)||!na::weapon_available(verb,*view)||!na::bandage_available(verb,*view)||!na::extended_available(verb,*view)||
       p_->sleep_blocks_guest()||p_->action_dialogue_blocks_guest()||p_->native_guest_action_outstanding||p_->native_guest_action_ordinal==UINT32_MAX||
       (p_->native_guest_action_ordinal&&now-p_->native_guest_action_sent<std::chrono::milliseconds(150))||!probe_control_room(p_->remote))return false;
    role->op=nr::Op::acknowledge;const na::Request req{*role,verb,p_->native_guest_action_ordinal+1};
    if(!send_bytes(p_->remote,na::wire::encode(req)))return false;
    p_->native_guest_action_ordinal=req.ordinal;p_->native_guest_action_outstanding=req;p_->native_guest_action_sent=now;return true;
}
bool Endpoint::handle_native_guest_action(const observer_control::Lease& lease,const std::function<native_guest_action::Outcome(const native_guest_action::Accepted&)>& handle){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    if(!lease.alive()||!handle)return false;
    std::optional<na::Request> request;std::uint64_t received{};bool flight=false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        const auto now=Clock::now();const auto ack=p_->action_host_ack(row.first,row.second,now);
        auto& a=row.second.control->native_guest.managed_action;
        if(!ack||!a.subscribed||a.handling||a.response)return false;
        p_->action_expire(a,now);if(!a.pending||!probe_control_room(row.first,na::wire::receipt_size(a.supply_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol,a.consumption_protocol,a.gear_protocol,a.expanded_boxes_protocol,a.jacket_drop_protocol,a.echo_protocol,a.echo_drop_protocol,a.echo_active_protocol,a.medusa_protocol,a.jacket_active_protocol)))return false;
        if(!na::subscription(a.pending->verb)&&!p_->action_verb_current(row.first,row.second,now,a.pending->verb)){
            a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;
        }
        if(na::combat_verb(a.pending->verb)&&(!p_->action_combat_current(row.first,row.second,now)||!a.combat_protocol)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(a.pending->verb==na::Verb::fire_pm_flight&&(!a.flight_protocol||!a.flight_ready)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::bandage_treatment(a.pending->verb)&&(!p_->action_treatment_current(row.first,row.second,now)||!a.treatment_protocol)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::extended_verb(a.pending->verb)&&(!(p_->action_extended_mask(row.first,row.second,now)&na::extended_bit(a.pending->verb))||(na::extended_drop(a.pending->verb)&&!a.extended_drop_ready))){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::consume_verb(a.pending->verb)&&!(p_->action_consumption_mask(row.first,row.second,now)&na::consume_bit(a.pending->verb))){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::jacket_verb(a.pending->verb)&&!p_->action_jacket_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::expanded_box_verb(a.pending->verb)&&!(p_->action_expanded_boxes_mask(row.first,row.second,now)&na::expanded_box_bit(a.pending->verb))){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::jacket_drop_verb(a.pending->verb)&&!p_->action_jacket_drop_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::echo_verb(a.pending->verb)&&!p_->action_echo_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::echo_drop_verb(a.pending->verb)&&!p_->action_echo_drop_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::echo_active_verb(a.pending->verb)&&!p_->action_echo_active_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(na::medusa_verb(a.pending->verb)&&!p_->action_medusa_current(row.first,row.second,now)){a.response=std::make_pair(a.pending->ordinal,na::Outcome{na::Status::denied});a.pending.reset();return false;}
        if(!na::subscription(a.pending->verb)&&(a.recovery||p_->sleep_blocks_host(row.second)||p_->action_dialogue_blocks_host(row.second))){
            // No mutation or new owner callback after another lane has held
            // shared state, or an earlier effect has become unresolved.
            a.response=std::make_pair(a.pending->ordinal,na::Outcome{a.recovery?na::Status::recovery:na::Status::denied});a.pending.reset();return false;
        }
        if(!nr::follows(a.pending->ack.scope,ack->scope)||a.pending->ack.solved.role!=ack->solved.role||a.pending->ack.sequence>ack->sequence)return false;
        request=a.pending;flight=request->verb==na::Verb::fire_pm_flight&&a.flight_protocol&&a.flight_ready;a.pending.reset();a.handling=true;received=Impl::millis(a.received);break;
    }
    if(!request)return false;
    const na::Accepted accepted(lease,*request,received,flight);na::Outcome value{na::Status::stale};
    if(accepted.live(Impl::millis(Clock::now()))){try{value=handle(accepted);}catch(...){value={na::Status::recovery};}}
    const bool deferred=value.status==na::Status::pending&&!na::subscription(request->verb)&&!na::combat_verb(request->verb)&&!na::echo_active_verb(request->verb)&&!na::jacket_active_verb(request->verb)&&!value.inventory_known&&!value.medkits&&!value.bandages&&!value.bandages_known&&!value.weapon.known&&!value.native_discharge&&!value.native_bandage_before&&!value.native_discharge_flight&&!value.extended.known&&!value.extended_mask&&!value.native_extended_code&&!value.native_extended_before&&!value.metabolism&&!value.metabolic_health&&!value.consume_mask&&!value.native_consumed_code&&!value.native_consumed_before&&!value.jacket_known&&!value.jacket_carried&&!value.jacket_pickup_available&&!value.native_jacket_pickup&&!value.box_mask&&!value.native_box_code&&!value.native_box_before&&!value.jacket_drop_available&&!value.native_jacket_drop&&!value.echo_known&&!value.echo_carried&&!value.echo_pickup_available&&!value.native_echo_pickup&&!value.echo_drop_available&&!value.native_echo_drop&&!value.echo_active&&!value.echo_activation_available&&!value.native_echo_activate&&!value.native_echo_deactivate&&!value.medusa_known&&!value.medusa_carried&&!value.medusa_pickup_available&&!value.native_medusa_pickup&&!value.jacket_active&&!value.jacket_activation_available&&!value.native_jacket_activate&&!value.native_jacket_deactivate&&na::valid(value.weapon)&&na::valid(value.extended);
    if(!deferred&&(!na::matches_verb(request->verb,value)||(value.native_discharge_flight&&!accepted.allows_flight())))value={na::Status::recovery};
    // The effect can synchronously close/reload the world. Receipt is only
    // returned to that exact still-current owner, never a successor socket.
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        // An already executed synchronous effect is a historical fact. A
        // brief issued ACK gap cannot erase it from this same live role.
        const auto now=Clock::now();const auto ack=p_->action_host_retained_ack(row.first,row.second,now);
        auto& a=row.second.control->native_guest.managed_action;
        if(a.handling&&a.seen==request->ordinal){
            const bool exact=ack&&nr::follows(request->ack.scope,ack->scope)&&request->ack.solved.role==ack->solved.role&&
                request->ack.sequence<=ack->sequence&&request->ack.solved.step<=ack->solved.step;
            if(deferred&&exact){a.deferred=*request;break;} // exact asynchronous native operation, never rerun begin
            a.handling=false;
            if(exact&&!deferred){
                if(request->verb==na::Verb::subscribe&&value.status==na::Status::idle)a.initial=value;
                if(na::combat_verb(request->verb)&&value.status==na::Status::applied){
                    if(value.native_discharge<=a.discharge_highwater)value={na::Status::recovery};
                    else a.discharge_highwater=value.native_discharge;
                }
                a.recovery=a.recovery||(!na::subscription(request->verb)&&value.status==na::Status::recovery);
                a.response=std::make_pair(request->ordinal,value);
            }
        }break;
    }
    return true;
}

bool Endpoint::complete_native_guest_action(const observer_control::Lease& lease,native_guest_action::Outcome value){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    if(!lease.alive()||!na::valid(value)||value.status==na::Status::idle)return false;
    for(auto& row:p_->probes)if(row.second.control&&row.second.control->lease.same_lifetime(lease)){
        auto& a=row.second.control->native_guest.managed_action;
        if(!a.handling||!a.deferred||na::subscription(a.deferred->verb)||na::combat_verb(a.deferred->verb)||a.response||a.seen!=a.deferred->ordinal||!na::matches_verb(a.deferred->verb,value))return false;
        const auto ack=p_->action_host_retained_ack(row.first,row.second,Clock::now());
        if(!ack||!nr::follows(a.deferred->ack.scope,ack->scope)||a.deferred->ack.solved.role!=ack->solved.role||
           a.deferred->ack.sequence>ack->sequence||a.deferred->ack.solved.step>ack->solved.step)return false;
        a.recovery=a.recovery||value.status==na::Status::recovery;
        a.response=std::make_pair(a.deferred->ordinal,value);a.deferred.reset();a.handling=false;return true;
    }return false;
}

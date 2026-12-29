bool Endpoint::stamp_checkpoint_native_inventory_host(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease,const native_guest_action::Outcome& actual_idle,std::uint64_t box_edition){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease);
        if(!row)return false;
        auto& inv=row->inventory;inv.stamp.reset();
        const auto ack=p_->checkpoint_inventory_host_ack(*row,Clock::now());const auto value=ri::project(actual_idle);
        if(!ack||!value||actual_idle.status!=na::Status::idle||!value->inventory_known||inv.recovery||p_->native_party_sleep_active()||ri::source_ready(*value)!=bool(box_edition))return false;
        inv.stamp=Impl::CheckpointInventoryPeer::Stamp{*ack,*value,Clock::now(),box_edition};return true;
    }catch(...){return false;}
}
bool Endpoint::handle_checkpoint_native_inventory(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease,const std::function<native_guest_action::Outcome(const native_guest_action::Accepted&)>& handle){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    try{
        if(!handle)return false;
        auto* row=p_->checkpoint_inventory_owner(receipt,lease);
        if(!row)return false;
        auto& inv=row->inventory;if(!inv.pending||inv.inflight||inv.response)return false;
        const auto now=Clock::now();const auto pending=*inv.pending;const auto& req=*pending.frame.intent;
        inv.pending.reset();
        // Recheck actual owner-frame readiness. No repeated begin, even
        // when the role or inventory stamp changed since packet arrival.
        if(!p_->checkpoint_inventory_stamp_current(*row,now)||now<pending.at||
           (req.ordinal&&req.verb!=na::Verb::refresh_weapon&&(p_->checkpoint_dialogue_blocks_inventory(*row,now)||(p_->checkpoint_load_vote_blocks(*row)||p_->checkpoint_sleep_blocks(*row))||row->gift.busy()))||
           now-pending.at>=std::chrono::milliseconds(na::request_ttl_ms(req.verb))||
           (req.ordinal&&ri::source_action(req.verb)&&(!pending.box_edition||inv.stamp->box_edition!=pending.box_edition))||
           (req.ordinal&&(!ri::available(req.verb,inv.stamp->value)||
            (req.verb!=na::Verb::refresh_weapon&&!ri::same_bag(pending.before,inv.stamp->value))))){
            inv.response=Impl::CheckpointInventoryPeer::Completed{pending,na::Outcome{na::Status::denied}};
            return false;
        }
        inv.inflight=pending;
        // Only this exact owner callback consumes the same accepted token
        // type as ordinary OV11; network receive never executes stock code.
        const na::Accepted accepted(lease,req,Impl::millis(pending.at),
            req.verb==na::Verb::fire_pm_flight&&(inv.stamp->value.capabilities&na::flight_pm_cap));
        na::Outcome actual{na::Status::stale};
        try{if(accepted.live(Impl::millis(Clock::now())))actual=handle(accepted);}catch(...){actual={na::Status::recovery};}
        row=p_->checkpoint_inventory_owner(receipt,lease,false);if(!row||!row->inventory.inflight||
           row->inventory.inflight->frame.serial!=pending.frame.serial)return false;
        if(actual.status==na::Status::pending){
            // Only reviewed asynchronous native debit/pickup may defer.
            // There is no applied marker or inventory value in this phase.
            auto empty=actual;empty.status=na::Status::denied;
            // Compare the entire canonical receipt shape to the empty
            // denial, not a few known fields which a new provider could
            // accidentally populate. The exact owner keeps the intent and
            // later settles the original serial/ordinal only once.
            if(ri::deferred(req.verb)&&ri::restricted(empty)){
                const auto observed=na::wire::encode(ri::receipt(req.ack,req.ordinal,empty));
                const auto expected=na::wire::encode(ri::receipt(req.ack,req.ordinal,{na::Status::denied}));
                if(!expected.empty()&&observed==expected)return true;
            }
            actual={na::Status::recovery};
        }
        return complete_checkpoint_native_inventory(receipt,lease,actual);
    }catch(...){return false;}
}
bool Endpoint::complete_checkpoint_native_inventory(const checkpoint_transfer::NativeReceipt& receipt,
        const observer_control::Lease& lease,const native_guest_action::Outcome& actual){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    try{
        auto* row=p_->checkpoint_inventory_owner(receipt,lease,false);
        if(!row||!row->inventory.inflight||row->inventory.response)return false;
        auto& inv=row->inventory;const auto pending=*inv.inflight;
        const auto ack=p_->checkpoint_inventory_host_ack(*row,Clock::now(),false);if(!ack)return false;
        const auto value=ri::project(actual);
        auto result=value&&(!value->native_discharge||value->native_discharge>inv.last_discharge)&&ri::follows(*pending.frame.intent,ri::receipt(*ack,pending.frame.intent->ordinal,*value),pending.before)?
            *value:na::Outcome{na::Status::recovery};
        if(result.native_discharge)inv.last_discharge=result.native_discharge;
        inv.recovery=inv.recovery||result.status==na::Status::recovery;
        inv.response=Impl::CheckpointInventoryPeer::Completed{pending,std::move(result)};inv.inflight.reset();return true;
    }catch(...){return false;}
}
bool Endpoint::subscribe_checkpoint_native_inventory(const native_guest_role::LocalSource& owner){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    try{
        if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt())return false;
        const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||!p_->checkpoint_selected||!p_->remote)return false;
        auto& inv=p_->checkpoint_motion_guest->inventory;
        if(inv.pending)return true; // one signed read-only refresh between completed actual actions
        if(inv.sent==UINT64_MAX||(inv.sent_at!=Clock::time_point{}&&now-inv.sent_at<ri::subscription_period))return false;
        ri::Frame packet{ri::Op::intent,p_->checkpoint_selected->offer.token,ack->scope.token,p_->checkpoint_native.request_serial,inv.sent+1,0};
        packet.intent=na::Request{*ack,na::Verb::subscribe,0};bool sent=false;
        if(!p_->checkpoint_inventory_send(p_->remote,*grant,packet,sent)||!sent)return false;
        ++inv.sent;inv.pending=packet;inv.sent_at=now;return true;
    }catch(...){return false;}
}
std::optional<native_guest_action::Outcome> Endpoint::checkpoint_native_inventory_view(const native_guest_role::LocalSource& owner)const{
    namespace na=native_guest_action;
    const auto now=Clock::now();
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt()||
       !p_->checkpoint_inventory_guest_ack(now))return {};
    const auto& inv=p_->checkpoint_motion_guest->inventory;
    if(inv.pending&&!inv.ordinal&&!inv.reply)return {}; // no unsupported wait label before actual inventory
    if(inv.pending&&!inv.pending->intent->ordinal&&inv.reply&&inv.reply->value.inventory_known&&now>=inv.sent_at&&now-inv.sent_at<std::chrono::seconds(3)){
        // Retain known display counts during a periodic read. No capability
        // or former mutation marker may become a new action permission.
        auto value=inv.reply->value;value.status=na::Status::idle;value.capabilities=0;
        value.box_mask=value.native_box_code=value.native_box_before=0;
        value.repair_quote.reset();value.native_repair_paid.reset();value.repair_money_after=0;
        value.box_weapon_available=value.box_ammo_available=false;
        value.box_weapon_section=value.native_box_weapon_section=native_weapon::Section::none;value.box_ammo_type=native_weapon::Ammo::none;value.box_ammo_count=0;
        value.consume_mask=value.native_consumed_code=value.native_consumed_before=0;
        value.extended_mask=value.native_extended_code=value.native_extended_before=0;
        value.native_bandage_before=0;
        value.jacket_activation_available=value.native_jacket_activate=value.native_jacket_deactivate=false;
        value.jacket_pickup_available=value.native_jacket_pickup=false;
        value.jacket_drop_available=value.echo_drop_available=value.native_jacket_drop=value.native_echo_drop=false;
        value.echo_activation_available=value.echo_pickup_available=value.medusa_pickup_available=value.medusa_belt_available=false;
        value.native_echo_activate=value.native_echo_deactivate=value.native_echo_pickup=value.native_medusa_pickup=value.native_medusa_belt=value.native_medusa_unbelt=false;
        value.weapon_pickup_available=value.weapon_cycle_available=value.native_weapon_pickup=value.native_weapon_cycle=false;
        value.weapon_mode_available=value.native_weapon_mode=false;
        value.shared_quest_pickup_available=value.native_shared_quest_pickup=false;
        value.ammo_pickup_available=false;value.native_ammo_pickup=native_weapon::Ammo::none;value.native_ammo_count=0;
        value.native_discharge=0;value.native_discharge_flight=false;
        return na::valid(value)?std::optional<na::Outcome>{value}:std::nullopt;
    }
    if(inv.pending)return na::Outcome{now-inv.sent_at<(na::world_verb(inv.pending->intent->verb)||(inv.pending->intent->verb==na::Verb::pickup_weapon||inv.pending->intent->verb==na::Verb::pickup_ammo)?
        std::chrono::seconds(10):std::chrono::seconds(3))?na::Status::waiting:na::Status::recovery};
    return inv.reply&&(inv.ordinal||inv.reply->value.inventory_known)?std::optional<na::Outcome>{inv.reply->value}:std::nullopt;
}
std::optional<native_guest_action::Outcome> Endpoint::checkpoint_native_inventory_hud_view(const native_guest_role::LocalSource& owner)const{
    namespace na=native_guest_action;namespace nr=native_guest_role;
    const auto now=Clock::now();
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt())return {};
    const auto ack=p_->checkpoint_inventory_guest_ack(now);if(!ack)return {};
    const auto& inv=p_->checkpoint_motion_guest->inventory;
    // Do not display a cached inventory from a mutation or a stalled read.
    // A signed ordinal-zero observation may only be retained within its own
    // original arrival deadline, not the longer inventory UI count window.
    if(!inv.reply||!inv.received||(inv.pending&&(!inv.pending->intent||inv.pending->intent->ordinal))||
       inv.received_at==Clock::time_point{}||now<inv.received_at||now-inv.received_at>=std::chrono::milliseconds(1500)||
       !nr::follows(inv.reply->ack.scope,ack->scope)||inv.reply->ack.sequence>ack->sequence||
       inv.reply->ack.solved.role!=ack->solved.role||inv.reply->ack.solved.step>ack->solved.step)return {};
    const auto& value=inv.reply->value;
    if((value.status!=na::Status::idle&&value.status!=na::Status::applied)||!na::valid(value)||
       !value.metabolism||!value.inventory_known||!value.weapon.known)return {};
    return value; // display-only, never an action permission
}
std::optional<native_guest_action::WeaponState> Endpoint::checkpoint_native_inventory_optic_view(const native_guest_role::LocalSource& owner)const{
    namespace na=native_guest_action;namespace nr=native_guest_role;
    const auto now=Clock::now();
    if(!p_->checkpoint_motion_guest||!p_->checkpoint_motion_guest->owner.same(owner)||!checkpoint_native_guest_receipt())return {};
    const auto ack=p_->checkpoint_inventory_guest_ack(now);if(!ack)return {};
    const auto& inv=p_->checkpoint_motion_guest->inventory;
    // Display-count fallback has a longer wait window. It must not mint a
    // fresh held item. A read-only subscription may retain the last actual
    // receipt briefly; an unsettled mutation may not.
    if(!inv.reply||!inv.received||(inv.pending&&(!inv.pending->intent||inv.pending->intent->ordinal))||
       inv.received_at==Clock::time_point{}||now<inv.received_at||now-inv.received_at>=std::chrono::milliseconds(1500)||
       !nr::follows(inv.reply->ack.scope,ack->scope)||inv.reply->ack.sequence>ack->sequence||
       inv.reply->ack.solved.role!=ack->solved.role||inv.reply->ack.solved.step>ack->solved.step)return {};
    const auto& value=inv.reply->value;
    if((value.status!=na::Status::idle&&value.status!=na::Status::applied)||!na::valid(value)||
       !value.inventory_known||value.echo_active||!value.weapon.known||!value.weapon.present||!value.weapon.hand)return {};
    return value.weapon; // local perspective only; no action permission
}
std::optional<remote_native_held_hud::Held> Endpoint::checkpoint_native_inventory_idle_hud_view(const native_guest_role::LocalSource& owner)const{
    const auto held=checkpoint_native_inventory_optic_view(owner);
    if(!held)return {};
    const auto& source=*p_->checkpoint_motion_guest;
    const auto& value=source.inventory.reply->value;
    // Unworn original default is directly certified by OI. For worn arms
    // require the independent fresh OH image from a read after any actual
    // player mutation dispatch, never a profile guess or a previous edition.
    if(!value.jacket_active){
        const auto now=Clock::now();const auto ack=p_->checkpoint_inventory_guest_ack(now);
        const auto& action=source.inventory.held_action;
        const auto* cue=ack&&action&&remote_native_held_hud::current(*action,*ack,*held,now)?&*action:nullptr;
        return remote_native_held_hud::project(value,nullptr,cue);
    }
    if(source.bag_edition.reply_basis<=source.inventory.idle_hud_bag_fence)return {};
    const auto bag=checkpoint_native_bag_view(owner);
    return bag?remote_native_held_hud::project(value,&bag->image):std::nullopt;
}
bool Endpoint::submit_checkpoint_native_inventory(const native_guest_role::LocalSource& owner,native_guest_action::Verb verb){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    try{
        if(verb==na::Verb::subscribe||!ri::supported(verb))return false;
        const auto view=checkpoint_native_inventory_view(owner);
        if(!view||!ri::available(verb,*view)||!p_->checkpoint_selected)return false;
        auto& inv=p_->checkpoint_motion_guest->inventory;const auto now=Clock::now();
        const auto ack=p_->checkpoint_inventory_guest_ack(now);const auto* grant=p_->checkpoint_guest_grant();
        if(!ack||!grant||inv.pending||!inv.reply||!inv.received||inv.received_at==Clock::time_point{}||inv.sent==UINT64_MAX||inv.ordinal==UINT32_MAX||
           (verb!=na::Verb::refresh_weapon&&(p_->checkpoint_dialogue_blocks_inventory_guest(now)||(p_->checkpoint_load_vote_blocks_guest()||p_->checkpoint_sleep_blocks_guest())||p_->checkpoint_motion_guest->gift.busy()))||
           (inv.ordinal&&(now<inv.action_sent_at||now-inv.action_sent_at<std::chrono::milliseconds(150))))return false;
        ri::Frame packet{ri::Op::intent,p_->checkpoint_selected->offer.token,ack->scope.token,p_->checkpoint_native.request_serial,inv.sent+1,inv.received};
        packet.intent=na::Request{*ack,verb,inv.ordinal+1};bool sent=false;
        if(!p_->checkpoint_inventory_send(p_->remote,*grant,packet,sent)||!sent)return false;
        // Only a genuinely sent action advances the worn-presentation fence.
        inv.idle_hud_bag_fence=p_->checkpoint_motion_guest->bag_edition.sent;inv.held_action.reset();
        ++inv.sent;++inv.ordinal;inv.pending=packet;inv.sent_at=inv.action_sent_at=now;return true;
    }catch(...){return false;}
}

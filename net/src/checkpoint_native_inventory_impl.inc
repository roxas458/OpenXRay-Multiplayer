std::optional<native_guest_role::Frame> checkpoint_inventory_host_ack(const CheckpointPeer& row,Clock::time_point now,bool fresh=true)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    if(!row.control.lane||!row.pending_link||!row.pending_link->armed||!row.selected||
       row.phase!=checkpoint_transfer::Phase::complete||row.load.held()||!checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now))return {};
    const auto& lane=*row.control.lane;
    const auto* grant=checkpoint_host_grant(row);
    if(!grant||!observer_action::same(grant->binding(),lane.member)||!row.pending_link->armed->same_lifetime(lane.lease)||
       !lane.acknowledged||now<lane.ack_at||now<lane.acknowledged->at||
       (fresh&&!rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at))||
       !(lane.acknowledged->frame.scope.token==lane.lease.offer().token)||!nr::follows(lane.acknowledged->frame.scope,lane.scope)||
       lane.acknowledged->frame.solved.role!=lane.solved.role)return {};
    auto ack=lane.acknowledged->frame;ack.op=nr::Op::acknowledge;
    return nr::valid(ack)?std::optional<native_guest_role::Frame>{ack}:std::nullopt;
}
std::optional<native_guest_role::Frame> checkpoint_inventory_guest_ack(Clock::time_point now,bool installed_current=true,bool fresh=true)const{
    namespace nr=native_guest_role;namespace rm=remote_native_motion;
    if(!checkpoint_motion_guest||!checkpoint_motion_guest_open(now)||!checkpoint_selected||!checkpoint_guest_grant()||checkpoint_load.held())return {};
    const auto& local=*checkpoint_motion_guest;
    if(!local.feedback||!local.acknowledged||now<local.ack_at||(fresh&&now-local.ack_at>=rm::source_ttl)||
       (installed_current&&!rm::same(*local.feedback,*local.acknowledged)))return {};
    auto ack=local.acknowledged->grant;ack.op=nr::Op::acknowledge;
    return nr::valid(ack)?std::optional<native_guest_role::Frame>{ack}:std::nullopt;
}
// Only classify an already authenticated packet. No new role, ACK or
// permission can originate here, and all per-lane authority checks stay
// in the provider/owner endpoints. A lagged request may only be settled.
remote_native_motion::AckDisposition checkpoint_ordered_ack(const CheckpointPeer& row,const native_guest_role::Frame& wanted,
        const std::optional<native_guest_role::Frame>& current,Clock::time_point now)const{
    namespace rm=remote_native_motion;namespace nr=native_guest_role;
    if(row.phase!=checkpoint_transfer::Phase::complete||!row.selected||row.load.held()||
       !row.control.lane||!row.pending_link||!row.pending_link->armed||
       !checkpoint_motion_host_open(row,now)||!checkpoint_pending_link_open(row,now)||!checkpoint_actor_row_open(row,now))return rm::AckDisposition::invalid;
    const auto& lane=*row.control.lane;const auto* grant=checkpoint_host_grant(row);
    if(!grant||!observer_action::same(grant->binding(),lane.member)||!row.pending_link->armed->same_lifetime(lane.lease)||
       wanted.scope.identity.member!=lane.member.player())return rm::AckDisposition::invalid;
    return rm::ordered_ack(wanted,current,lane.scope,lane.solved,lane.first_issued_sequence,lane.feedback_sequence,
        lane.acknowledged?lane.acknowledged->frame.sequence:0,lane.issued,now);
}
bool checkpoint_inventory_stamp_current(const CheckpointPeer& row,Clock::time_point now)const{
    namespace ri=remote_native_inventory;namespace nr=native_guest_role;
    const auto& inv=row.inventory;
    if(!inv.stamp||inv.recovery||native_party_sleep_active()||now<inv.stamp->at||now-inv.stamp->at>=ri::provider_ttl)return false;
    const auto ack=checkpoint_inventory_host_ack(row,now);
    return ack&&nr::follows(inv.stamp->ack.scope,ack->scope)&&inv.stamp->ack.sequence<=ack->sequence&&
        inv.stamp->ack.solved.role==ack->solved.role&&inv.stamp->ack.solved.step<=ack->solved.step;
}
bool checkpoint_inventory_send(ENetPeer* peer,const remote_member_auth::Grant& grant,remote_native_inventory::Frame packet,bool& sent){
    namespace ri=remote_native_inventory;namespace ra=remote_member_auth;sent=false;
    const auto body=ri::wire::payload(packet);
    if(!peer||body.empty())return false;
    if(!bulk_room(peer,body.size()+32))return true; // bounded reliable control room, retain exact outcome
    const auto tag=grant.sign(ri::host_to_guest(packet.op)?ra::Direction::host_to_guest:ra::Direction::guest_to_host,
        packet.serial,body.data(),body.size());
    if(!tag)return false;packet.tag=*tag;
    if(!send_bytes(peer,ri::wire::encode(packet),0))return false;
    sent=true;return true;
}
bool checkpoint_inventory_verify(const remote_member_auth::Grant& grant,const remote_native_inventory::Frame& packet,bool host_side)const{
    namespace ri=remote_native_inventory;namespace ra=remote_member_auth;
    if(ri::host_to_guest(packet.op)==host_side)return false;
    const auto body=ri::wire::payload(packet);
    return !body.empty()&&grant.verify(host_side?ra::Direction::guest_to_host:ra::Direction::host_to_guest,
        packet.serial,body.data(),body.size(),packet.tag);
}
// Called by actual native owner API only; no packet decoder may call it.
CheckpointPeer* checkpoint_inventory_owner(const checkpoint_transfer::NativeReceipt& receipt,const observer_control::Lease& lease,bool fresh=true){
    if(receipt.side()!=checkpoint_transfer::NativeSide::host||!receipt.live()||!lease.alive()||
       !receipt.link_lifetime().same(lease.control_lifetime())||!remote_native_motion::matched_offer(receipt.offer(),lease.offer()))return nullptr;
    for(auto& row:checkpoint_peers){
        auto& current=row.second;
        if(!current.control.lane||!current.control.lane->lease.same_lifetime(lease))continue;
        const auto* grant=checkpoint_host_grant(current);
        if(!grant||!current.selected||!bootstrap::same(current.selected->offer,receipt.offer())||current.selected->digest!=receipt.digest()||
           current.selected->content!=receipt.content_digest()||!observer_action::same(grant->binding(),receipt.member())||
           !current.link.mark().same(receipt.link_lifetime())||!current.native.owner.same(receipt.owner_lifetime())||
           current.native.request_serial!=receipt.request_serial()||!checkpoint_inventory_host_ack(current,Clock::now(),fresh))return nullptr;
        return &current;
    }
    return nullptr;
}
bool checkpoint_inventory_host_frame(CheckpointPeer& row,const remote_native_inventory::Frame& packet,Clock::time_point now){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;namespace nr=native_guest_role;
    const auto* grant=checkpoint_host_grant(row);const auto ack=checkpoint_inventory_host_ack(row,now);
    if(!grant||!row.selected||packet.op!=ri::Op::intent||!(packet.checkpoint==row.selected->offer.token)||packet.request!=row.native.request_serial||!checkpoint_inventory_verify(*grant,packet,true))return false;
    auto& inv=row.inventory;const auto& req=*packet.intent;
    const auto proof=checkpoint_ordered_ack(row,req.ack,ack,now);
    if(proof==remote_native_motion::AckDisposition::invalid||inv.received==UINT64_MAX||
       packet.serial!=inv.received+1||req.ack.scope.identity.member!=grant->binding().player())return false;
    if(inv.pending||inv.inflight||inv.response)return false;
    if(req.ordinal){if(inv.seen==UINT32_MAX||req.ordinal!=inv.seen+1)return false;inv.seen=req.ordinal;}
    // A signed zero-ordinal read-only subscription may refresh a completed
    // bag after an external host gift; it never resets or advances seen.
    inv.received=packet.serial;
    CheckpointInventoryPeer::Pending p{packet,inv.published.value_or(na::Outcome{}),now,inv.published_box_edition};
    // A valid signed but stale request is only a definite no-effect outcome.
    // The local native provider is never invoked by this receive function.
    if(proof!=remote_native_motion::AckDisposition::fresh||!ack||!na::same_ack(req.ack,*ack)||!checkpoint_inventory_stamp_current(row,now)||
       (req.ordinal&&req.verb!=na::Verb::refresh_weapon&&(checkpoint_dialogue_blocks_inventory(row,now)||(checkpoint_load_vote_blocks(row)||checkpoint_sleep_blocks(row))))||
       (req.ordinal&&req.verb!=na::Verb::refresh_weapon&&row.gift.busy())||
       (req.ordinal&&ri::source_action(req.verb)&&(!p.box_edition||inv.stamp->box_edition!=p.box_edition))||
       (req.ordinal&&(!inv.published||packet.basis!=inv.sent||!ri::available(req.verb,*inv.published)||
          !ri::available(req.verb,inv.stamp->value)||(req.verb!=na::Verb::refresh_weapon&&!ri::same_bag(*inv.published,inv.stamp->value))))){
        inv.response=CheckpointInventoryPeer::Completed{std::move(p),na::Outcome{inv.recovery?na::Status::recovery:na::Status::denied}};
        return true;
    }
    inv.pending=std::move(p);return true;
}
bool checkpoint_inventory_guest_frame(const remote_native_inventory::Frame& packet,Clock::time_point now){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;
    const auto* grant=checkpoint_guest_grant();const auto ack=checkpoint_inventory_guest_ack(now,false,false);
    if(!grant||!ack||!checkpoint_selected||packet.op!=ri::Op::receipt||!(packet.checkpoint==checkpoint_selected->offer.token)||
       !(packet.native==ack->scope.token)||packet.request!=checkpoint_native.request_serial||!checkpoint_inventory_verify(*grant,packet,false))return false;
    auto& inventory=checkpoint_motion_guest->inventory;
    if(!inventory.pending||inventory.received==UINT64_MAX||packet.serial!=inventory.received+1||
       packet.basis!=inventory.pending->serial||packet.result->ack.scope.identity.member!=grant->binding().player()||
       !native_guest_role::follows(packet.result->ack.scope,ack->scope)||packet.result->ack.sequence>ack->sequence||
       (packet.result->value.native_discharge&&packet.result->value.native_discharge<=inventory.last_discharge)||
       !ri::follows(*inventory.pending->intent,*packet.result,inventory.reply?inventory.reply->value:na::Outcome{}))return false;
    if(packet.result->value.native_discharge)inventory.last_discharge=packet.result->value.native_discharge;
    const bool live_receipt=bool(checkpoint_inventory_guest_ack(now,false));
    if(inventory.pending->intent->ordinal){
        inventory.held_action=live_receipt&&inventory.reply?
            remote_native_held_hud::action_receipt(*inventory.pending->intent,*packet.result,inventory.reply->value,now):std::nullopt;
    }else if(!live_receipt)inventory.held_action.reset();
    inventory.reply=*packet.result;inventory.received=packet.serial;
    inventory.received_at=live_receipt?now:Clock::time_point{};
    inventory.pending.reset();return true;
}
bool service_checkpoint_inventory(const ENetEvent& e,const std::uint8_t* d,std::size_t n){
    const auto packet=remote_native_inventory::wire::decode(d,n);
    if(!packet||e.channelID!=0)return false;
    if(server){
        const auto row=checkpoint_peers.find(e.peer);
        return row!=checkpoint_peers.end()&&checkpoint_inventory_host_frame(row->second,*packet,Clock::now());
    }
    return e.peer==remote&&checkpoint_inventory_guest_frame(*packet,Clock::now());
}
bool flush_checkpoint_inventory(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,Clock::time_point now){
    namespace ri=remote_native_inventory;namespace na=native_guest_action;namespace nr=native_guest_role;
    auto& inv=row.inventory;
    if(inv.pending&&(now<inv.pending->at||now-inv.pending->at>=std::chrono::milliseconds(na::request_ttl_ms(inv.pending->frame.intent->verb)))){
        inv.response=CheckpointInventoryPeer::Completed{*inv.pending,na::Outcome{na::Status::stale}};inv.pending.reset();
    }
    if(!inv.response)return true;
    const auto ack=checkpoint_inventory_host_ack(row,now);if(!ack)return true;
    if(inv.sent==UINT64_MAX||!row.selected)return false;
    const auto& original=inv.response->request.frame;
    // A discarded preceding OR ACK can name a newer exact issue than the
    // last confirmed ACK. Keep the final result until an actual new role ACK
    // reaches that floor instead of failing follows() and disconnecting.
    if(!native_guest_dialogue::receipt_ack_follows(original.intent->ack,*ack))return true;
    auto value=inv.response->value;
    if(value.status==na::Status::denied&&!value.inventory_known&&checkpoint_inventory_stamp_current(row,now)){
        value=inv.stamp->value;value.status=na::Status::denied; // genuine newer readback, not a local success
    }

    // At delivery advertise only a fresh provider stamp on this same
    // role. An uncertain/older native result is never a new capability.
    value.capabilities=0;value.box_mask=0;value.consume_mask=0;value.extended_mask=0;value.jacket_activation_available=value.jacket_pickup_available=false;
    value.jacket_drop_available=value.echo_drop_available=false;
    std::uint64_t box_edition=0;
    value.echo_activation_available=value.echo_pickup_available=value.medusa_pickup_available=value.medusa_belt_available=false;
    value.weapon_pickup_available=value.weapon_cycle_available=value.ammo_pickup_available=value.weapon_mode_available=value.shared_quest_pickup_available=false;
    value.repair_quote.reset();
    value.box_weapon_available=value.box_ammo_available=false;
    value.box_weapon_section=native_weapon::Section::none;value.box_ammo_type=native_weapon::Ammo::none;value.box_ammo_count=0;
    if(checkpoint_inventory_stamp_current(row,now)&&value.inventory_known){
        value.capabilities=inv.stamp->value.capabilities&na::refresh_weapon_cap;
        if(ri::same_bag(value,inv.stamp->value)){
            value.capabilities=inv.stamp->value.capabilities;value.box_mask=inv.stamp->value.box_mask;value.extended_mask=inv.stamp->value.extended_mask;box_edition=inv.stamp->box_edition;value.jacket_activation_available=inv.stamp->value.jacket_activation_available;
            value.jacket_pickup_available=inv.stamp->value.jacket_pickup_available;
            value.jacket_drop_available=inv.stamp->value.jacket_drop_available;
            value.echo_drop_available=inv.stamp->value.echo_drop_available;
            value.echo_activation_available=inv.stamp->value.echo_activation_available;
            value.echo_pickup_available=inv.stamp->value.echo_pickup_available;
            value.medusa_pickup_available=inv.stamp->value.medusa_pickup_available;
            value.medusa_belt_available=inv.stamp->value.medusa_belt_available;
            value.weapon_pickup_available=inv.stamp->value.weapon_pickup_available;
            value.weapon_cycle_available=inv.stamp->value.weapon_cycle_available;
            value.ammo_pickup_available=inv.stamp->value.ammo_pickup_available;
            value.weapon_mode_available=inv.stamp->value.weapon_mode_available;
            value.shared_quest_pickup_available=inv.stamp->value.shared_quest_pickup_available;
            value.box_weapon_available=inv.stamp->value.box_weapon_available;
            value.box_ammo_available=inv.stamp->value.box_ammo_available;
            // The action summary has no condition or wallet field.
            // Never re-advertise the preceding pre-repair quote merely
            // because its counts/slots match the historical paid result.
            if(!value.native_repair_paid||(inv.stamp->value.repair_quote&&
               inv.stamp->value.repair_quote->money==value.repair_money_after&&
               inv.stamp->value.repair_quote->logical!=value.native_repair_paid->logical))
                value.repair_quote=inv.stamp->value.repair_quote;
            value.box_weapon_section=inv.stamp->value.box_weapon_section;value.box_ammo_type=inv.stamp->value.box_ammo_type;value.box_ammo_count=inv.stamp->value.box_ammo_count;
            // A read-only reply can carry the latest actual condition
            // readback. An applied receipt keeps the exact historical
            // native postimage and receives new readiness only if equal.
            if(value.status==na::Status::idle||value.status==na::Status::denied){
                value.metabolism=inv.stamp->value.metabolism;value.metabolic_health=inv.stamp->value.metabolic_health;
            }
            if(value.metabolism==inv.stamp->value.metabolism&&value.metabolic_health==inv.stamp->value.metabolic_health)
                value.consume_mask=inv.stamp->value.consume_mask;
        }
    }
    const auto reply=ri::receipt(*ack,original.intent->ordinal,value);
    if(!ri::follows(*original.intent,reply,inv.response->request.before))return false;
    ri::Frame packet{ri::Op::receipt,row.selected->offer.token,ack->scope.token,row.native.request_serial,inv.sent+1,original.serial};
    packet.result=reply;bool sent=false;
    if(!checkpoint_inventory_send(peer,grant,std::move(packet),sent))return false;
    if(sent){++inv.sent;inv.published=value;inv.published_box_edition=ri::source_ready(value)?box_edition:0;inv.response.reset();}
    return true;
}

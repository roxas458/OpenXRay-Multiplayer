// Dedicated reliable channel-0 managed action. No native callback from poll.
// A retained old grant can identify an already consumed ordinal during a
// short issued-ACK age gap. It never gives permission to begin an effect or
// send a result. Both paths below independently require a fresh issued ACK.
std::optional<native_guest_role::Frame> action_role_retained_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace nr=native_guest_role;
    if(!p.control||!host_role_live(peer,p,now))return {};
    const auto current=host_role_scope(peer,p,now);if(!current)return {};
    const auto& r=p.control->native_guest.role;
    if(!r.acknowledged||!r.ack_sequence||r.ack_sequence!=r.acknowledged->frame.sequence||!r.solved||
       now<r.acknowledged->at||!nr::follows(r.acknowledged->frame.scope,*current)||
       r.acknowledged->frame.solved.role!=r.solved->role||r.acknowledged->frame.solved.step>r.solved->step)return {};
    auto frame=r.acknowledged->frame;frame.op=nr::Op::acknowledge;return frame;
}
bool action_channel(const Probe& p)const{
    return p.control&&(native_guest_action_scoped?p.control->native_guest.managed_action.scoped_channel:bool(native_guest_action_enabled));
}
std::optional<native_guest_role::Frame> action_host_retained_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    return action_channel(p)?action_role_retained_ack(peer,p,now):std::nullopt;
}
std::optional<native_guest_role::Frame> action_host_ack(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto retained=action_host_retained_ack(peer,p,now);if(!retained)return {};
    const auto& r=p.control->native_guest.role;
    if(now-r.acknowledged->at>=native_guest_view_ttl)return {};
    return retained;
}
// A request can arrive with a real issued grant whose separate ACK was
// not admitted (e.g. original grant age elapsed during a reliable gap).
// Identify that bounded issued copy only to consume a definite stale
// ordinal. It must not mint/refresh the role or authorize the provider.
bool action_issued_request_known(ENetPeer* peer,const Probe& p,const native_guest_role::Frame& request,Clock::time_point now)const{
    namespace nr=native_guest_role;namespace na=native_guest_action;
    if(!action_host_retained_ack(peer,p,now))return false;
    const auto current=host_role_scope(peer,p,now);const auto& role=p.control->native_guest.role;
    if(!current||!role.solved||!nr::follows(request.scope,*current)||request.solved.role!=role.solved->role||request.solved.step>role.solved->step)return false;
    for(const auto& issued:role.issued)if(issued&&now>=issued->at&&na::issued_ack_copy(issued->frame,request))return true;
    return false;
}
// Channel zero already delivered the reliable result once. If live actor/
// game observations temporarily age out on the guest, keep the historical
// result for this exact installed socket/owner/role only. UI and all further
// requests still use action_guest_owns with the fresh role/scene checks.
bool action_guest_retained(const native_guest_role::Frame& ack)const{
    namespace nr=native_guest_role;
    const auto latest=native_guest_role_mirror.view();
    return !server&&observer_loopback(remote)&&observer_link&&native_guest_role_requested&&native_guest_role_local&&native_guest_role_local->alive()&&
        native_guest_role_local->socket.same(observer_link->mark())&&observer_requested&&remote_offer&&probe_guest&&probe_guest->complete()&&
        *observer_requested==ack.scope.token&&remote_offer->token==ack.scope.token&&observer_pair_accepted&&observer_pair_claim&&observer_permit&&
        observer_pair_claim->member==ack.scope.identity.member&&observer_permit->key.serial==ack.scope.grant&&observer_permit->key.epoch==ack.scope.world&&
        latest&&native_guest_role_ack&&nr::follows(*native_guest_role_requested,ack.scope)&&nr::follows(ack.scope,latest->scope)&&
        ack.solved.role==latest->solved.role&&ack.solved.step<=latest->solved.step&&ack.sequence<=native_guest_role_ack;
}
bool action_guest_owns(const native_guest_role::Frame& ack,Clock::time_point now)const{
    namespace nr=native_guest_role;
    const auto current=guest_role_scope(now);
    return action_guest_retained(ack)&&current&&now>=native_guest_role_received&&now-native_guest_role_received<native_guest_view_ttl&&nr::follows(ack.scope,*current);
}
// Inventory and dialogue may mutate the same native bag. Admission is
// mutually exclusive for actual actions, including a begin that has not
// yet produced an on-screen offer. The ordinal-zero probes stay read-only.
bool action_dialogue_blocks_guest()const{
    namespace nd=native_guest_dialogue;
    return native_guest_dialogue_outstanding||(native_guest_dialogue_reply&&
        (nd::has_offer(native_guest_dialogue_reply->value.status)||native_guest_dialogue_reply->value.status==nd::Status::recovery));
}
bool action_dialogue_blocks_host(const Probe& p)const{
    namespace nd=native_guest_dialogue;
    const auto& d=p.control->native_guest.dialogue;
    return d.pending||d.handling||d.deferred||(d.response&&d.response->first)||nd::has_offer(d.current.status)||d.current.status==nd::Status::recovery;
}
// A bounded owner-frame stamp is NOT peer-supplied authority. It is
// independent of the retained historical receipt channel and must be fresh.
using ActionStage=NativeGuestStage::ActionStage;
static void clear_action_provider_stamps(ActionStage& a){
    a.scoped.reset();a.combat_ready_at=a.treatment_ready_at=a.extended_ready_at=a.consumption_ready_at=
        a.jacket_ready_at=a.expanded_boxes_ready_at=a.jacket_drop_ready_at=a.echo_ready_at=a.echo_drop_ready_at=
        a.echo_active_ready_at=a.medusa_ready_at=a.jacket_active_ready_at={};
    a.extended_ready_mask=a.consumption_ready_mask=a.expanded_boxes_ready_mask=0;
    a.flight_ready=a.extended_drop_ready=false;
}
void enter_scoped_action_host(){
    if(native_guest_action_scoped)return;
    for(auto& row:probes)if(row.second.control){
        auto& a=row.second.control->native_guest.managed_action;
        // Already consumed historical/readonly channels survive the switch;
        // global mutation authority never becomes a scoped provider stamp.
        a.scoped_channel=a.subscribed||a.handling||bool(a.pending)||bool(a.response);
        clear_action_provider_stamps(a);
    }
    native_guest_action_enabled=0;native_guest_action_readonly=false;native_guest_action_scoped=true;
}
const ActionStage::ScopeStamp* action_scope(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!native_guest_action_scoped||!p.control)return nullptr;
    const auto& a=p.control->native_guest.managed_action;
    if(!a.scoped_channel||!a.scoped||a.recovery||now<a.scoped->at||now-a.scoped->at>=std::chrono::milliseconds(250))return nullptr;
    const auto ack=action_host_ack(peer,p,now);
    return ack&&native_guest_role::follows(a.scoped->acknowledged.scope,ack->scope)&&
        a.scoped->acknowledged.solved.role==ack->solved.role&&a.scoped->acknowledged.sequence<=ack->sequence&&
        a.scoped->acknowledged.solved.step<=ack->solved.step?&*a.scoped:nullptr;
}
bool action_physical_single(ENetPeer* peer,const Probe& p)const{
    if(!host||!members.empty()||probes.size()!=1||!p.control)return false;
    bool exact=false;
    for(std::size_t n=0;n<host->peerCount;++n){const auto* other=&host->peers[n];
        if(other==peer){if(other->state!=ENET_PEER_STATE_CONNECTED)return false;exact=true;}
        else if(other->state!=ENET_PEER_STATE_DISCONNECTED)return false;
    }return exact;
}
bool action_shared_single_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_physical_single(peer,p))return false;
    if(native_guest_action_scoped){
        const auto* stamp=action_scope(peer,p,now);
        return stamp&&stamp->mode==ActionStage::ScopeMode::single;
    }
    return native_guest_action_enabled&&!native_guest_action_readonly;
}
static bool independent_medicine_verb(native_guest_action::Verb verb){
    namespace na=native_guest_action;
    return na::treatment_verb(verb)||na::consume_verb(verb)||verb==na::Verb::refresh_weapon;
}
static bool independent_supply_world_verb(native_guest_action::Verb verb){
    namespace na=native_guest_action;
    return verb==na::Verb::pickup_medkit||verb==na::Verb::pickup_bandage||
        verb==na::Verb::drop_medkit||verb==na::Verb::drop_bandage||na::extended_verb(verb)||
        na::box_verb(verb)||na::expanded_box_verb(verb)||
        verb==na::Verb::pickup_jacket||verb==na::Verb::pickup_echo||verb==na::Verb::pickup_medusa;
}
// Only exact already-owned idle stock PM hand and Echo working slot.
// This is not a generic weapon, reload, armour or fire permission.
static bool independent_equipment_verb(native_guest_action::Verb verb){
    namespace na=native_guest_action;
    return verb==na::Verb::equip_pm||verb==na::Verb::holster_pm||
        verb==na::Verb::activate_echo||verb==na::Verb::deactivate_echo||na::jacket_active_verb(verb);
}
bool action_private_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto* stamp=action_scope(peer,p,now);
    if(!stamp||(stamp->mode!=ActionStage::ScopeMode::private_medicine&&stamp->mode!=ActionStage::ScopeMode::private_ground)||!host||!members.empty()||
       stamp->party.empty()||stamp->party.size()!=probes.size()||stamp->party.size()>bootstrap::max_managed_guests)return false;
    std::size_t found=0;
    for(std::size_t n=0;n<host->peerCount;++n){
        auto* other=&host->peers[n];
        if(other->state==ENET_PEER_STATE_DISCONNECTED)continue;
        if(other->state!=ENET_PEER_STATE_CONNECTED)return false;
        const auto it=probes.find(other);
        if(it==probes.end()||!it->second.native_guest_capable||!it->second.control||!observer_paired(other,it->second,now))return false;
        const auto& c=*it->second.control;const auto ack=action_role_retained_ack(other,it->second,now);
        if(!ack||now-c.native_guest.role.acknowledged->at>=native_guest_view_ttl||!c.actions.binding)return false;
        bool matched=false;
        for(const auto& expected:stamp->party)if(expected.lease.same_lifetime(c.lease)&&observer_action::same(expected.binding,*c.actions.binding)&&
           native_guest_role::follows(expected.acknowledged.scope,ack->scope)&&expected.acknowledged.solved.role==ack->solved.role&&
           expected.acknowledged.sequence<=ack->sequence&&expected.acknowledged.solved.step<=ack->solved.step){
            if(matched)return false;matched=true;
        }
        if(!matched||action_dialogue_blocks_host(it->second)||sleep_blocks_host(it->second))return false;
        // A shared native request accepted before another guest joined may
        // still be resolving. Do not mix it with this private mutation.
        const auto& a=c.native_guest.managed_action;
        const bool own_ground=other==peer&&stamp->mode==ActionStage::ScopeMode::private_ground;
        const auto compatible=[&](native_guest_action::Verb verb){
            return independent_medicine_verb(verb)||(own_ground&&(independent_supply_world_verb(verb)||independent_equipment_verb(verb)));
        };
        if((a.pending&&!native_guest_action::subscription(a.pending->verb)&&!compatible(a.pending->verb))||
           (a.deferred&&!compatible(a.deferred->verb))||
           (a.handling&&(a.receipt_request?!compatible(a.receipt_request->verb):a.seen!=0)))return false;
        ++found;
    }
    return found==stamp->party.size();
}
// Ordinary world custody and exact equipment slots are strictly serialized. The chosen exact
// owner may finish its own pending begin, but a second guest's native
// mutation must settle before this capability is issued or executed.
bool action_ground_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace na=native_guest_action;
    const auto* stamp=action_scope(peer,p,now);
    if(!stamp||stamp->mode!=ActionStage::ScopeMode::private_ground||!action_private_current(peer,p,now))return false;
    const auto read_only=[](na::Verb verb){return na::subscription(verb)||verb==na::Verb::refresh_weapon;};
    for(const auto& row:probes)if(row.first!=peer){
        if(!row.second.control)return false;
        const auto& a=row.second.control->native_guest.managed_action;
        if((a.pending&&!read_only(a.pending->verb))||(a.deferred&&!read_only(a.deferred->verb))||
           (a.handling&&(a.receipt_request?!read_only(a.receipt_request->verb):a.seen!=0)))return false;
    }
    return true;
}
bool action_medicine_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    return action_shared_single_current(peer,p,now)||action_private_current(peer,p,now);
}
native_guest_action::Caps action_base_caps(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace na=native_guest_action;
    if(!native_guest_action_scoped)return action_shared_single_current(peer,p,now)?native_guest_action_enabled:0;
    const auto* stamp=action_scope(peer,p,now);if(!stamp)return 0;
    // Exactly scoped read-only refresh remains usable even while a second
    // member prepares; shared and private mutation authority expires.
    if(action_shared_single_current(peer,p,now))return stamp->base;
    if(action_private_current(peer,p,now)){
        constexpr na::Caps ground_base=na::pickup_medkit_cap|na::pickup_bandage_cap|na::drop_medkit_cap|na::drop_bandage_cap|na::take_box_medkit_cap|na::take_box_bandage_cap|na::equip_pm_cap|na::holster_pm_cap;
        return action_ground_current(peer,p,now)?stamp->base:(stamp->base&~ground_base);
    }
    return stamp->base&na::refresh_weapon_cap;
}
bool action_combat_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    if(!host||!members.empty()||probes.size()!=1||a.recovery||a.combat_ready_at==Clock::time_point{}||
       now<a.combat_ready_at||now-a.combat_ready_at>=std::chrono::milliseconds(250)||!action_host_ack(peer,p,now))return false;
    for(std::size_t n=0;n<host->peerCount;++n){const auto* other=&host->peers[n];
        if(other==peer?other->state!=ENET_PEER_STATE_CONNECTED:other->state!=ENET_PEER_STATE_DISCONNECTED)return false;
    }return true;
}
bool action_treatment_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_medicine_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return !a.recovery&&a.treatment_ready_at!=Clock::time_point{}&&now>=a.treatment_ready_at&&
        now-a.treatment_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
std::uint8_t action_extended_mask(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return 0;
    const auto& a=p.control->native_guest.managed_action;
    return a.extended_protocol&&!a.recovery&&a.extended_ready_at!=Clock::time_point{}&&now>=a.extended_ready_at&&
        now-a.extended_ready_at<std::chrono::milliseconds(250)&&action_host_ack(peer,p,now)?a.extended_ready_mask:0;
}
std::uint8_t action_consumption_mask(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_medicine_current(peer,p,now))return 0;
    const auto& a=p.control->native_guest.managed_action;
    return a.consumption_protocol&&!a.recovery&&a.consumption_ready_at!=Clock::time_point{}&&now>=a.consumption_ready_at&&
        now-a.consumption_ready_at<std::chrono::milliseconds(250)&&action_host_ack(peer,p,now)?a.consumption_ready_mask:0;
}
bool action_jacket_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.gear_protocol&&!a.recovery&&a.jacket_ready_at!=Clock::time_point{}&&now>=a.jacket_ready_at&&
        now-a.jacket_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
std::uint8_t action_expanded_boxes_mask(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return 0;
    const auto& a=p.control->native_guest.managed_action;
    return a.expanded_boxes_protocol&&!a.recovery&&a.expanded_boxes_ready_at!=Clock::time_point{}&&now>=a.expanded_boxes_ready_at&&
        now-a.expanded_boxes_ready_at<std::chrono::milliseconds(250)&&action_host_ack(peer,p,now)?a.expanded_boxes_ready_mask:0;
}
bool action_jacket_drop_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.jacket_drop_protocol&&!a.recovery&&a.jacket_drop_ready_at!=Clock::time_point{}&&now>=a.jacket_drop_ready_at&&
        now-a.jacket_drop_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
bool action_echo_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.echo_protocol&&!a.recovery&&a.echo_ready_at!=Clock::time_point{}&&now>=a.echo_ready_at&&
        now-a.echo_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
bool action_echo_drop_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.echo_drop_protocol&&!a.recovery&&a.echo_drop_ready_at!=Clock::time_point{}&&now>=a.echo_drop_ready_at&&
        now-a.echo_drop_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
bool action_echo_active_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.echo_active_protocol&&!a.recovery&&a.echo_active_ready_at!=Clock::time_point{}&&now>=a.echo_active_ready_at&&
        now-a.echo_active_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
bool action_medusa_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.medusa_protocol&&!a.recovery&&a.medusa_ready_at!=Clock::time_point{}&&now>=a.medusa_ready_at&&
        now-a.medusa_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
bool action_jacket_active_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    const auto& a=p.control->native_guest.managed_action;
    return a.jacket_active_protocol&&!a.recovery&&a.jacket_active_ready_at!=Clock::time_point{}&&now>=a.jacket_active_ready_at&&
        now-a.jacket_active_ready_at<std::chrono::milliseconds(250)&&bool(action_host_ack(peer,p,now));
}
native_guest_action::Caps action_caps(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.control)return 0;
    namespace na=native_guest_action;const auto& a=p.control->native_guest.managed_action;
    auto caps=action_base_caps(peer,p,now);
    if(a.combat_protocol&&action_combat_current(peer,p,now)){caps|=na::fire_pm_cap;if(a.flight_protocol&&a.flight_ready)caps|=na::flight_pm_cap;}
    if(a.treatment_protocol&&action_treatment_current(peer,p,now))caps|=na::use_bandage_cap;
    if(action_extended_mask(peer,p,now)){caps|=na::pickup_extended_cap;if(a.extended_drop_ready&&(action_shared_single_current(peer,p,now)||action_ground_current(peer,p,now)))caps|=na::drop_extended_cap;}
    return na::negotiated_caps(caps,a.pickup_protocol,a.supply_protocol,a.box_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol);
}
// The exact same eligibility is tested on packet receipt AND just before
// native owner callback. Read-only refresh is the only nonmedicine verb
// admitted without the shared single-owner mutation fence.
bool action_verb_current(ENetPeer* peer,const Probe& p,Clock::time_point now,native_guest_action::Verb verb)const{
    namespace na=native_guest_action;
    if(na::subscription(verb))return true;
    if(na::repair_verb(verb))return false; // original mechanic quote exists only on signed OI
    if(na::typed_box_verb(verb))return false; // only signed OI with exact native source edition
    if(na::corpse_gear_verb(verb))return false; // only the signed OI exact source edition may admit this operation
    if(na::shared_quest_pickup_verb(verb))return false; // signed native OI only
    if(na::weapon_mode_verb(verb))return false; // authenticated native remote owner only
    if(verb==na::Verb::refresh_weapon)return bool(action_caps(peer,p,now)&na::refresh_weapon_cap);
    if(independent_medicine_verb(verb)){
        if(!action_medicine_current(peer,p,now))return false;
    }else if(independent_supply_world_verb(verb)||independent_equipment_verb(verb)){
        if(!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now))return false;
    }else if(!action_shared_single_current(peer,p,now))return false;
    if(na::consume_verb(verb))return bool(action_consumption_mask(peer,p,now)&na::consume_bit(verb));
    if(na::jacket_verb(verb))return action_jacket_current(peer,p,now);
    if(na::expanded_box_verb(verb))return bool(action_expanded_boxes_mask(peer,p,now)&na::expanded_box_bit(verb));
    if(na::jacket_drop_verb(verb))return action_jacket_drop_current(peer,p,now);
    if(na::echo_verb(verb))return action_echo_current(peer,p,now);
    if(na::echo_drop_verb(verb))return action_echo_drop_current(peer,p,now);
    if(na::echo_active_verb(verb))return action_echo_active_current(peer,p,now);
    if(na::medusa_verb(verb))return action_medusa_current(peer,p,now);
    if(na::jacket_active_verb(verb))return action_jacket_active_current(peer,p,now);
    if(na::extended_verb(verb)&&!(action_extended_mask(peer,p,now)&na::extended_bit(verb)))return false;
    return bool(action_caps(peer,p,now)&na::capability(verb));
}
void action_expire(NativeGuestStage::ActionStage& a,Clock::time_point now){
    if(a.pending&&(now<a.received||now-a.received>=std::chrono::milliseconds(native_guest_action::request_ttl_ms(a.pending->verb)))){
        a.response=std::make_pair(a.pending->ordinal,native_guest_action::Outcome{native_guest_action::Status::stale});a.pending.reset();
    }
}
void flush_native_guest_action(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace na=native_guest_action;
    if(!p.control)return;
    auto& a=p.control->native_guest.managed_action;
    if(!a.subscribed)return;
    // Do not reset the ordinal high-water mark on transient pressure. A
    // superseded or retired role has no new authority on this same lease.
    if(!action_host_retained_ack(peer,p,now))return;
    action_expire(a,now); // unconsumed ordinal keeps its original expiry even during an issued-age gap
    if(!action_host_ack(peer,p,now))return;
    if(a.response&&probe_control_room(peer,na::wire::receipt_size(a.supply_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol,a.consumption_protocol,a.gear_protocol,a.expanded_boxes_protocol,a.jacket_drop_protocol,a.echo_protocol,a.echo_drop_protocol,a.echo_active_protocol,a.medusa_protocol,a.jacket_active_protocol))){
        const auto ack=action_host_ack(peer,p,now);if(!ack)return;
        // A known issued-but-unacknowledged copy can only consume a stale
        // ordinal, but its final historical receipt still needs an ACK at
        // least as new as that original request. Keep the receipt until
        // that exact role advances instead of sending a doomed earlier ACK.
        if(a.response->first){
            if(!a.receipt_request||a.receipt_request->ordinal!=a.response->first||
               !native_guest_role::follows(a.receipt_request->ack.scope,ack->scope)||
               a.receipt_request->ack.solved.role!=ack->solved.role||a.receipt_request->ack.sequence>ack->sequence||
               a.receipt_request->ack.solved.step>ack->solved.step)return;
        }
        auto value=a.response->second;
        value.capabilities=value.status==na::Status::recovery?0:action_caps(peer,p,now);
        if(!a.response->first&&value.status!=na::Status::idle)value.capabilities=0;
        if(!a.supply_protocol){value.bandages=0;value.bandages_known=false;}
        if(!a.weapon_protocol)value.weapon={};
        value.extended_mask=(value.capabilities&na::extended_direction_caps)?action_extended_mask(peer,p,now):0;
        if(!a.extended_protocol){value.extended={};value.extended_mask=0;value.native_extended_code=value.native_extended_before=0;}
        value.consume_mask=value.metabolism&&value.status!=na::Status::recovery?action_consumption_mask(peer,p,now):0;
        if(!a.consumption_protocol){value.metabolism.reset();value.metabolic_health=0;value.consume_mask=0;value.native_consumed_code=value.native_consumed_before=0;}
        // Bound to current provider readiness; actual successful before/post
        // receipts are immutable. Old vocabularies never carry these fields.
        value.jacket_pickup_available=value.jacket_known&&!value.jacket_carried&&na::extended_units(value)<personal::capacity&&value.status!=na::Status::recovery&&action_jacket_current(peer,p,now);
        value.box_mask=value.jacket_known&&value.extended.known&&value.status!=na::Status::recovery?action_expanded_boxes_mask(peer,p,now):0;
        if(!a.gear_protocol){value.jacket_known=value.jacket_carried=value.jacket_pickup_available=value.native_jacket_pickup=false;}
        if(!a.expanded_boxes_protocol){value.box_mask=value.native_box_code=value.native_box_before=0;}
        value.jacket_drop_available=value.jacket_known&&value.jacket_carried&&value.status!=na::Status::recovery&&action_jacket_drop_current(peer,p,now);
        if(!a.jacket_drop_protocol){value.jacket_drop_available=value.native_jacket_drop=false;}
        value.echo_pickup_available=value.echo_known&&!value.echo_carried&&na::extended_units(value)<personal::capacity&&value.status!=na::Status::recovery&&action_echo_current(peer,p,now);
        if(!a.echo_protocol){value.echo_known=value.echo_carried=value.echo_pickup_available=value.native_echo_pickup=false;}
        value.echo_drop_available=value.echo_known&&value.echo_carried&&!value.echo_active&&value.status!=na::Status::recovery&&action_echo_drop_current(peer,p,now);
        if(!a.echo_drop_protocol){value.echo_drop_available=value.native_echo_drop=false;}
        value.echo_activation_available=value.echo_known&&value.echo_carried&&!value.weapon.hand&&value.status!=na::Status::recovery&&action_echo_active_current(peer,p,now);
        if(value.echo_active)value.capabilities&=~na::equip_pm_cap;
        if(!a.echo_active_protocol){
            // Older clients cannot express a working slot. Do not falsely
            // label it a passive carried detector or offer a conflicting drop.
            if(value.echo_active){value.echo_known=value.echo_carried=value.echo_pickup_available=value.echo_drop_available=false;}
            value.echo_active=value.echo_activation_available=value.native_echo_activate=value.native_echo_deactivate=false;
        }
        value.medusa_pickup_available=value.medusa_known&&!value.medusa_carried&&na::extended_units(value)<personal::capacity&&value.status!=na::Status::recovery&&action_medusa_current(peer,p,now);
        if(!a.medusa_protocol){value.medusa_known=value.medusa_carried=value.medusa_pickup_available=value.native_medusa_pickup=false;}
        value.jacket_activation_available=value.jacket_known&&value.jacket_carried&&!value.weapon.hand&&!value.echo_active&&value.status!=na::Status::recovery&&action_jacket_active_current(peer,p,now);
        if(value.jacket_active){
            value.capabilities&=(na::refresh_weapon_cap|na::equip_pm_cap|na::holster_pm_cap);value.extended_mask=value.consume_mask=value.box_mask=0;
            value.jacket_drop_available=value.echo_pickup_available=value.echo_drop_available=value.echo_activation_available=value.medusa_pickup_available=false;
        }
        if(!a.jacket_active_protocol){
            if(value.jacket_active)value=na::Outcome{na::Status::denied};
            value.jacket_active=value.jacket_activation_available=value.native_jacket_activate=value.native_jacket_deactivate=false;
        }
        if(send_bytes(peer,na::wire::encode(na::Receipt{*ack,a.response->first,value,a.supply_protocol,a.weapon_protocol,a.combat_protocol,a.treatment_protocol,a.flight_protocol,a.extended_protocol,a.consumption_protocol,a.gear_protocol,a.expanded_boxes_protocol,a.jacket_drop_protocol,a.echo_protocol,a.echo_drop_protocol,a.echo_active_protocol,a.medusa_protocol,a.jacket_active_protocol}))){a.response.reset();a.receipt_request.reset();}
    }
}
bool service_native_guest_action(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace na=native_guest_action;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    if(server){
        const auto req=na::wire::request(d,n);if(!req)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        const auto retained=action_host_retained_ack(e.peer,p,now);if(!retained)return true;
        const bool exact_ack=na::same_ack(*retained,req->ack);
        if(!exact_ack&&!action_issued_request_known(e.peer,p,req->ack,now))return true;
        const auto ack=action_host_ack(e.peer,p,now);
        auto& a=p.control->native_guest.managed_action;
        if(na::subscription(req->verb)){
            if(!ack||!exact_ack)return true; // ordinal zero is nonmutating and can be requested again
            if(!a.seen&&req->verb==na::Verb::subscribe_pickup)a.pickup_protocol=true;
            if(!a.seen&&req->verb==na::Verb::subscribe_supplies){a.pickup_protocol=true;a.supply_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_boxes){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_weapon){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_combat){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_treatment){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_flight){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;a.flight_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_extended){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;a.flight_protocol=true;a.extended_protocol=true;}
            if(!a.seen&&req->verb==na::Verb::subscribe_consumption){a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;}
            if(!a.seen&&(req->verb==na::Verb::subscribe_gear||req->verb==na::Verb::subscribe_expanded_boxes)){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;
                if(req->verb==na::Verb::subscribe_expanded_boxes)a.expanded_boxes_protocol=true;
            }
            if(!a.seen&&req->verb==na::Verb::subscribe_jacket_drop){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true;
            }
            if(!a.seen&&req->verb==na::Verb::subscribe_echo){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true;a.echo_protocol=true;
            }
            if(!a.seen&&req->verb==na::Verb::subscribe_echo_drop){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true;a.echo_protocol=true;a.echo_drop_protocol=true;
            }
            if(!a.seen&&req->verb==na::Verb::subscribe_echo_active){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true;a.echo_protocol=true;a.echo_drop_protocol=true;a.echo_active_protocol=true;
            }
            if(!a.seen&&(req->verb==na::Verb::subscribe_medusa||req->verb==na::Verb::subscribe_jacket_active)){
                a.pickup_protocol=true;a.supply_protocol=true;a.box_protocol=true;a.weapon_protocol=true;a.combat_protocol=true;a.treatment_protocol=true;
                a.flight_protocol=true;a.extended_protocol=true;a.consumption_protocol=true;a.gear_protocol=true;a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true;a.echo_protocol=true;a.echo_drop_protocol=true;a.echo_active_protocol=true;a.medusa_protocol=true;
                if(req->verb==na::Verb::subscribe_jacket_active)a.jacket_active_protocol=true;
            }
            // Subscription is nonmutating and safely retryable. Once an
            // action has been admitted, no idle frame may replace its result.
            if(!a.seen&&!a.pending&&!a.handling&&!a.response){
                // Scoped read-only inventory can change while other guests
                // finish admission. Obtain genuine owner readback instead
                // of replaying the old initial bag with new capability bits.
                if(a.initial&&!native_guest_action_scoped)a.response=std::make_pair(0u,*a.initial);
                else {a.subscribed=true;a.pending=*req;a.pending->verb=na::Verb::subscribe;a.received=now;}
            }
            return true;
        }
        // A queued ordinal-zero read refresh is disposable when a real
        // next action arrives with a prior exact idle. Never lose that
        // action behind an optional read that has not begun.
        if(a.initial&&a.pending&&na::subscription(a.pending->verb))a.pending.reset();
        if(!a.subscribed||!a.initial||a.seen==UINT32_MAX||req->ordinal!=a.seen+1||a.pending||a.handling||
           (a.response&&!na::cached_idle_disposable(a.response->first,a.response->second)))return true;
        // A retransmitted ordinal-zero subscription may have queued a
        // redundant initial idle under pressure, AFTER the peer received its
        // first idle. Never lose that peer's legitimate exact first action
        // behind this disposable reply. All real ordinal receipts stay.
        if(a.response)a.response.reset();
        // Consume this exact ordinal at admission, not after native mutation.
        a.seen=req->ordinal;a.receipt_request=*req;
        // Exact already acknowledged ordinal arrived just after its issued
        // grant aged out. Return a definite no-effect stale receipt after a
        // fresh ACK; never silently lose the ordinal or execute it later.
        if(!ack||!exact_ack){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::stale});return true;}
        if(a.recovery){a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::recovery});return true;}
        if(!action_verb_current(e.peer,p,now,req->verb)||sleep_blocks_host(p)||action_dialogue_blocks_host(p)){
            a.response=std::make_pair(req->ordinal,na::Outcome{na::Status::denied});return true;
        }
        a.pending=*req;a.received=now;return true;
    }
    if(e.peer!=remote||native_guest_action_subscribed_at==Clock::time_point{})return true;
    const auto reply=na::wire::receipt(d,n);if(!reply)return false;
    if(!action_guest_retained(reply->ack))return true;
    if(!reply->ordinal){
        if(native_guest_action_ordinal||native_guest_action_outstanding)return true;
        if(native_guest_action_response&&native_guest_action_response->value.status==na::Status::idle&&
           !na::upgrades_extended_idle(*native_guest_action_response,*reply)&&
           !na::fresh_same_idle(*native_guest_action_response,*reply))return true;
    }else{
        if(!native_guest_action_outstanding||native_guest_action_outstanding->ordinal!=reply->ordinal)return true;
        if(!na::matches_verb(native_guest_action_outstanding->verb,reply->value))return false;
        if(na::bandage_treatment(native_guest_action_outstanding->verb)&&(!native_guest_action_response||!na::bandage_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::extended_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::extended_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::consume_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::consumption_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::jacket_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::jacket_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::expanded_box_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::expanded_box_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::jacket_drop_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::jacket_drop_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::echo_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::echo_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::echo_drop_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::echo_drop_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::echo_active_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::echo_active_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::jacket_active_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::jacket_active_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::medusa_verb(native_guest_action_outstanding->verb)&&(!native_guest_action_response||
           !na::medusa_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value)))return false;
        if(na::combat_verb(native_guest_action_outstanding->verb)){
            if(!native_guest_action_response||!na::fire_receipt_follows(*native_guest_action_outstanding,*reply,native_guest_action_response->value,native_guest_action_discharge_highwater))return false;
            if(reply->value.native_discharge)native_guest_action_discharge_highwater=reply->value.native_discharge;
        }
        if(na::weapon_verb(native_guest_action_outstanding->verb)&&reply->value.status==na::Status::applied&&
           (!reply->weapon||!native_guest_action_response||!na::weapon_follows(native_guest_action_outstanding->verb,native_guest_action_response->value,reply->value)))return false;
        native_guest_action_outstanding.reset();
    }
    native_guest_action_response=*reply;return true;
}

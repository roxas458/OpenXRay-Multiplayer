// Actual owner-frame action transport, separate from generic stock actions.
// A request observed after a genuine solved publication is staged only;
// debit and private health effect happen on the NEXT real solved step, after
// damage/death handling and before its CActor/CSE/OV8 pose publication.
static std::uint64_t managed_action_now(){return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());}
static std::uint8_t medkit_count(const personal::State& state){
    unsigned n=0;for(const auto& item:state.items)if(item.kind==personal::Kind::medkit)n+=item.count;
    return static_cast<std::uint8_t>(n);
}
bool managed_action_context()const{
    return frame_active_&&managed_motion_&&gate_ready()&&g_pGameLevel&&&Level()==scope_.scene&&Level().game&&
        !Device.Paused()&&!managed_sleep::busy()&&!party_rollback::actions_blocked()
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        &&!typed_stock_quest::native::transaction_active()
#endif
        ;
}
std::optional<personal::State> managed_medkit_inventory(Row& r){
    if(!r.managed||!r.managed->ruck||!complete_supply_scene(r))return {};
    const auto state=r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
    return state&&pending_inventory::managed_state(*state)?state:std::nullopt; // worn restore does not admit ordinary medicine/equipment actions
}
static native_guest_action::Outcome known_supply_outcome(native_guest_action::Status status,const personal::State& state,native_guest_action::Caps capabilities=0){
    if(!pending_inventory::managed_checkpoint_state(state))return {native_guest_action::Status::recovery};
    auto counted=state;counted.outfit=0;counted.native_worn.reset();counted.belt=0; // read-only counts, never grant passive mutation
    const auto count=managed_supply::world_drop::actual_receipt(managed_supply::world_drop::Status::applied,counted);
    if(state.outfit)capabilities&=native_guest_action::refresh_weapon_cap|native_guest_action::equip_pm_cap|native_guest_action::holster_pm_cap;
    const auto weapon=native_guest_action::weapon_state(state);
    if(!count.inventory_known||!count.bandages_known||!count.antirads_known||!count.foods_known||!count.jacket_known||!count.echo_known||!count.medusa_known||!weapon)return {native_guest_action::Status::recovery};
    native_guest_action::Outcome outcome{status,count.medkits,true,capabilities,count.bandages,true,*weapon};
    outcome.extended={true,{count.antirads,count.foods[0],count.foods[1],count.foods[2]}};
    outcome.jacket_known=true;outcome.jacket_carried=count.jacket_carried;outcome.jacket_active=bool(state.native_worn); // exact native V9 slot readback
    outcome.echo_known=true;outcome.echo_carried=count.echo_carried;
    outcome.echo_active=state.detector!=0; // actual protected DETECTOR_SLOT/working state from StockRuck
    outcome.medusa_known=true;outcome.medusa_carried=count.medusa_carried;outcome.medusa_belt_active=state.belt!=0; // exact actual native slot
    if(state.metabolism){outcome.metabolism=state.metabolism;outcome.metabolic_health=state.health;}return outcome;
}
// Stable participant membership, independently read from current actual
// ENet socket/lease/role/shapes. ACK and solved sequence may advance, but
// an owner replacement, disconnect or extra pending socket is not the same
// party and must never carry an already staged medicine payment.
static bool same_private_medicine_party(const std::vector<Endpoint::NativePartyMember>& before,
    const std::vector<Endpoint::NativePartyMember>& current){
    namespace nr=native_guest_role;
    if(before.size()!=current.size()||before.size()<2||before.size()>bootstrap::max_managed_guests)return false;
    for(std::size_t n=0;n<before.size();++n){
        const auto& a=before[n];const auto& b=current[n];
        if(!a.lease.same_lifetime(b.lease)||!observer_action::same(a.binding,b.binding)||
           !nr::follows(a.acknowledged.scope,b.acknowledged.scope)||a.acknowledged.sequence>b.acknowledged.sequence||
           a.acknowledged.solved.role!=b.acknowledged.solved.role||a.acknowledged.solved.step>b.acknowledged.solved.step)return false;
    }
    return true;
}
std::optional<std::vector<Endpoint::NativePartyMember>> private_medicine_party(const Handle& h,const Lease& lease,
    const personal::Binding& binding,const StoryScope& exact,u64 step){
    namespace nr=native_guest_role;
    if(!managed_action_context()||!prepared_clients_exact()||staging_||managed_clock_change::checkpoint_blocked()||
       pending_inventory::managed_world_drop_blocked()||!step)return {};
    const auto party=endpoint_.native_guest_party_members();
    if(!party||party->size()<2||party->size()>bootstrap::max_managed_guests||
       std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))!=party->size())return {};
    struct Witness{Handle owner;StoryScope scope;lifetime::Mark role,bag;};
    std::vector<Witness> witnessed;witnessed.reserve(party->size());bool selected=false;
    for(const auto& member:*party){
        Row* row=nullptr;
        for(auto& candidate:rows_)if(candidate&&candidate->lease.same_lifetime(member.lease)){
            if(row)return {};row=&*candidate;
        }
        if(!row||!observer_action::same(row->member,member.binding)||!row->managed||!row->managed->story||!row->managed->solved||
           !row->owned_client||!row->actor||!row->participant||!row->managed->ruck)return {};
        const auto owner_handle=handle(*row);const auto owner_scope=row->managed->exact;const auto role=row->managed->role_life.mark();
        // Another owner may not yet have published the current physical
        // step. Require each real body at this same solver step and a
        // complete exact prior/current native ACK, not a fictional new pose.
        if(!managed_body_current(owner_handle,member.lease,member.binding,owner_scope))return {};
        auto* current=find(owner_handle);u64 native_step{};
        if(!current||!current->managed||!current->participant||!current->actor||!current->managed->ruck||!current->managed->story||!current->managed->solved||
           !current->managed->role_life.mark().same(role)||!guest_story::same_owner_scope(current->managed->exact,owner_scope)||
           !current->participant->body_native_exact(native_step)||native_step!=step||!current->participant->primary_motion_pair(false)||
           !current->participant->actor_||current->participant->actor_==g_actor||!current->participant->actor_->g_Alive()||
           current->participant->ruck_!=current->managed->ruck.get()||!complete_supply_scene(*current))return {};
        const auto& m=*current->managed;
        if(!m.held||!m.started||m.closing||!m.wound_bound||m.wound_capture_fault||m.medkit_fault||m.drop_pending||
           m.jacket_pending||m.jacket_drop_pending||m.echo_pending||m.echo_drop_pending||m.medusa_pending||m.box_pending||
           !owner_scope.managed||m.solved->step<m.applied_step||m.solved->step>step)return {};
        for(const auto& prior:witnessed)if(!guest_story::coexist_managed(prior.scope,owner_scope))return {};
        const auto pose=native_observation(*current);
        const auto sent=endpoint_.native_solved_body_published(member.lease);
        if(!pose||!sent||!sent->sample||!(native_guest_actor::game_identity(*pose)==member.acknowledged.scope.identity)||
           !nr::follows(member.acknowledged.scope,sent->scope)||member.acknowledged.scope.identity.id!=owner_scope.native_actor||
           member.acknowledged.scope.identity.native_client!=owner_scope.native_client||
           member.acknowledged.scope.identity.birth!=owner_scope.managed->birth||member.acknowledged.scope.identity.member!=member.binding.player()||
           member.acknowledged.scope.grant!=owner_scope.managed->grant||member.acknowledged.scope.world!=owner_scope.generation||
           !(member.acknowledged.scope.token==member.lease.offer().token)||member.acknowledged.solved.role!=owner_scope.managed->role||
           sent->solved.role!=member.acknowledged.solved.role||member.acknowledged.solved.step>sent->solved.step||
           sent->solved.step>m.solved->step)return {};
        const auto bag=m.ruck->pickup_bag();
        if(!pending_inventory::managed_medicine_custody_current(owner_scope,role,bag))return {};
        current=find(owner_handle);
        if(!current||!current->managed||!current->managed->ruck||!current->managed->role_life.mark().same(role)||
           !current->managed->ruck->pickup_bag().same(bag))return {};
        if(member.lease.same_lifetime(lease)){
            if(selected||find(h)!=current||!observer_action::same(member.binding,binding)||
               !guest_story::same_owner_scope(owner_scope,exact))return {};
            selected=true;
        }
        witnessed.push_back({owner_handle,owner_scope,role,bag});
    }
    const auto current=endpoint_.native_guest_party_members();
    if(!selected||!gate_ready()||!prepared_clients_exact()||pending_inventory::managed_world_drop_blocked()||!current||
       !same_private_medicine_party(*party,*current)||!same_private_medicine_party(*current,*party))return {};
    // Reborrow all prior rows after the trusted custody/owner checks above.
    // No earlier native address, same numeric ID or recycled bag suffices.
    for(const auto& w:witnessed){
        auto* row=find(w.owner);u64 physical{};
        if(!row||!row->managed||!row->managed->ruck||!row->participant||
           !row->managed->role_life.mark().same(w.role)||!row->managed->ruck->pickup_bag().same(w.bag)||
           !guest_story::same_owner_scope(row->managed->exact,w.scope)||!row->participant->body_native_exact(physical)||physical!=step||
           !complete_supply_scene(*row))return {};
    }
    return party;
}
std::optional<personal::State> private_medicine_ready(Row& r,u64 step){
    if(!r.managed||!r.managed->ruck)return {};
    const auto h=handle(r);const auto role=r.managed->role_life.mark();const auto exact=r.managed->exact;const auto bag=r.managed->ruck->pickup_bag();
    if(!pending_inventory::managed_medicine_custody_current(exact,role,bag))return {};
    auto* row=find(h);
    if(!row||!row->managed||!row->participant||!row->managed->ruck||!row->managed->role_life.mark().same(role)||
       !row->managed->ruck->pickup_bag().same(bag)||!row->managed->wound_bound||!row->managed->wound_known||
       !row->managed->metabolism_known||row->managed->wound_capture_fault||row->managed->medkit_fault||row->managed->medkit.active()||
       row->managed->drop_pending||!row->participant->damage_wound_owner()||!row->participant->wound_clock_current(step))return {};
    const auto state=managed_medkit_inventory(*row);
    return state&&state->wounds&&state->metabolism&&pending_inventory::managed_medicine_custody_current(exact,role,bag)?state:std::nullopt;
}
static std::uint8_t managed_extended_supply_mask(const guest_story::Scope& exact){
    namespace na=native_guest_action;std::uint8_t mask=0;
    for(unsigned n=0;n<na::extended_kinds.size();++n){
        const auto kind=na::extended_kinds[n];
        const bool available=kind==personal::Kind::antirad?pending_inventory::managed_world_antirad_available(exact):pending_inventory::managed_world_food_available(exact,kind);
        if(available)mask|=na::extended_bit(na::extended_action(n,true));
    }
    return mask;
}
// Box readiness is its own negotiated selector, with both the original
// exact inventory_box registration and the actual per-kind supply config.
// This does not claim that a suitable visible container is currently near;
// the native begin provider proves its roster, distance and custody again.
static std::uint8_t managed_expanded_box_mask(const guest_story::Scope& exact){
    if(!pending_inventory::managed_world_box_available(exact))return 0;
    auto mask=managed_extended_supply_mask(exact);
    for(unsigned n=0;n<native_guest_action::extended_kinds.size();++n)
        if(!resident_inventory::NativeSupply::private_recipe(native_guest_action::extended_kinds[n]))mask&=~native_guest_action::extended_bit(native_guest_action::extended_action(n,true));
    return mask;
}
// OV11 uses one four-bit recipe mask for both movement directions.
// Never advertise every drop verb when the negotiated set contains an
// original script-derived source. Mixed installs conservatively keep all
// extended drops closed; pickups for each independently proved recipe work.
static bool managed_extended_drop_ready(const guest_story::Scope& exact){
    namespace na=native_guest_action;const auto mask=managed_extended_supply_mask(exact);
    if(!mask)return false;
    for(unsigned n=0;n<na::extended_kinds.size();++n)
        if((mask&na::extended_bit(na::extended_action(n,true)))&&!resident_inventory::NativeSupply::config(na::extended_kinds[n]))return false;
    return true;
}
static native_guest_action::Caps managed_supply_caps(const guest_story::Scope& exact){
    namespace na=native_guest_action;na::Caps caps{};
    if(pending_inventory::managed_world_box_available(exact))caps=na::box_caps;
    else if(pending_inventory::managed_world_bandage_available(exact))caps=na::supply_caps;
    else caps=pending_inventory::managed_world_pickup_available(exact)?na::full_caps:na::all_caps;
    if(!resident_inventory::NativeSupply::config(personal::Kind::medkit))caps&=~na::drop_medkit_cap;
    if(!resident_inventory::NativeSupply::private_recipe(personal::Kind::medkit))caps&=~na::pickup_medkit_cap;
    if(!resident_inventory::NativeSupply::config(personal::Kind::bandage))caps&=~na::drop_bandage_cap;
    // These optional negotiated bits require the actual native PM custody
    // and independently bound provider, not a feature flag or wire label.
    if(pending_inventory::managed_reload_pm_provider_available(exact))caps|=na::reload_pm_cap;
    if(pending_inventory::managed_pm_hand_provider_available(exact))caps|=na::equip_pm_cap|na::holster_pm_cap;
    // A real bound PM owner can re-read the same private bag when the
    // previous request was definitively refused, without repeating it.
    if((caps&(na::reload_pm_cap|na::equip_pm_cap|na::holster_pm_cap))||managed_extended_supply_mask(exact)||pending_inventory::managed_world_jacket_available(exact)||pending_inventory::managed_world_echo_available(exact)||pending_inventory::managed_world_medusa_available(exact))caps|=na::refresh_weapon_cap;
    return caps;
}
// Stable exact bandage provider availability. Known clear wounds and an
// empty bag are still legitimate readiness (an injury/item may arrive later).
// Actual use revalidates a nonempty native wound set and one selected child.
bool managed_bandage_treatment_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||
       !managed_medkit::installed_recipe(personal::Kind::bandage,true))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant||!r->managed->role_life.mark().alive())return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       !r->managed->wound_bound||!r->managed->wound_known||r->managed->wound_capture_fault||r->managed->medkit_fault||
       !r->participant->damage_wound_owner()||!complete_supply_scene(*r))return false;
    const auto actual=managed_medkit_inventory(*r);
    return actual&&actual->wounds.has_value();
}
// Each usable kind is proved from this exact current native actor and actual
// locally loaded ordinary instantaneous stock recipe. Not the ground mask.
std::uint8_t managed_consumption_mask(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    namespace na=native_guest_action;
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked())return 0;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return 0;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return 0;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->metabolism_known||
       !r->managed->wound_known||r->managed->wound_capture_fault||r->managed->medkit.active()||r->managed->medkit_fault||
       r->managed->drop_pending)return 0;
    const auto state=managed_medkit_inventory(*r);u64 step{};
    if(!state||!state->metabolism||!state->wounds||!r->participant->body_native_exact(step)||!r->participant->wound_clock_current(step))return 0;
    std::uint8_t mask=0;
    for(unsigned n=0;n<na::extended_kinds.size();++n)
        if(const auto recipe=managed_consumable::installed_recipe(na::extended_kinds[n]);recipe&&r->participant->preview_metabolism_supply(step,*recipe))mask|=na::consume_bit(na::consume_action(n));
    return mask;
}
// Disposable capability for this current exact role only. The actual
// native transaction independently proves a single nearby visible original
// loose outfit and preflights its real detached stock resources/weight.
bool managed_jacket_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked())return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto state=managed_medkit_inventory(*r);
    // No passive duplicate or equipped jacket. The live State is derived
    // from the actual local ruck and exact CSE children, not the last HUD.
    return state&&!state->outfit&&!managed_supply::world_drop::count_kind(*state,personal::Kind::jacket)&&
        pending_inventory::managed_carry_units(*state)<personal::capacity&&pending_inventory::managed_world_jacket_available(exact);
}
// Advertise 9 only for this actual admitted owner, exact passive native
// child and a currently usable ordinary stock drop site/model.
bool managed_jacket_drop_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||!pending_inventory::managed_world_jacket_drop_available(exact))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto state=managed_medkit_inventory(*r);
    if(!state||state->outfit||managed_supply::world_drop::count_kind(*state,personal::Kind::jacket)!=1)return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->managed->ruck||!managed_drop_site(*r))return false;
    return r->managed->ruck->can_drop_jacket(*state,[&](const auto& e){return exact_supply(*r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);});
}
// Advertise the actual passive Echo pickup only on the exact current
// owner with an available installed native provider and bag capacity. Do
// not create/delete a detector render resource every frame for this hint;
// the accepted native pickup independently preflights the detached pair.
bool managed_echo_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||!pending_inventory::managed_world_echo_available(exact))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto state=managed_medkit_inventory(*r);
    if(!state||state->detector||managed_supply::world_drop::count_kind(*state,personal::Kind::echo)||pending_inventory::managed_carry_units(*state)>=personal::capacity)return false;
    r=find(h);return r&&r->managed&&r->managed->role_life.mark().same(owner)&&r->managed->ruck&&managed_pickup_origin(*r);
}
// Single actual visible original Medusa pickup. The installed native
// recipe/provider must be ready for the same verified owner; the actual
// begin rechecks eligible public source, aim and full native custody.
bool managed_medusa_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||!pending_inventory::managed_world_medusa_available(exact))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto state=managed_medkit_inventory(*r);
    if(!state||!pending_inventory::managed_state(*state)||managed_supply::world_drop::count_kind(*state,personal::Kind::medusa)||
       pending_inventory::managed_carry_units(*state)>=personal::capacity)return false;
    r=find(h);return r&&r->managed&&r->managed->role_life.mark().same(owner)&&r->managed->ruck&&managed_pickup_origin(*r);
}
// Advertise [ only for this actual admitted owner, exact carried off
// detector, a usable ordinary drop site and native stock-compatible model.
// The accepted action additionally preflights stock loader asset lists;
// do not scan sound files or allocate models every readiness frame.
bool managed_echo_drop_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||!pending_inventory::managed_world_echo_drop_available(exact))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant)return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto state=managed_medkit_inventory(*r);
    if(!state||state->detector||managed_supply::world_drop::count_kind(*state,personal::Kind::echo)!=1)return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->managed->ruck||!managed_drop_site(*r))return false;
    return r->managed->ruck->can_drop_echo(*state,[&](const auto& e){return exact_supply(*r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);});
}
native_guest_action::Caps managed_action_caps(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    auto caps=managed_supply_caps(exact);
    if(managed_bandage_treatment_ready(h,lease,binding,exact))caps|=native_guest_action::use_bandage_cap|native_guest_action::refresh_weapon_cap;
    // V5 readback remains available even when a temporary condition or a
    // later unsupported recipe withdraws every use capability. U never pays.
    if(auto* r=find(h);r&&r->managed&&r->managed->metabolism_known&&r->managed->wound_known&&
       !r->managed->wound_capture_fault&&guest_story::same_owner_scope(r->managed->exact,exact))caps|=native_guest_action::refresh_weapon_cap;
    return caps;
}
// Capability is only a disposable readiness observation of the exact native
// local participant. The receiver separately proves the actual target and
// commits its source/custody/attribution transaction on an accepted press.
bool managed_combat_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,bool flight=false,bool remote=false){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    const auto* opt=std::getenv("OXRMP_HOST_NATIVE_EXPERIMENTAL_PM");
    if(remote){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        auto* r=find(h);
        if(!r||!flight||!remote_inventory_world(*r)||!remote_inventory_context()||
           !remote_inventory_receipt(*r)||!remote_inventory_new_writes_allowed())return false;
#else
        return false;
#endif
    }else if(!opt||std::strcmp(opt,"1")||!managed_action_context()||!endpoint_.native_guest_only_party_member(lease))return false;
    if(pending_inventory::managed_world_drop_blocked()||!party_rollback::managed_attribution_ready(binding,lease))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->managed->solved||!r->participant||!r->actor||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->medkit_request||r->managed->drop_pending||
       r->managed->action_receipt||r->participant->wound_medicine_.active()||!complete_supply_scene(*r))return false;
    const auto role=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!acknowledged_motion(h,lease,binding,*admitted))return false;
    const auto baseline=solved_body_observation(h,lease,binding,*admitted);
    r=find(h);if(!baseline||!r||!r->managed||!r->managed->ruck||!r->participant||!r->actor||!r->participant->actor_||
       !r->managed->role_life.mark().same(role)||!guest_story::same_owner_scope(*admitted,r->managed->exact)||
       (!remote&&r->managed->applied_step!=baseline->solved.step)||!complete_supply_scene(*r))return false;
    const auto pose=native_observation(*r);const auto accuracy=r->participant->private_weapon_accuracy(baseline->solved.step);
    if(!pose||!accuracy||!(pose->body==baseline->sample.body)||pose->pitch!=baseline->sample.pitch)return false;
    const auto& actor=*r->participant->actor_;const auto& entity=*r->actor;
    const auto exact=[&](const CSE_ALifeItem& e){return exact_supply(*r,e);};
    const auto owned=[&](const CSE_ALifeItem& e,const Gate::ChildTicket& t,const lifetime::Mark& child){return owned_supply(*r,e,t,child);};
    return r->managed->ruck->visit_held_pm(exact,owned,[&](const managed_supply::LocalPM& weapon,const CSE_ALifeItem& e,const lifetime::Mark& child){
        const managed_projectile::GuestBirth source{scope_.session,baseline->solved.step,pose->birth,pose->native_client,pose->id,e.ID,
            reinterpret_cast<std::uintptr_t>(g_pGameLevel),reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&actor)),
            reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&weapon.stock_weapon())),reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&entity)),
            reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&e)),role,child,weapon.native_identity()};
        if(!source.valid()||weapon.stock_weapon().GetConditionMisfireProbability()!=0.f)return false;
        const auto draft=weapon.inspect_stock_projectile(actor,e,source,*accuracy);
        return draft&&source.same(draft->source)&&!draft->bullet.flags.allow_sendhit&&
            (!flight||managed_projectile_native::protected_flight_ready(source));
    });
#else
    (void)h;(void)lease;(void)binding;(void)flight;(void)remote;return false;
#endif
}
void update_managed_combat_caps(const Handle& h,const Lease& lease,const personal::Binding& binding){
    const bool ready=managed_combat_ready(h,lease,binding);
    const bool flight_ready=ready&&managed_combat_ready(h,lease,binding,true);
    (void)endpoint_.set_native_guest_combat_host(lease,ready,flight_ready);
}
static native_guest_action::Outcome world_drop_outcome(const managed_supply::world_drop::Outcome& result){
    using Status=managed_supply::world_drop::Status;
    namespace na=native_guest_action;
    switch(result.status){
    case Status::pending:return {na::Status::pending};
    case Status::applied:case Status::denied:{
        na::Outcome value{result.status==Status::applied?na::Status::applied:na::Status::denied,result.medkits,result.inventory_known,0,result.bandages,result.bandages_known};
        if(result.antirads_known&&result.foods_known)value.extended={true,{result.antirads,result.foods[0],result.foods[1],result.foods[2]}};
        value.jacket_known=result.jacket_known;value.jacket_carried=result.jacket_carried;
        value.echo_known=result.echo_known;value.echo_carried=result.echo_carried;
        value.medusa_known=result.medusa_known;value.medusa_carried=result.medusa_carried;
        if(result.moved_kind==personal::Kind::medusa){
            // Exact successful public removal and one private passive
            // native credit only. No ordinary box, belt, drop or effect.
            if(result.status!=Status::applied||result.moved_box||result.moved_drop||result.moved_before!=0||
               !result.inventory_known||!result.medusa_known||!result.medusa_carried)return {na::Status::recovery};
            value.native_medusa_pickup=true;
        }else if(result.moved_kind==personal::Kind::echo){
            // Separate actual 0->1 private pickup and 1->0 stock public
            // promotion. Neither is an active detector or box extraction.
            if(result.status!=Status::applied||result.moved_box||!result.echo_known)return {na::Status::recovery};
            if(result.moved_drop){
                if(result.moved_before!=1||result.echo_carried)return {na::Status::recovery};
                value.native_echo_drop=true;
            }else{
                if(result.moved_before!=0||!result.echo_carried)return {na::Status::recovery};
                value.native_echo_pickup=true;
            }
        }else if(result.moved_kind==personal::Kind::jacket){
            // Distinct exact native 0->1 pickup and 1->0 promotion. Neither
            // is box extraction, consumption, armor slot or synthetic equip.
            if(result.status!=Status::applied||result.moved_box||!result.jacket_known)return {na::Status::recovery};
            if(result.moved_drop){
                if(result.moved_before!=1||result.jacket_carried)return {na::Status::recovery};
                value.native_jacket_drop=true;
            }else{
                if(result.moved_before!=0||!result.jacket_carried)return {na::Status::recovery};
                value.native_jacket_pickup=true;
            }
        }else if(result.moved_kind!=personal::Kind{}){
            if(result.moved_box){
                const auto kind=na::extended_index(na::extended_action(result.moved_kind,false));
                if(result.moved_drop||kind>=na::extended_kinds.size())return {na::Status::recovery};
                value.native_box_code=na::expanded_box_code(na::expanded_box_action(kind));
                value.native_box_before=result.moved_before;
                if(!value.native_box_code)return {na::Status::recovery};
            }else{
                value.native_extended_code=na::extended_code(na::extended_action(result.moved_kind,result.moved_drop));
                value.native_extended_before=result.moved_before;
                if(!value.native_extended_code)return {na::Status::recovery};
            }
        }else if(result.moved_box)return {na::Status::recovery};
        // Local counts-only provider evidence, NOT an admissible wire
        // Outcome yet. The single deferred world poll below reborrows the
        // full actual inventory/equipment before any successful receipt.
        return value;
    }
    case Status::recovery:return {na::Status::recovery};
    }
    return {na::Status::recovery};
}
// Closed actual source/receiver transaction. Only the independently
// admitted experimental one-shot owner callback can enter this path.
native_guest_action::Outcome consume_managed_discharge(const Handle& h,const Lease& lease,const personal::Binding& binding,
    const StoryScope& admitted,const native_guest_action::Accepted& accepted,const personal::State& before,bool remote=false){
    namespace na=native_guest_action;
    namespace projectile=managed_projectile_native;
    const auto denied=known_supply_outcome(na::Status::denied,before);
    if(!na::combat_verb(accepted.request().verb)||!accepted.lease().same_lifetime(lease)||!accepted.live(managed_action_now())||
       pending_inventory::managed_world_drop_blocked())return denied;
    if(remote){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        auto* r=find(h);
        if(!r||!accepted.allows_flight()||!remote_inventory_world(*r)||!remote_inventory_context()||
           !remote_inventory_receipt(*r)||!remote_inventory_new_writes_allowed())return denied;
#else
        return denied;
#endif
    }else if(!managed_action_context()||!endpoint_.native_guest_only_party_member(lease))return denied;
    auto* row=find(h);if(!row||!row->managed||!row->participant||!row->actor||!row->managed->ruck||!row->managed->story||
       !row->managed->solved||row->managed->medkit.active()||row->managed->medkit_fault||row->managed->drop_pending||
       row->participant->wound_medicine_.active()||!complete_supply_scene(*row))return denied;
    const auto owner=row->managed->role_life.mark();const auto baseline=solved_body_observation(h,lease,binding,admitted);
    if(!baseline)return denied;
    row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!row->participant||!row->managed->ruck||
       !row->managed->solved||(!remote&&row->managed->applied_step!=baseline->solved.step)||row->managed->solved->step!=baseline->solved.step)return denied;
    auto* bag=row->managed->ruck.get();const auto pose=native_observation(*row);
    const auto accuracy=row->participant->private_weapon_accuracy(baseline->solved.step);
    if(!pose||!accuracy||!(pose->body==baseline->sample.body)||pose->pitch!=baseline->sample.pitch||!row->participant->actor_)return denied;
    const auto frame=Device.dwFrame;const auto actor=row->participant->actor_;const auto entity=row->actor.get();
    // Reborrow the exact admitted row without a blanket action unblock: our
    // own gear/attribution transaction is intentionally active during receive.
    const auto current_row=[&]()->Row*{
        if(!frame_active_||!gate_ready()||!owner.alive()||!lease.alive()||Device.dwFrame!=frame||Device.Paused()||
           !g_pGameLevel||&Level()!=scope_.scene||(!remote&&!endpoint_.native_guest_only_party_member(lease)))return nullptr;
        auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->participant||!r->managed->role_life.mark().same(owner)||
           r->managed->ruck.get()!=bag||r->participant->actor_!=actor||r->actor.get()!=entity)return nullptr;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote&&(!remote_inventory_world(*r)||!remote_inventory_receipt(*r)))return nullptr;
#endif
        const auto verified=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
        if(!verified||!guest_story::same_owner_scope(*verified,admitted)||!acknowledged_motion(h,lease,binding,*verified))return nullptr;
        const auto actual=solved_body_observation(h,lease,binding,admitted);
        r=find(h);if(!actual||!(actual->solved==baseline->solved)||!(actual->sample==baseline->sample)||!r||!r->managed||!r->participant||
           !r->managed->role_life.mark().same(owner)||r->managed->ruck.get()!=bag||r->participant->actor_!=actor||r->actor.get()!=entity||
           (!remote&&r->managed->applied_step!=baseline->solved.step)||!complete_supply_scene(*r))return nullptr;
        return r;
    };
    auto exact=[&](const CSE_ALifeItem& e){const auto* r=find(h);return r&&r->managed&&r->managed->role_life.mark().same(owner)&&exact_supply(*r,e);};
    auto owned=[&](const CSE_ALifeItem& e,const Gate::ChildTicket& ticket,const lifetime::Mark& child){auto* r=find(h);return r&&r->managed&&r->managed->role_life.mark().same(owner)&&owned_supply(*r,e,ticket,child);};
    std::optional<managed_projectile::GuestBirth> source;
    if(!current_row()||!bag->visit_held_pm(exact,owned,[&](const managed_supply::LocalPM& weapon,const CSE_ALifeItem& e,const lifetime::Mark& child){
        managed_projectile::GuestBirth value{scope_.session,baseline->solved.step,pose->birth,pose->native_client,pose->id,e.ID,
            reinterpret_cast<std::uintptr_t>(g_pGameLevel),reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(actor)),
            reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&weapon.stock_weapon())),
            reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(entity)),reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&e)),owner,child,weapon.native_identity()};
        if(!value.valid())return false;source=value;return true;
    })||!source||!current_row())return denied;
    const auto proof_before=bag->capture(exact);if(!proof_before||!(*proof_before==before))return denied;
    auto proof=bag->prepare_stock_pm_mirror(*source,*accuracy,exact,owned);
    if(!proof)return pending_inventory::managed_world_drop_blocked()?na::Outcome{na::Status::recovery}:denied;
    if(!proof->projectile||!proof->before.items.size()||!(proof->before==before))return {na::Status::recovery};
    const auto tx=proof->transaction.mark();const auto current=[&](){return current_row()&&pending_inventory::managed_discharge_custody_current(tx)&&
        bag->stock_pm_mirror_current(*proof,*source,exact,owned);};
    std::optional<personal::State> settled;
    const auto settle=[&](std::unique_ptr<managed_projectile::GuestDischargeReceipt> receipt){
        if(!current()||settled)return false;
        settled=bag->settle_stock_pm_mirror(*proof,std::move(receipt),*source,exact,owned);return settled.has_value()&&current();
    };
    const auto result=projectile::execute_guest_discharge(*source,proof->projectile->draft.bullet,binding,lease,tx,
        proof->native.condition_before,proof->native.condition_after,proof->native.prior.rounds,accepted.allows_flight(),current,settle);
    if(result.status==projectile::DischargeStatus::denied){
        if(settled||result.serial||result.receipt||result.flight||!current())return {na::Status::recovery};
        const auto unchanged=bag->cancel_stock_pm_mirror(std::move(proof),*source,exact,owned);
        return unchanged&&*unchanged==before?denied:na::Outcome{na::Status::recovery};
    }
    if(result.status!=projectile::DischargeStatus::applied)return {na::Status::recovery}; // proof destructor latches exact gear fault
    const auto postcommit_fault=[&]()->na::Outcome{
        if(result.receipt&&result.serial)party_rollback::managed_attribution_postcommit_fault(*result.receipt,
            managed_guest_attribution::Source{lease.body_lifetime(),source->role,source->child,result.serial,tx});
        // The exact source-only transaction may already have released its
        // gear journal before a final local read fails. Latch it while the
        // source frame/transaction is still live; no dummy target receipt.
        if(Device.dwFrame==frame&&g_pGameLevel&&&Level()==scope_.scene&&tx.alive())
            managed_supply::reload::journal().fault_after(tx);
        pending_inventory::managed_equipment_postcondition_fault(admitted,owner);
        return {na::Status::recovery};
    };
    const bool target_result=result.receipt&&!result.flight&&!proof->source_only;
    const bool flight_result=accepted.allows_flight()&&!result.receipt&&result.flight&&proof->source_only&&result.flight->valid()&&
        result.flight->source.same(*source)&&result.flight->transaction.same(tx)&&result.flight->frame==frame&&
        result.flight->world==lease.world()&&result.flight->serial==result.serial&&result.flight->flight.same(proof->settled_flight);
    if(!result.serial||proof->settled_serial!=result.serial||(!target_result&&!flight_result)||!settled||!current())return postcommit_fault();
    const auto final=bag->finish_stock_pm_mirror(*proof,*source,exact,owned);
    if(!final||!(*final==*settled)||!current_row())return postcommit_fault();
    auto applied=known_supply_outcome(na::Status::applied,*final);applied.native_discharge=result.serial;applied.native_discharge_flight=flight_result;
    const auto initial=known_supply_outcome(na::Status::idle,before,na::capability(accepted.request().verb));
    if(applied.status!=na::Status::applied||!na::valid(applied)||!na::weapon_follows(accepted.request().verb,initial,applied))return postcommit_fault();
    return applied;
}
// Read-only temporary native armor checkpoint audit. No OV11 equip
// capability; the real skin/form/slot must be returned before the inventory
// refresh can complete. All running worn damage paths remain gated.
bool managed_jacket_skin_preflight(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked())return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active()||
       r->managed->projectiles.pending()||r->managed->melee.pending()||r->managed->zones.pending()||r->managed->controller.zone_pull_pending())return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->managed->ruck||!complete_supply_scene(*r))return false;
    const auto before=managed_medkit_inventory(*r);u64 step{};const auto bag=r->managed->ruck->pickup_bag();
    if(!before||before->outfit||before->hand||before->detector||!before->wounds||!before->metabolism||!before->psy_health_bits||
       !r->managed->wound_known||!r->managed->metabolism_known||!r->managed->psy_known||!r->participant->body_native_exact(step)||
       !pending_inventory::managed_medicine_custody_current(exact,owner,bag))return false;
    const auto item=std::find_if(before->items.begin(),before->items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
    if(item==before->items.end())return false;
    if(r->managed->jacket_checkpoint_audit&&r->managed->jacket_checkpoint_audit->passive==*item&&r->managed->jacket_checkpoint_audit->bag.same(bag))return true;
    r->managed->jacket_checkpoint_audit.reset();
    std::optional<personal::NativeWornOutfit> audited;
    bool inverse_fault=false,proved=false,ok=false;
    try{
        ok=r->managed->ruck->visit_passive_jacket([&](const auto& e){return exact_supply(*r,e);},
            [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);},
            [&](auto& jacket,const auto& child,u16 logical,const auto& slot){
                // The normal running-worn damage readback explicitly rejects
                // resource_busy_. This separate synchronous inspect reads
                // only the actual temporary body; never runs a gameplay tick.
                const auto inspect=[&](const personal::NativeWornOutfit& identity){
                    auto* current=find(h);u64 actual{};
                    if(current!=r||!r->managed||!r->participant||!r->managed->ruck||!r->participant->resource_busy_||
                       !r->managed->role_life.mark().same(owner)||!r->managed->ruck->pickup_bag().same(bag)||
                       !r->participant->body_native_exact(actual)||actual!=step||!r->participant->wound_clock_current(step)||
                       !complete_supply_scene(*r)||!pending_inventory::managed_medicine_custody_current(exact,owner,bag))return false;
                    auto& p=*r->participant;auto& stock=*r->managed->ruck;
                    auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);};
                    auto source=[&](const auto& e){return exact_supply(*r,e);};
                    if(stock.exact_worn_jacket(source,owned)!=&jacket||!p.damage_wound_owner(&jacket)||
                       !p.metabolism_clock_bound_||!p.psy_clock_bound_||identity.logical!=logical)return false;
                    auto worn=stock.capture_inventory(source);
                    const auto wounds=p.capture_wounds(step,&jacket);const auto metabolism=p.capture_metabolism(step,&jacket);
                    const auto psyche=p.capture_psy(step,&jacket);const auto survival=profile_survival(*r);
                    if(!worn||worn->outfit!=logical||!wounds||!metabolism||!psyche||!survival||!complete_supply_scene(*r)||
                       stock.exact_worn_jacket(source,owned)!=&jacket)return false;
                    worn->wounds=*wounds;worn->metabolism=*metabolism;worn->psy_health_bits=*psyche;worn->survival=*survival;
                    const auto native=std::find_if(worn->items.begin(),worn->items.end(),[&](const auto& row){return row.id==logical&&row.kind==personal::Kind::jacket;});
                    if(native==worn->items.end()||personal::condition_word(jacket.GetCondition())!=identity.condition_bits||
                       !personal::exact_jacket_condition(*native,jacket.GetCondition()))return false;
                    worn->native_worn=identity;
                    if(!pending_inventory::audit_managed_worn_checkpoint(exact,owner,bag,*before,*worn))return false;
                    audited=identity;return true;
                };
                return proved=r->participant->jacket_skin_preflight(jacket,child,logical,slot,inverse_fault,inspect);
            })&&complete_supply_scene(*r)&&r->managed->role_life.mark().same(owner);
    }catch(...){}
    if(inverse_fault||(proved&&!ok))pending_inventory::managed_equipment_postcondition_fault(*admitted,owner);
    r=find(h);
    // Record evidence only after the actual skin/CForm/slot and whole bag
    // inverse. An uncertain inverse or unrepresentable V9 never persists.
    if(!ok||inverse_fault||!audited||!r||!r->managed||!r->managed->role_life.mark().same(owner)||
       !r->managed->ruck||!r->managed->ruck->pickup_bag().same(bag))return false;
    const auto restored=managed_medkit_inventory(*r);
    if(!restored||!(*restored==*before)){
        (void)pending_inventory::managed_equipment_postcondition_fault(*admitted,owner);return false;
    }
    r->managed->jacket_checkpoint_audit=ManagedState::JacketAudit{*item,bag,*audited};return true;
}
// Deliberate owner inventory refresh, never implicit equip. An unsupported
// installed armor/condition simply leaves the real passive readback intact.
native_guest_action::Outcome managed_refresh_with_jacket_audit(const Handle& h,const Lease& lease,const personal::Binding& binding,
        const StoryScope& exact,const personal::State& before){
    namespace na=native_guest_action;
    if(before.outfit||before.hand||before.detector||!before.wounds||!before.metabolism||!before.psy_health_bits||
       !managed_supply::world_drop::count_kind(before,personal::Kind::jacket)||
       std::any_of(rows_.begin(),rows_.end(),[](const auto& row){return row&&row->managed&&
           (row->managed->medkit_request||row->managed->drop_pending||row->managed->independent_ground);}))return known_supply_outcome(na::Status::applied,before);
    auto* r=find(h);if(!r||!r->managed)return {na::Status::stale};const auto owner=r->managed->role_life.mark();
    (void)managed_jacket_skin_preflight(h,lease,binding,exact);
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner))return {na::Status::stale};
    const auto after=managed_medkit_inventory(*r);
    if(!after||!(*after==before)||pending_inventory::managed_world_drop_blocked()){
        (void)pending_inventory::managed_equipment_postcondition_fault(exact,owner);return {na::Status::recovery};
    }
    return known_supply_outcome(na::Status::applied,*after);
}
bool managed_echo_active_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked())return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->participant||!r->managed->ruck||
       r->managed->medkit.active()||r->managed->medkit_fault||r->managed->drop_pending||r->participant->wound_medicine_.active())return false;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!guest_story::same_owner_scope(*admitted,exact)||!acknowledged_motion(h,lease,binding,*admitted))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant)return false;
    const auto state=managed_medkit_inventory(*r);
    return state&&(state->detector||managed_supply::echo_scan::provider_ready())&&pending_inventory::managed_echo_active_available(exact,!state->detector);
}
void managed_echo_scan(const Handle& h,const Lease& lease,const personal::Binding& binding){
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked())return;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->participant||!r->managed->ruck||!r->participant->actor_)return;
    const auto now=managed_action_now();if(r->managed->echo_scan_at&&now-r->managed->echo_scan_at<200)return;
    const auto owner=r->managed->role_life.mark();
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!acknowledged_motion(h,lease,binding,*admitted))return;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||!r->participant->actor_||
       !r->managed->ruck||!complete_supply_scene(*r)||r->managed->drop_pending)return;
    const auto state=managed_medkit_inventory(*r);if(!state||!state->detector)return;
    r->managed->echo_scan_at=now;
    bool attempted=false,ok=false;
    try{ok=r->managed->ruck->visit_active_echo([&](const auto& e){return exact_supply(*r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);},
        [&](auto& echo,const auto& child,u16 logical){
            return managed_supply::echo_scan::scan(echo,child,logical,*r->participant->actor_,attempted);
        });}catch(...){}
    if(attempted&&!ok)pending_inventory::managed_equipment_postcondition_fault(*admitted,owner);
}
// Closed ordinary supplies only. The same exclusive native transaction may
// remove a real loose/box source or promote a direct native private CSE.
// Exact loose gear can only enter private custody; no alias promotion,
// arbitrary object IDs or story items are a grant.
struct IndependentSupplyWorld{personal::Kind kind;bool drop{},box{};};
static std::optional<IndependentSupplyWorld> private_ground_operation(native_guest_action::Verb verb){
    namespace na=native_guest_action;
    switch(verb){
    case na::Verb::pickup_medkit:return IndependentSupplyWorld{personal::Kind::medkit};
    case na::Verb::pickup_bandage:return IndependentSupplyWorld{personal::Kind::bandage};
    case na::Verb::drop_medkit:return IndependentSupplyWorld{personal::Kind::medkit,true};
    case na::Verb::drop_bandage:return IndependentSupplyWorld{personal::Kind::bandage,true};
    case na::Verb::take_box_medkit:return IndependentSupplyWorld{personal::Kind::medkit,false,true};
    case na::Verb::take_box_bandage:return IndependentSupplyWorld{personal::Kind::bandage,false,true};
    case na::Verb::pickup_jacket:return IndependentSupplyWorld{personal::Kind::jacket};
    case na::Verb::pickup_echo:return IndependentSupplyWorld{personal::Kind::echo};
    case na::Verb::pickup_medusa:return IndependentSupplyWorld{personal::Kind::medusa};
    default:break;
    }
    if(na::extended_verb(verb))return IndependentSupplyWorld{na::extended_kinds[na::extended_index(verb)],na::extended_drop(verb)};
    if(na::expanded_box_verb(verb))return IndependentSupplyWorld{na::extended_kinds[na::expanded_box_index(verb)],false,true};
    return {};
}
// Source of ordinary slot activation readiness: a real current owner and
// complete native custody, independently of another guest's worn state.
std::optional<personal::State> jacket_owner_state(Row& r,u64 step){
    if(!r.managed||!r.participant||!r.managed->ruck||!complete_supply_scene(r)||!managed_action_context()||
       pending_inventory::managed_world_drop_blocked()||!r.managed->wound_known||!r.managed->metabolism_known||!r.managed->psy_known||
       r.managed->wound_capture_fault||r.managed->medkit_fault||r.managed->medkit.active()||r.managed->medkit_request||
       r.managed->drop_pending||r.managed->independent_ground||r.participant->wound_medicine_.active()||
       r.managed->projectiles.pending()||r.managed->melee.pending()||r.managed->zones.pending()||r.managed->controller.zone_pull_pending())return {};
    auto& p=*r.participant;u64 current{};const auto* armor=p.committed_jacket();
    if(!p.body_native_exact(current)||current!=step||!p.wound_clock_current(step)||!p.damage_wound_owner(armor))return {};
    auto state=r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
    if(!state||state->detector||!state->wounds||!state->metabolism||!state->psy_health_bits||
       bool(state->native_worn)!=bool(armor)||!managed_supply::world_drop::count_kind(*state,personal::Kind::jacket))return {};
    return state;
}
std::optional<personal::State> jacket_activation_state(Row& r,u64 step){
    const auto state=jacket_owner_state(r,step);if(!state||state->hand)return {};
    const auto owner=r.managed->role_life.mark(),bag=r.managed->ruck->pickup_bag();
    if(!pending_inventory::managed_jacket_activation_source(r.managed->exact,owner,bag,*state,!state->native_worn))return {};
    return state;
}
native_guest_action::Caps worn_pm_caps(Row& r,const personal::State& state){
    namespace na=native_guest_action;
    if(!state.native_worn||!r.managed||!r.managed->ruck||
       !pending_inventory::managed_worn_pm_source(r.managed->exact,r.managed->role_life.mark(),r.managed->ruck->pickup_bag(),state))return 0;
    return managed_supply::hand::project_worn(state,!state.hand)?(state.hand?na::holster_pm_cap:na::equip_pm_cap):0;
}
bool jacket_activation_ready(const Handle& h){
    auto* row=find(h);u64 step{};return row&&row->participant&&row->participant->body_native_exact(step)&&bool(jacket_activation_state(*row,step));
}
struct IndependentActionCaps{native_guest_action::Caps caps{};std::uint8_t consumption{},ground{},boxes{};bool extended_drop{},jacket{},echo{},medusa{},echo_active{},jacket_active{};};
std::optional<IndependentActionCaps> stamp_independent_actions(const Handle& h,const Lease& lease,const personal::Binding& binding,
    const StoryScope& exact,const lifetime::Mark& owner,const personal::State& state){
    namespace na=native_guest_action;
    auto* row=find(h);if(!row||!row->managed||!row->participant||!row->managed->role_life.mark().same(owner))return {};
    na::Caps caps=na::refresh_weapon_cap;
    const auto medkit=managed_medkit::installed_recipe(personal::Kind::medkit,true);
    if(medkit&&row->participant->medkit_treatment_ready(*medkit))caps|=na::use_medkit_cap;
    const auto bandage=managed_medkit::installed_recipe(personal::Kind::bandage,true);
    const bool treatment=bandage&&row->participant->medkit_treatment_ready(*bandage)&&managed_bandage_treatment_ready(h,lease,binding,exact);
    if(treatment)caps|=na::use_bandage_cap;
    const auto consumption=managed_consumption_mask(h,lease,binding,exact);
    namespace wp=managed_supply::world_pickup;namespace wd=managed_supply::world_drop;
    const auto can_pick=[&](personal::Kind kind){return bool(wp::project(state,kind));};
    const auto can_drop=[&](personal::Kind kind){return wd::count_kind(state,kind)&&pending_inventory::managed_world_ordinary_drop_available(exact,kind);};
    if(pending_inventory::managed_world_pickup_available(exact)&&resident_inventory::NativeSupply::private_recipe(personal::Kind::medkit)&&can_pick(personal::Kind::medkit))caps|=na::pickup_medkit_cap;
    if(pending_inventory::managed_world_bandage_available(exact)&&can_pick(personal::Kind::bandage))caps|=na::pickup_bandage_cap;
    if(can_drop(personal::Kind::medkit))caps|=na::drop_medkit_cap;
    if(can_drop(personal::Kind::bandage))caps|=na::drop_bandage_cap;
    const bool box_ready=pending_inventory::managed_world_box_available(exact);
    if(box_ready&&can_pick(personal::Kind::medkit))caps|=na::take_box_medkit_cap;
    if(box_ready&&can_pick(personal::Kind::bandage))caps|=na::take_box_bandage_cap;
    auto ground=managed_extended_supply_mask(exact),boxes=managed_expanded_box_mask(exact);
    // OV11 uses one mask for both directions. Keep aliases pickup-only;
    // never reinterpret an S_FOOD private plain CSE as its public script type.
    bool extended_drop=managed_extended_drop_ready(exact);
    for(unsigned n=0;n<na::extended_kinds.size();++n)
        if((ground&na::extended_bit(na::extended_action(n,false)))&&!pending_inventory::managed_world_ordinary_drop_available(exact,na::extended_kinds[n]))extended_drop=false;
    for(unsigned n=0;n<na::extended_kinds.size();++n){
        const auto kind=na::extended_kinds[n];const auto bit=na::extended_bit(na::extended_action(n,false));
        if(!can_pick(kind)&&!(extended_drop&&can_drop(kind)))ground&=~bit;
        if(!can_pick(kind))boxes&=~na::expanded_box_bit(na::expanded_box_action(n));
    }
    const bool jacket=managed_jacket_ready(h,lease,binding,exact),echo=managed_echo_ready(h,lease,binding,exact),medusa=managed_medusa_ready(h,lease,binding,exact);
    const bool echo_active=managed_echo_active_ready(h,lease,binding,exact);
    if(state.hand&&pending_inventory::managed_pm_hand_available(exact,false))caps|=na::holster_pm_cap;
    else if(!state.hand&&!state.detector&&pending_inventory::managed_pm_hand_available(exact,true))caps|=na::equip_pm_cap;
    const bool jacket_active=jacket_activation_ready(h);
    const bool ground_enabled=jacket_active||echo_active||jacket||echo||medusa||ground||boxes||bool(caps&(na::pickup_medkit_cap|na::pickup_bandage_cap|na::drop_medkit_cap|na::drop_bandage_cap|na::take_box_medkit_cap|na::take_box_bandage_cap|na::equip_pm_cap|na::holster_pm_cap));
    row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||
       !endpoint_.set_native_guest_action_host(lease,caps&~na::use_bandage_cap,true,ground_enabled))return {};
    (void)endpoint_.set_native_guest_treatment_host(lease,treatment);
    (void)endpoint_.set_native_guest_consumption_host(lease,consumption);
    (void)endpoint_.set_native_guest_extended_supply_host(lease,ground,extended_drop);
    (void)endpoint_.set_native_guest_expanded_boxes_host(lease,boxes);
    (void)endpoint_.set_native_guest_jacket_host(lease,jacket);
    (void)endpoint_.set_native_guest_echo_host(lease,echo);
    (void)endpoint_.set_native_guest_medusa_host(lease,medusa);
    (void)endpoint_.set_native_guest_echo_active_host(lease,echo_active);
    (void)endpoint_.set_native_guest_jacket_active_host(lease,jacket_active);
    return IndependentActionCaps{caps,consumption,ground,boxes,extended_drop,jacket,echo,medusa,echo_active,jacket_active};
}
// Capture the other real native bags, not their last UI inventory. The
// operation is synchronous on the owning game thread, so another guest's
// exact native children/slot state must be unchanged after this mutation.
struct IndependentEquipmentPeer{Lease lease;lifetime::Mark role,bag;personal::State inventory;const void* visual{};const void* form{};};
std::optional<std::vector<IndependentEquipmentPeer>> independent_equipment_peers(const Lease& selected,
    const std::vector<Endpoint::NativePartyMember>& party,u64 step){
    std::vector<IndependentEquipmentPeer> peers;peers.reserve(party.size());
    for(const auto& member:party){
        if(member.lease.same_lifetime(selected))continue;
        Row* row=nullptr;
        for(auto& candidate:rows_)if(candidate&&candidate->lease.same_lifetime(member.lease)){
            if(row)return {};row=&*candidate;
        }
        if(!row||!observer_action::same(row->member,member.binding)||!row->managed||!row->managed->ruck||!row->participant||
           row->managed->medkit_request||row->managed->drop_pending||row->managed->independent_ground||!complete_supply_scene(*row))return {};
        const auto mark=row->managed->role_life.mark(),bag=row->managed->ruck->pickup_bag();
        u64 physical{};if(!row->participant->body_native_exact(physical)||physical!=step||
           !pending_inventory::managed_medicine_custody_current(row->managed->exact,mark,bag))return {};
        const auto exact=[&](const auto& e){return exact_supply(*row,e);};
        auto inventory=row->managed->ruck->capture_inventory(exact);
        if(inventory&&inventory->outfit)inventory->native_worn=row->managed->ruck->capture_worn_identity(exact);
        // Peer raw bag has no physiology (the other body may not yet have
        // consumed this solver step); exact worn identity is separate.
        if(!inventory||(!inventory->outfit&&!pending_inventory::managed_state(*inventory))||
           (inventory->outfit&&(!inventory->native_worn||inventory->native_worn->logical!=inventory->outfit))||!complete_supply_scene(*row)||
           !row->managed->role_life.mark().same(mark)||!row->managed->ruck->pickup_bag().same(bag))return {};
        peers.push_back({member.lease,mark,bag,*inventory,row->participant->actor_->Visual(),row->participant->actor_->GetCForm()});
    }
    return peers.size()+1u==party.size()?std::optional<std::vector<IndependentEquipmentPeer>>{std::move(peers)}:std::nullopt;
}
static bool same_independent_equipment_peers(const std::vector<IndependentEquipmentPeer>& a,const std::vector<IndependentEquipmentPeer>& b){
    if(a.size()!=b.size())return false;
    for(std::size_t n=0;n<a.size();++n)
        if(!a[n].lease.same_lifetime(b[n].lease)||!a[n].role.same(b[n].role)||!a[n].bag.same(b[n].bag)||!(a[n].inventory==b[n].inventory)||a[n].visual!=b[n].visual||a[n].form!=b[n].form)return false;
    return true;
}
std::optional<std::vector<Endpoint::NativePartyMember>> jacket_party(const Handle& h,const Lease& lease,
        const personal::Binding& binding,const StoryScope& exact,u64 step){
    if(!endpoint_.native_guest_only_party_member(lease))return private_medicine_party(h,lease,binding,exact,step);
    auto* row=find(h);u64 actual{};const auto party=endpoint_.native_guest_party_members();
    if(!party||party->size()!=1||!party->front().lease.same_lifetime(lease)||!observer_action::same(party->front().binding,binding)||
       !row||!row->participant||!row->managed||!prepared_clients_exact()||staging_||
       !row->participant->body_native_exact(actual)||actual!=step||!acknowledged_motion(h,lease,binding,exact))return {};
    return party;
}
bool same_jacket_party(const std::vector<Endpoint::NativePartyMember>& a,const std::vector<Endpoint::NativePartyMember>& b){
    if(a.size()!=1||b.size()!=1)return same_private_medicine_party(a,b);
    return a[0].lease.same_lifetime(b[0].lease)&&observer_action::same(a[0].binding,b[0].binding)&&
        native_guest_role::follows(a[0].acknowledged.scope,b[0].acknowledged.scope)&&a[0].acknowledged.sequence<=b[0].acknowledged.sequence&&
        a[0].acknowledged.solved.role==b[0].acknowledged.solved.role&&a[0].acknowledged.solved.step<=b[0].acknowledged.solved.step;
}
bool stamp_jacket_only(const Lease& lease,const std::vector<Endpoint::NativePartyMember>& party,bool ready,native_guest_action::Caps pm=0){
    constexpr auto mask=native_guest_action::equip_pm_cap|native_guest_action::holster_pm_cap;
    return !(pm&~mask)&&endpoint_.set_native_guest_action_host(lease,native_guest_action::refresh_weapon_cap|pm,party.size()>1,party.size()>1)&&
        endpoint_.set_native_guest_jacket_active_host(lease,ready);
}
// Real local owner-serialized slot change. All physiological and inventory
// fields are compared; no peer supplies the item, skin, condition or ID.
native_guest_action::Outcome apply_jacket_activation(const Handle& h,const Lease& lease,const personal::Binding& binding,
        const StoryScope& exact,u64 step,const personal::State& before,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    const bool equip=verb==na::Verb::activate_jacket;
    const auto denied=known_supply_outcome(na::Status::denied,before);
    if(!na::jacket_active_verb(verb)||equip==bool(before.native_worn))return denied;
    auto* row=find(h);if(!row||!row->managed||!row->managed->ruck)return {na::Status::stale};
    const auto owner=row->managed->role_life.mark(),bag=row->managed->ruck->pickup_bag();
    const auto party=jacket_party(h,lease,binding,exact,step);if(!party)return denied;
    const auto peers=independent_equipment_peers(lease,*party,step);if(!peers)return denied;
    row=find(h);const auto live=row?jacket_activation_state(*row,step):std::nullopt;
    if(!live||!(*live==before)||!row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag))return denied;
    const auto recovery=[&]()->na::Outcome{
        (void)pending_inventory::managed_equipment_postcondition_fault(exact,owner);
        (void)endpoint_.set_native_guest_action_readonly_host(lease);return {na::Status::recovery};
    };
    try{
        const auto result=pending_inventory::activate_managed_jacket(exact,owner,bag,before,equip,[&]()->gear::Outcome{
            auto* r=find(h);if(!r||!r->managed||!r->participant||!r->managed->ruck||!gear::journal().owns(owner)||
               !r->managed->role_life.mark().same(owner)||!r->managed->ruck->pickup_bag().same(bag)||!complete_supply_scene(*r))return {gear::Status::recovery,{}};
            auto& p=*r->participant;auto& stock=*r->managed->ruck;
            const auto source=[&](const auto& e){return exact_supply(*r,e);};
            const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);};
            const auto prior=stock.capture(source);if(!prior||!(*prior==before)||!p.wound_clock_current(step))return {gear::Status::recovery,{}};
            auto projected=before;bool inverse_fault=false,applied=false;
            if(equip){
                applied=stock.visit_passive_jacket(source,owned,[&](auto& jacket,const auto& child,u16 logical,const auto& slot){
                    return p.jacket_skin_preflight(jacket,child,logical,slot,inverse_fault,[&](const personal::NativeWornOutfit& identity){
                        if(!gear::journal().owns(owner)||!complete_supply_scene(*r)||stock.exact_worn_jacket(source,owned)!=&jacket||
                           !p.wound_clock_current(step))return false;
                        auto actual=stock.capture_inventory(source);const auto wounds=p.capture_wounds(step,&jacket);
                        const auto metabolism=p.capture_metabolism(step,&jacket);const auto psyche=p.capture_psy(step,&jacket);
                        const auto survival=profile_survival(*r);
                        auto item=std::find_if(projected.items.begin(),projected.items.end(),[&](const auto& i){return i.id==logical&&i.kind==personal::Kind::jacket;});
                        if(!actual||!wounds||!metabolism||!psyche||!survival||item==projected.items.end()||
                           personal::condition_word(jacket.GetCondition())!=identity.condition_bits||!personal::exact_jacket_condition(*item,jacket.GetCondition()))return false;
                        projected.outfit=logical;projected.native_worn=identity;
                        auto native=std::find_if(actual->items.begin(),actual->items.end(),[&](const auto& i){return i.id==logical&&i.kind==personal::Kind::jacket;});
                        if(native==actual->items.end()||!personal::exact_jacket_condition(*native,jacket.GetCondition()))return false;
                        actual->native_worn=identity;actual->wounds=*wounds;actual->metabolism=*metabolism;actual->psy_health_bits=*psyche;actual->survival=*survival;
                        return *actual==projected&&pending_inventory::managed_worn_checkpoint_state(*actual);
                    },true);
                },true,owner);
            }else{
                projected.outfit=0;projected.native_worn.reset();
                applied=stock.visit_worn_jacket(source,owned,[&](auto& jacket,const auto& child,u16 logical,const auto& slot){
                    return p.jacket_skin_remove(jacket,child,logical,slot,inverse_fault,[&]{
                        const auto actual=stock.capture(source);return actual&&*actual==projected&&complete_supply_scene(*r)&&gear::journal().owns(owner);
                    });
                },owner);
            }
            const auto after=stock.capture(source);
            if(inverse_fault||!after||!complete_supply_scene(*r)||!gear::journal().owns(owner))return {gear::Status::recovery,{}};
            if(!applied)return *after==before?gear::Outcome{gear::Status::denied,after}:gear::Outcome{gear::Status::recovery,{}};
            return *after==projected?gear::Outcome{gear::Status::applied,after}:gear::Outcome{gear::Status::recovery,{}};
        });
        row=find(h);const auto fresh=jacket_party(h,lease,binding,exact,step);
        if(result.status==gear::Status::recovery||!result.state||!row||!row->managed||!row->managed->ruck||
           !row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag)||!fresh||!same_jacket_party(*party,*fresh))return recovery();
        const auto actual=jacket_activation_state(*row,step);const auto other=independent_equipment_peers(lease,*fresh,step);
        if(!actual||!(*actual==*result.state)||!other||!same_independent_equipment_peers(*peers,*other))return recovery();
        if(result.status==gear::Status::denied)return *actual==before?denied:recovery();
        if(result.status!=gear::Status::applied||bool(actual->native_worn)!=equip)return recovery();
        if(!stamp_jacket_only(lease,*fresh,true,worn_pm_caps(*row,*actual)))(void)endpoint_.set_native_guest_action_readonly_host(lease);
        auto reply=known_supply_outcome(na::Status::applied,*actual);
        reply.native_jacket_activate=equip;reply.native_jacket_deactivate=!equip;
        return na::valid(reply)&&na::matches_verb(verb,reply)?reply:recovery();
    }catch(...){return recovery();}
}
// Actual worn private PM idle slot hand/holster. No firing, reload,
// ammunition, arbitrary equipment, medicine or other member mutation.
native_guest_action::Outcome apply_worn_pm_hand(const Handle& h,const Lease& lease,const personal::Binding& binding,
        const StoryScope& exact,u64 step,const personal::State& before,native_guest_action::Verb verb){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    const bool equip=verb==na::Verb::equip_pm;
    const auto projected=managed_supply::hand::project_worn(before,equip);
    const auto denied=known_supply_outcome(na::Status::denied,before);
    auto* row=find(h);
    if((!equip&&verb!=na::Verb::holster_pm)||!projected||!row||!row->managed||!row->managed->ruck||
       !(worn_pm_caps(*row,before)&na::capability(verb)))return denied;
    const auto owner=row->managed->role_life.mark(),bag=row->managed->ruck->pickup_bag();
    const auto party=jacket_party(h,lease,binding,exact,step);if(!party)return denied;
    const auto peers=independent_equipment_peers(lease,*party,step);if(!peers)return denied;
    row=find(h);const auto live=row?jacket_owner_state(*row,step):std::nullopt;
    if(!live||!(*live==before)||!row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag))return denied;
    const auto recovery=[&]()->na::Outcome{
        (void)pending_inventory::managed_equipment_postcondition_fault(exact,owner);
        (void)endpoint_.set_native_guest_action_readonly_host(lease);return {na::Status::recovery};
    };
    try{
        const auto result=pending_inventory::activate_managed_worn_pm(exact,owner,bag,before,equip,[&]()->gear::Outcome{
            auto* r=find(h);if(!r||!r->managed||!r->participant||!r->managed->ruck||!gear::journal().owns(owner)||
               !r->managed->role_life.mark().same(owner)||!r->managed->ruck->pickup_bag().same(bag)||
               !r->participant->committed_jacket()||!r->participant->wound_clock_current(step)||!complete_supply_scene(*r))return {gear::Status::recovery,{}};
            const auto* visual=r->participant->actor_->Visual();const auto* form=r->participant->actor_->GetCForm();
            auto& stock=*r->managed->ruck;
            const auto result=stock.set_carried_pm_hand(before,equip,[&](const auto& e){return exact_supply(*r,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);});
            if(r->participant->actor_->Visual()!=visual||r->participant->actor_->GetCForm()!=form||!complete_supply_scene(*r)||
               !gear::journal().owns(owner))return {gear::Status::recovery,{}};
            return result;
        });
        row=find(h);const auto fresh=jacket_party(h,lease,binding,exact,step);
        if(result.status==gear::Status::recovery||!result.state||!row||!row->managed||!row->managed->ruck||
           !row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag)||!fresh||!same_jacket_party(*party,*fresh))return recovery();
        const auto after=jacket_owner_state(*row,step);const auto others=independent_equipment_peers(lease,*fresh,step);
        if(!after||!(*after==*result.state)||!others||!same_independent_equipment_peers(*peers,*others))return recovery();
        if(result.status==gear::Status::denied)return *after==before?denied:recovery();
        if(result.status!=gear::Status::applied||!(*after==*projected))return recovery();
        const auto previous=known_supply_outcome(na::Status::idle,before,na::capability(verb));
        auto reply=known_supply_outcome(na::Status::applied,*after);
        if(!na::valid(previous)||!na::weapon_follows(verb,previous,reply)||!na::valid(reply))return recovery();
        if(!stamp_jacket_only(lease,*fresh,bool(jacket_activation_state(*row,step)),worn_pm_caps(*row,*after)))
            (void)endpoint_.set_native_guest_action_readonly_host(lease);
        return reply;
    }catch(...){return recovery();}
}
// A genuinely worn owner can hold/holster its own PM and take the coat off
// only after holstering. Ordinary item/medicine and firing stay closed.
void managed_worn_jacket_frame(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;
    auto* row=find(h);u64 step{};
    if(!row||!row->managed||!row->participant||!row->participant->body_native_exact(step))return;
    const auto exact=row->managed->exact;const auto owner=row->managed->role_life.mark();
    const auto party=jacket_party(h,lease,binding,exact,step);
    const auto state=jacket_owner_state(*row,step);
    if(!party||!state||!state->native_worn||!stamp_jacket_only(lease,*party,bool(jacket_activation_state(*row,step)),worn_pm_caps(*row,*state))){
        (void)endpoint_.set_native_guest_action_readonly_host(lease);return;
    }
    (void)endpoint_.handle_native_guest_action(lease,[&](const na::Accepted& accepted)->na::Outcome{
        auto* current=find(h);
        if(!current||!current->managed||!current->managed->role_life.mark().same(owner)||!accepted.lease().same_lifetime(lease)||
           !accepted.live(managed_action_now())||!acknowledged_motion(h,lease,binding,exact))return {na::Status::stale};
        const auto before=jacket_owner_state(*current,step);if(!before||!before->native_worn)return {na::Status::denied};
        const auto verb=accepted.request().verb;
        if(na::subscription(verb)||verb==na::Verb::refresh_weapon)return known_supply_outcome(na::subscription(verb)?na::Status::idle:na::Status::applied,*before);
        if(verb==na::Verb::equip_pm||verb==na::Verb::holster_pm)return apply_worn_pm_hand(h,lease,binding,exact,step,*before,verb);
        return verb==na::Verb::deactivate_jacket&&jacket_activation_state(*current,step)?apply_jacket_activation(h,lease,binding,exact,step,*before,verb):na::Outcome{na::Status::denied};
    });
}
native_guest_action::Outcome apply_independent_equipment(const Handle& h,const Lease& lease,const personal::Binding& binding,
    const StoryScope& exact,const lifetime::Mark& owner,u64 step,const std::vector<Endpoint::NativePartyMember>& party,
    const personal::State& before,native_guest_action::Verb verb,const IndependentActionCaps& stamped){
    namespace na=native_guest_action;namespace gear=managed_supply::reload;
    const bool echo=na::echo_active_verb(verb),pm=verb==na::Verb::equip_pm||verb==na::Verb::holster_pm;
    if(!echo&&!pm)return {na::Status::denied};
    const bool equip=verb==na::Verb::activate_echo||verb==na::Verb::equip_pm;
    const auto denied=known_supply_outcome(na::Status::denied,before);
    if(echo?(!stamped.echo_active||!managed_echo_active_ready(h,lease,binding,exact)):
       (!(stamped.caps&na::capability(verb))||!pending_inventory::managed_pm_hand_available(exact,equip)))return denied;
    const auto projected=echo?managed_supply::echo_active::project(before,equip):managed_supply::hand::project(before,equip);
    if(!projected)return denied;
    auto* row=find(h);if(!row||!row->managed||!row->managed->ruck||!row->managed->role_life.mark().same(owner))return {na::Status::stale};
    const auto bag=row->managed->ruck->pickup_bag();
    const auto peers=independent_equipment_peers(lease,party,step);if(!peers)return denied;
    const auto current=private_medicine_party(h,lease,binding,exact,step);
    row=find(h);if(!current||!same_private_medicine_party(party,*current)||!row||!row->managed||!row->managed->ruck||
       !row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag))return {na::Status::stale};
    const auto live=private_medicine_ready(*row,step);if(!live||!(*live==before))return denied;
    auto recovery=[&]()->na::Outcome{
        (void)pending_inventory::managed_equipment_postcondition_fault(exact,owner);
        (void)endpoint_.set_native_guest_action_readonly_host(lease);
        return {na::Status::recovery};
    };
    try{
        // Both actual providers retain the exact child and own Handoff,
        // journal the real slot move and prove the inverse on refusal.
        const auto result=echo?pending_inventory::managed_echo_active(exact,equip):pending_inventory::managed_pm_hand(exact,equip);
        if(result.status==gear::Status::recovery)return recovery();
        const auto fresh=private_medicine_party(h,lease,binding,exact,step);
        row=find(h);if(!fresh||!same_private_medicine_party(party,*fresh)||!row||!row->managed||!row->managed->ruck||
           !row->managed->role_life.mark().same(owner)||!row->managed->ruck->pickup_bag().same(bag))return recovery();
        const auto actual=private_medicine_ready(*row,step);
        const auto other=independent_equipment_peers(lease,*fresh,step);
        if(!actual||!other||!same_independent_equipment_peers(*peers,*other))return recovery();
        if(result.status==gear::Status::denied){
            if(!(*actual==before)||(result.state&&!(*result.state==*actual)))return recovery();
            return denied;
        }
        if(result.status!=gear::Status::applied||!result.state||!(*result.state==*actual)||!(*actual==*projected))return recovery();
        auto applied=known_supply_outcome(na::Status::applied,*actual);
        if(echo){applied.native_echo_activate=equip;applied.native_echo_deactivate=!equip;}
        else{
            const auto prior=known_supply_outcome(na::Status::idle,before,na::capability(verb));
            if(!na::valid(prior)||!na::weapon_follows(verb,prior,applied))return recovery();
        }
        if(applied.status!=na::Status::applied||!na::matches_verb(verb,applied)||!na::valid(applied))return recovery();
        if(!stamp_independent_actions(h,lease,binding,exact,owner,*actual))(void)endpoint_.set_native_guest_action_readonly_host(lease,true);
        return applied;
    }catch(...){return recovery();}
}
void managed_independent_ground_poll(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;namespace wd=managed_supply::world_drop;
    auto* r=find(h);if(!r||!r->managed||!r->managed->independent_ground||!r->managed->drop_pending||!r->managed->story)return;
    const auto mark=r->managed->role_life.mark();const auto retained=*r->managed->independent_ground;
    // Exact world adoption or removal has already begun. Revoke new mutations, preserve
    // its exact historical receipt even if another guest has left.
    (void)endpoint_.set_native_guest_action_readonly_host(lease);
    if(!managed_action_context())return;
    const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
    if(!admitted||!acknowledged_motion(h,lease,binding,*admitted))return;
    r=find(h);if(!r||!r->managed||!r->managed->independent_ground||!r->managed->role_life.mark().same(mark)||
       !guest_story::same_owner_scope(*admitted,r->managed->exact)||!r->managed->independent_ground->same(retained))return;
    const auto* pickup=std::get_if<pending_inventory::PickupKey>(&retained.key);
    const auto* drop=std::get_if<pending_inventory::DropKey>(&retained.key);
    const auto op=private_ground_operation(retained.verb);
    const bool key_matches=op&&(op->drop?(drop&&drop->kind==op->kind&&!op->box):
        (pickup&&pickup->kind==op->kind&&bool(pickup->box)==op->box));
    const auto result=!key_matches?wd::Outcome{wd::Status::recovery}:drop?
        pending_inventory::poll_managed_ground_drop(*admitted,mark,*drop):pending_inventory::poll_managed_ground_pickup(*admitted,mark,*pickup);
    if(result.status==wd::Status::pending)return;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(mark)||!r->managed->independent_ground)return;
    auto outcome=world_drop_outcome(result);
    const auto state=managed_medkit_inventory(*r);
    bool applied=false;
    const bool extended=na::extended_verb(retained.verb)||na::expanded_box_verb(retained.verb)||
        retained.verb==na::Verb::pickup_jacket||retained.verb==na::Verb::pickup_echo||retained.verb==na::Verb::pickup_medusa;
    if(result.status==wd::Status::applied&&key_matches&&state&&
       (op->drop?unsigned(retained.before)==wd::count_kind(*state,op->kind)+1u:wd::count_kind(*state,op->kind)==unsigned(retained.before)+1u)&&
       (extended?(result.moved_kind==op->kind&&result.moved_before==retained.before&&result.moved_drop==op->drop&&result.moved_box==op->box):
            (result.moved_kind==personal::Kind{}&&!result.moved_box&&!result.moved_drop))&&
       !pending_inventory::managed_world_drop_blocked()){
        auto complete=known_supply_outcome(na::Status::applied,*state);
        if(outcome.inventory_known&&outcome.bandages_known&&outcome.extended.known&&outcome.jacket_known&&outcome.echo_known&&outcome.medusa_known&&
           complete.inventory_known&&complete.medkits==outcome.medkits&&complete.bandages==outcome.bandages&&complete.extended.counts==outcome.extended.counts&&
           complete.jacket_carried==outcome.jacket_carried&&complete.echo_carried==outcome.echo_carried&&complete.medusa_carried==outcome.medusa_carried){
            complete.native_extended_code=outcome.native_extended_code;complete.native_extended_before=outcome.native_extended_before;
            complete.native_box_code=outcome.native_box_code;complete.native_box_before=outcome.native_box_before;
            complete.native_jacket_pickup=outcome.native_jacket_pickup;complete.native_echo_pickup=outcome.native_echo_pickup;
            complete.native_medusa_pickup=outcome.native_medusa_pickup;
            if(na::matches_verb(retained.verb,complete)&&na::valid(complete)){outcome=complete;applied=true;}
        }
    }
    if(!applied){
        (void)pending_inventory::managed_world_postcondition_fault(*admitted,mark);
        outcome={na::Status::recovery};
    }
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(mark))return;
    r->managed->drop_pending=false;r->managed->independent_ground.reset();
    r->managed->action_receipt=outcome;
    const bool settled=endpoint_.complete_native_guest_action(lease,outcome);
    if(settled)r->managed->action_receipt.reset();
    // The historical native effect is settled first, so a now-full bag
    // can return to medicine-only mode even though its old world receipt
    // is still queued for reliable delivery. Never replay the old begin.
    if(applied&&state){
        (void)endpoint_.set_native_guest_action_readonly_host(lease,true);
        u64 step{};
        if(settled&&r->participant&&r->participant->body_native_exact(step)&&private_medicine_party(h,lease,binding,*admitted,step)){
            r=find(h);
            if(r&&r->managed&&r->managed->role_life.mark().same(mark)&&private_medicine_ready(*r,step))
                if(!stamp_independent_actions(h,lease,binding,*admitted,mark,*state))
                    (void)endpoint_.set_native_guest_action_readonly_host(lease,true);
        }
    }
}
// Separate closed private medicine and ordinary supply transfer owner lane.
void managed_independent_medicine_frame(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    if(auto* row=find(h);row&&row->participant&&row->participant->committed_jacket()){managed_worn_jacket_frame(h,lease,binding);return;}
    auto* r=find(h);
    if(r&&r->managed&&r->managed->independent_ground){managed_independent_ground_poll(h,lease,binding);return;}
    if(!r||!r->managed||!r->managed->story||!r->participant||!managed_action_context()){
        (void)endpoint_.set_native_guest_action_readonly_host(lease);return;
    }
    if(r->managed->action_receipt){
        if(endpoint_.complete_native_guest_action(lease,*r->managed->action_receipt))r->managed->action_receipt.reset();
        if(r->managed->action_receipt)return;
    }
    if(r->managed->medkit_request)return;
    const auto exact=r->managed->exact;const auto owner=r->managed->role_life.mark();u64 step{};
    if(!r->participant->body_native_exact(step)){managed_readonly_action_frame(h,lease,binding);return;}
    const auto party=private_medicine_party(h,lease,binding,exact,step);
    r=find(h);if(!party||!r||!r->managed||!r->managed->role_life.mark().same(owner)||!r->participant||
       !acknowledged_motion(h,lease,binding,exact)){managed_readonly_action_frame(h,lease,binding);return;}
    r=find(h);
    auto state=r&&r->managed&&r->managed->role_life.mark().same(owner)?private_medicine_ready(*r,step):std::nullopt;
    if(state&&state->detector&&r&&r->managed&&(!r->managed->echo_scan_at||managed_action_now()-r->managed->echo_scan_at>=200)){
        // Host's actual original scan, one independent native detector per
        // proven body; stock repeated visibility only refreshes its timer.
        const auto idle=std::none_of(rows_.begin(),rows_.end(),[](const auto& row){return row&&row->managed&&
            (row->managed->medkit_request||row->managed->drop_pending||row->managed->independent_ground);});
        if(idle){
            const auto peers=independent_equipment_peers(lease,*party,step);
            if(peers){
                managed_echo_scan(h,lease,binding);
                const auto after_party=private_medicine_party(h,lease,binding,exact,step);
                r=find(h);const auto after=r&&r->managed&&r->managed->role_life.mark().same(owner)?private_medicine_ready(*r,step):std::nullopt;
                const auto after_peers=after_party?independent_equipment_peers(lease,*after_party,step):std::nullopt;
                if(!after_party||!same_private_medicine_party(*party,*after_party)||!after||!(*state==*after)||!after_peers||
                   !same_independent_equipment_peers(*peers,*after_peers)){
                    // A scan is never permission to modify a private bag.
                    // A genuine cross-bag inequality is a local fault.
                    if((after&& !(*state==*after))||(after_peers&&!same_independent_equipment_peers(*peers,*after_peers)))
                        (void)pending_inventory::managed_equipment_postcondition_fault(exact,owner);
                    managed_readonly_action_frame(h,lease,binding);return;
                }
                state=std::move(after);
            }
        }
    }
    const auto stamped=state?stamp_independent_actions(h,lease,binding,exact,owner,*state):std::nullopt;
    if(!stamped){managed_readonly_action_frame(h,lease,binding);return;}
    const auto caps=stamped->caps;const auto consumption=stamped->consumption;
    (void)endpoint_.handle_native_guest_action(lease,[&](const na::Accepted& accepted)->na::Outcome{
        auto* row=find(h);if(!row||!row->managed||!row->managed->story||!row->managed->role_life.mark().same(owner)||
           !accepted.lease().same_lifetime(lease)||!accepted.live(managed_action_now()))return {na::Status::stale};
        const auto granted=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,binding));
        if(!granted||!guest_story::same_owner_scope(*granted,exact)||!acknowledged_motion(h,lease,binding,*granted))return {na::Status::stale};
        auto accepted_party=private_medicine_party(h,lease,binding,exact,step);
        row=find(h);if(!accepted_party||!same_private_medicine_party(*party,*accepted_party)||!row||!row->managed||
           !row->managed->role_life.mark().same(owner)||!row->participant||row->managed->medkit_request||row->managed->action_receipt)return {na::Status::stale};
        const auto ack=endpoint_.native_guest_role_current(lease);const auto& req=accepted.request().ack;
        if(!ack||!nr::follows(req.scope,ack->scope)||req.sequence>ack->sequence||req.solved.role!=ack->solved.role||req.solved.step>ack->solved.step)return {na::Status::stale};
        const auto before=private_medicine_ready(*row,step);if(!before)return {na::Status::denied};
        row=find(h);if(!row||!row->managed||!row->participant||!row->managed->role_life.mark().same(owner))return {na::Status::stale};
        const auto denied=known_supply_outcome(na::Status::denied,*before);const auto verb=accepted.request().verb;
        if(na::subscription(verb))return known_supply_outcome(na::Status::idle,*before,caps);
        if(verb==na::Verb::refresh_weapon)return managed_refresh_with_jacket_audit(h,lease,binding,exact,*before);
        if(na::jacket_active_verb(verb))return stamped->jacket_active?apply_jacket_activation(h,lease,binding,exact,step,*before,verb):denied;
        if(na::echo_active_verb(verb)||verb==na::Verb::equip_pm||verb==na::Verb::holster_pm)
            return apply_independent_equipment(h,lease,binding,exact,owner,step,*accepted_party,*before,verb,*stamped);
        if(const auto op=private_ground_operation(verb)){
            namespace wd=managed_supply::world_drop;namespace wp=managed_supply::world_pickup;
            if(verb==na::Verb::pickup_jacket?!stamped->jacket||!managed_jacket_ready(h,lease,binding,exact):
               verb==na::Verb::pickup_echo?!stamped->echo||!managed_echo_ready(h,lease,binding,exact):
               verb==na::Verb::pickup_medusa?!stamped->medusa||!managed_medusa_ready(h,lease,binding,exact):
               na::expanded_box_verb(verb)?!(stamped->boxes&na::expanded_box_bit(verb)):
               na::extended_verb(verb)?(!(stamped->ground&na::extended_bit(verb))||(op->drop&&!stamped->extended_drop)):
               !(caps&na::capability(verb)))return denied;
            if(pending_inventory::managed_world_drop_blocked()||
               (op->drop?!pending_inventory::managed_world_ordinary_drop_available(exact,op->kind):
                 (!wp::project(*before,op->kind)||(op->box&&!pending_inventory::managed_world_box_available(exact)))))return denied;
            row=find(h);if(!row||!row->managed||!row->managed->ruck||!row->managed->role_life.mark().same(owner))return {na::Status::stale};
            for(const auto& other:rows_)if(other&&(&*other)!=row&&other->managed&&
                (other->managed->medkit_request||other->managed->drop_pending||other->managed->independent_ground))return denied;
            const auto bag=row->managed->ruck->pickup_bag();const auto count=wd::count_kind(*before,op->kind);
            if((op->drop?!count:count>=personal::capacity)||!pending_inventory::managed_medicine_custody_current(exact,owner,bag))return denied;
            // Actual native custody transaction under the common journal:
            // direct CSE adoption, real loose removal, or full exact stock
            // container roster removal. Nothing is selected by peer ID.
            const auto result=op->drop?pending_inventory::begin_managed_world_drop(exact,op->kind):op->box?
                pending_inventory::begin_managed_box_pickup(exact,op->kind):pending_inventory::begin_managed_world_pickup(exact,op->kind);
            row=find(h);if(!row||!row->managed||!row->managed->ruck||!row->managed->role_life.mark().same(owner)||
               !row->managed->ruck->pickup_bag().same(bag))return {na::Status::recovery};
            if(result.status==wd::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);if(actual&&*actual==*before)return denied;
            }else if(result.status==wd::Status::pending){
                std::optional<ManagedState::IndependentGround::Key> key;
                if(op->drop){if(const auto native=pending_inventory::managed_guest_ground_drop_ticket(exact,owner,bag,op->kind))key=*native;}
                else if(const auto native=pending_inventory::managed_guest_ground_pickup_ticket(exact,owner,bag,op->kind,op->box);native&&bool(native->box)==op->box)key=*native;
                if(key){
                    row->managed->independent_ground.emplace(ManagedState::IndependentGround{*key,verb,static_cast<std::uint8_t>(count)});
                    row->managed->drop_pending=true;
                    return {na::Status::pending};
                }
            }
            (void)pending_inventory::managed_world_postcondition_fault(exact,owner);return {na::Status::recovery};
        }
        if(na::treatment_verb(verb)){
            const auto kind=na::bandage_treatment(verb)?personal::Kind::bandage:personal::Kind::medkit;
            const auto installed=managed_medkit::installed_recipe(kind,true);
            if(!(caps&na::capability(verb))||!installed||!row->participant->medkit_treatment_ready(*installed)||
               (kind==personal::Kind::bandage&&before->wounds->rows.empty())||
               !managed_supply::world_drop::count_kind(*before,kind))return denied;
        }else if(na::consume_verb(verb)){
            if(!(consumption&na::consume_bit(verb))||!(managed_consumption_mask(h,lease,binding,exact)&na::consume_bit(verb))||
               !managed_supply::world_drop::count_kind(*before,na::extended_kinds[na::consume_index(verb)]))return denied;
        }else return denied;
        row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||row->managed->medkit_request)return {na::Status::stale};
        row->managed->medkit_party=std::move(*accepted_party);
        row->managed->medkit_request.emplace(accepted);return {na::Status::pending};
    });
}
void managed_action_frame(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    if(auto* row=find(h);row&&row->participant&&row->participant->committed_jacket()){managed_worn_jacket_frame(h,lease,binding);return;}
    // Historical shared custody remains owned by this exact live role
    // whether or not a different member has since retired.
    if(auto* row=find(h);row&&row->managed&&row->managed->independent_ground){managed_independent_ground_poll(h,lease,binding);return;}
    // A prepared/pending second socket is not a sole physical party.
    // Revoke broad provider readiness before even reading Echo/world lanes.
    if(!endpoint_.native_guest_only_party_member(lease)){managed_readonly_action_frame(h,lease,binding);return;}
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!managed_action_context())return;
    managed_echo_scan(h,lease,binding);
    r=find(h);if(!r||!r->managed||!managed_action_context())return;
    if(r->managed->action_receipt){
        const auto mask=r->managed->action_receipt->status==na::Status::recovery?std::uint8_t{}:managed_extended_supply_mask(r->managed->exact);
        (void)endpoint_.set_native_guest_extended_supply_host(lease,mask,managed_extended_drop_ready(r->managed->exact));
        (void)endpoint_.set_native_guest_expanded_boxes_host(lease,r->managed->action_receipt->status==na::Status::recovery?std::uint8_t{}:managed_expanded_box_mask(r->managed->exact));
        (void)endpoint_.set_native_guest_consumption_host(lease,r->managed->action_receipt->status==na::Status::recovery?std::uint8_t{}:managed_consumption_mask(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_jacket_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_jacket_ready(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_jacket_drop_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_jacket_drop_ready(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_echo_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_echo_ready(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_echo_drop_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_echo_drop_ready(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_echo_active_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_echo_active_ready(h,lease,binding,r->managed->exact));
        (void)endpoint_.set_native_guest_medusa_host(lease,r->managed->action_receipt->status!=na::Status::recovery&&managed_medusa_ready(h,lease,binding,r->managed->exact));
        if(endpoint_.complete_native_guest_action(lease,*r->managed->action_receipt))r->managed->action_receipt.reset();
    }
    if(r->managed->drop_pending){
        // A stock promotion may later acquire its true online object. Poll
        // only that exact retained native operation, never run begin again.
        const auto mark=r->managed->role_life.mark();
        const auto admitted=guest_story::native::verified_managed_motion_scope(*r->managed->story,controller_witness(h,lease,binding));
        if(!admitted||!acknowledged_motion(h,lease,binding,*admitted))return;
        r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(mark)||
           !guest_story::same_owner_scope(*admitted,r->managed->exact))return;
        auto outcome=world_drop_outcome(pending_inventory::poll_managed_world_drop(*admitted));
        r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(mark))return;
        if(outcome.status==na::Status::pending)return;
        // Supply-only provider receipts already proved native counts. The
        // negotiated weapon extension independently re-reads the exact same
        // actual bag instead of carrying stale magazine state across a drop.
        if(outcome.status==na::Status::applied||outcome.status==na::Status::denied){
            const bool applied=outcome.status==na::Status::applied;
            const auto incomplete=[&](){return na::Outcome{applied?na::Status::recovery:na::Status::denied};};
            if(const auto state=managed_medkit_inventory(*r)){
                auto complete=known_supply_outcome(outcome.status,*state);
                if(complete.inventory_known&&(!outcome.inventory_known||complete.medkits==outcome.medkits)&&
                   (!outcome.bandages_known||complete.bandages==outcome.bandages)&&
                   (!outcome.extended.known||(complete.extended.known&&complete.extended.counts==outcome.extended.counts))&&
                   (!outcome.jacket_known||(complete.jacket_known&&complete.jacket_carried==outcome.jacket_carried))&&
                   (!outcome.echo_known||(complete.echo_known&&complete.echo_carried==outcome.echo_carried))&&
                   (!outcome.medusa_known||(complete.medusa_known&&complete.medusa_carried==outcome.medusa_carried))){
                    complete.native_extended_code=outcome.native_extended_code;complete.native_extended_before=outcome.native_extended_before;
                    complete.native_jacket_pickup=outcome.native_jacket_pickup;complete.native_jacket_drop=outcome.native_jacket_drop;complete.native_echo_pickup=outcome.native_echo_pickup;complete.native_echo_drop=outcome.native_echo_drop;
                    complete.native_medusa_pickup=outcome.native_medusa_pickup;
                    complete.native_box_code=outcome.native_box_code;complete.native_box_before=outcome.native_box_before;
                    const bool box_matches=!complete.native_box_code||
                        na::matches_verb(na::expanded_box_action(complete.native_box_code-1u),complete);
                    const bool jacket_matches=(!complete.native_jacket_pickup||na::matches_verb(na::Verb::pickup_jacket,complete))&&
                        (!complete.native_jacket_drop||na::matches_verb(na::Verb::drop_jacket,complete));
                    const bool echo_matches=(!complete.native_echo_pickup||na::matches_verb(na::Verb::pickup_echo,complete))&&
                        (!complete.native_echo_drop||na::matches_verb(na::Verb::drop_echo,complete));
                    const bool medusa_matches=!complete.native_medusa_pickup||na::matches_verb(na::Verb::pickup_medusa,complete);
                    outcome=na::valid(complete)&&jacket_matches&&box_matches&&echo_matches&&medusa_matches?complete:incomplete();
                }else outcome=incomplete();
            }else outcome=incomplete();
            if(outcome.status==na::Status::applied&&(r->managed->jacket_pending!=outcome.native_jacket_pickup||r->managed->jacket_drop_pending!=outcome.native_jacket_drop||r->managed->echo_pending!=outcome.native_echo_pickup||r->managed->echo_drop_pending!=outcome.native_echo_drop||
               r->managed->medusa_pending!=outcome.native_medusa_pickup||r->managed->box_pending!=outcome.native_box_code))outcome={na::Status::recovery};
        }
        // The native provider is no longer pending. Re-stamp this exact role
        // before the historical receipt is queued; stale caps cannot strand
        // an otherwise valid next inventory press.
        if(outcome.status==na::Status::recovery)(void)pending_inventory::managed_world_postcondition_fault(*admitted,mark);
        (void)endpoint_.set_native_guest_extended_supply_host(lease,outcome.status==na::Status::recovery?std::uint8_t{}:managed_extended_supply_mask(*admitted),managed_extended_drop_ready(*admitted));
        (void)endpoint_.set_native_guest_expanded_boxes_host(lease,outcome.status==na::Status::recovery?std::uint8_t{}:managed_expanded_box_mask(*admitted));
        r->managed->drop_pending=false;r->managed->jacket_pending=false;r->managed->jacket_drop_pending=false;r->managed->echo_pending=false;r->managed->echo_drop_pending=false;r->managed->medusa_pending=false;r->managed->box_pending=0;
        (void)endpoint_.set_native_guest_consumption_host(lease,outcome.status==na::Status::recovery?std::uint8_t{}:managed_consumption_mask(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_jacket_host(lease,outcome.status!=na::Status::recovery&&managed_jacket_ready(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_jacket_drop_host(lease,outcome.status!=na::Status::recovery&&managed_jacket_drop_ready(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_echo_host(lease,outcome.status!=na::Status::recovery&&managed_echo_ready(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_echo_drop_host(lease,outcome.status!=na::Status::recovery&&managed_echo_drop_ready(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_echo_active_host(lease,outcome.status!=na::Status::recovery&&managed_echo_active_ready(h,lease,binding,*admitted));
        (void)endpoint_.set_native_guest_medusa_host(lease,outcome.status!=na::Status::recovery&&managed_medusa_ready(h,lease,binding,*admitted));r->managed->action_receipt=outcome;
        if(endpoint_.complete_native_guest_action(lease,outcome))r->managed->action_receipt.reset();
        return;
    }
    if(r->managed->medkit_request||r->managed->action_receipt||pending_inventory::managed_world_drop_blocked())return;
    const auto exact_scope=r->managed->exact;
    const bool jacket_active=jacket_activation_ready(h);
    const auto action_caps=managed_action_caps(h,lease,binding,exact_scope)|(jacket_active?na::refresh_weapon_cap:0);
    if(!endpoint_.set_native_guest_action_host(lease,action_caps&~na::use_bandage_cap,false))return;
    // K is scoped to this exact verified owner, never to the host's other
    // guest rows or a global capability mask. U remains read-only inventory.
    (void)endpoint_.set_native_guest_treatment_host(lease,(action_caps&na::use_bandage_cap)!=0);
    (void)endpoint_.set_native_guest_extended_supply_host(lease,managed_extended_supply_mask(exact_scope),managed_extended_drop_ready(exact_scope));
    (void)endpoint_.set_native_guest_expanded_boxes_host(lease,managed_expanded_box_mask(exact_scope));
    (void)endpoint_.set_native_guest_consumption_host(lease,managed_consumption_mask(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_jacket_host(lease,managed_jacket_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_jacket_drop_host(lease,managed_jacket_drop_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_echo_host(lease,managed_echo_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_echo_drop_host(lease,managed_echo_drop_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_echo_active_host(lease,managed_echo_active_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_medusa_host(lease,managed_medusa_ready(h,lease,binding,exact_scope));
    (void)endpoint_.set_native_guest_jacket_active_host(lease,jacket_active);
    update_managed_combat_caps(h,lease,binding);
    const bool handled=endpoint_.handle_native_guest_action(lease,[&](const na::Accepted& accepted)->na::Outcome{
        auto* row=find(h);if(!row||!row->managed||!row->managed->story||!accepted.lease().same_lifetime(lease)||!accepted.live(managed_action_now()))return {na::Status::stale};
        const auto owner=row->managed->role_life.mark();
        const auto admitted=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,binding));
        if(!admitted||!acknowledged_motion(h,lease,binding,*admitted))return {na::Status::stale};
        row=find(h);if(!row||!row->managed||!row->participant||!row->managed->role_life.mark().same(owner)||
           !guest_story::same_owner_scope(*admitted,row->managed->exact)||!managed_action_context()||pending_inventory::managed_world_drop_blocked())return {na::Status::stale};
        const auto ack=endpoint_.native_guest_role_current(lease);const auto& req=accepted.request().ack;
        if(!ack||!nr::follows(req.scope,ack->scope)||req.sequence>ack->sequence||req.solved.role!=ack->solved.role||req.solved.step>ack->solved.step)return {na::Status::stale};
        const auto before=managed_medkit_inventory(*row);if(!before)return {na::Status::denied};
        const auto verb=accepted.request().verb;
        const auto denied=known_supply_outcome(na::Status::denied,*before);
        auto caps=managed_action_caps(h,lease,binding,*admitted);
        if(managed_combat_ready(h,lease,binding)){
            caps|=na::fire_pm_cap;
            if(managed_combat_ready(h,lease,binding,true))caps|=na::flight_pm_cap;
        }
        row=find(h);if(!row||!row->managed||!row->participant||!row->managed->role_life.mark().same(owner))return {na::Status::stale};
        if(na::subscription(verb))return known_supply_outcome(na::Status::idle,*before,caps);
        if(verb==na::Verb::refresh_weapon)return (caps&na::refresh_weapon_cap)?managed_refresh_with_jacket_audit(h,lease,binding,*admitted,*before):denied;
        if(row->managed->medkit.active()||row->managed->medkit_fault)return denied;
        if(na::jacket_active_verb(verb)){u64 step{};return jacket_active&&row->participant->body_native_exact(step)?apply_jacket_activation(h,lease,binding,*admitted,step,*before,verb):denied;}
        if(verb==na::Verb::pickup_jacket){
            if(!denied.jacket_known||denied.jacket_carried||!managed_jacket_ready(h,lease,binding,*admitted))return denied;
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_pickup(*admitted,personal::Kind::jacket));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            // The real stock server and Level removal must both complete
            // before a protected CStalkerOutfit child can be credited.
            row->managed->drop_pending=outcome.status==na::Status::pending;row->managed->jacket_pending=row->managed->drop_pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            if(outcome.status==na::Status::applied){ // no synchronous begin is a removal/credit receipt
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            return outcome;
        }
        if(verb==na::Verb::drop_jacket){
            if(!denied.jacket_known||!denied.jacket_carried||!managed_jacket_drop_ready(h,lease,binding,*admitted))return denied;
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_drop(*admitted,personal::Kind::jacket));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            // Same actual CSE and ID have entered stock custody. Success
            // remains pending until actual online Level source + palette.
            row->managed->drop_pending=outcome.status==na::Status::pending;row->managed->jacket_drop_pending=row->managed->drop_pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            if(outcome.status==na::Status::applied){
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            return outcome;
        }
        if(verb==na::Verb::pickup_medusa){
            if(!denied.medusa_known||denied.medusa_carried||!managed_medusa_ready(h,lease,binding,*admitted))return denied;
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_pickup(*admitted,personal::Kind::medusa));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            // Never succeed from the initial native request. Actual source
            // removal and protected inventory credit complete asynchronously.
            row->managed->drop_pending=outcome.status==na::Status::pending;row->managed->medusa_pending=row->managed->drop_pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            if(outcome.status==na::Status::applied){
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            return outcome;
        }
        if(verb==na::Verb::pickup_echo){
            if(!denied.echo_known||denied.echo_carried||!managed_echo_ready(h,lease,binding,*admitted))return denied;
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_pickup(*admitted,personal::Kind::echo));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            // Actual server and Level removal first, native passive credit
            // second. No success while the original world child exists.
            row->managed->drop_pending=outcome.status==na::Status::pending;row->managed->echo_pending=row->managed->drop_pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            if(outcome.status==na::Status::applied){
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            return outcome;
        }
        if(na::echo_active_verb(verb)){
            const bool equip=verb==na::Verb::activate_echo;
            namespace gear=managed_supply::echo_active;
            if(!denied.echo_known||!denied.echo_carried||denied.echo_active==equip||denied.weapon.hand||
               !managed_echo_active_ready(h,lease,binding,*admitted))return denied;
            const auto projected=gear::project(*before,equip);if(!projected)return denied;
            const auto recovery=[&]()->na::Outcome{
                pending_inventory::managed_equipment_postcondition_fault(*admitted,owner);
                (void)endpoint_.set_native_guest_echo_active_host(lease,false);
                return {na::Status::recovery};
            };
            try{
                const auto native_result=pending_inventory::managed_echo_active(*admitted,equip);
                row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||native_result.status==gear::Status::recovery)return recovery();
                const auto actual=managed_medkit_inventory(*row);if(!actual)return recovery();
                if(native_result.status==gear::Status::denied){
                    if(!(*actual==*before)||(native_result.state&&!(*native_result.state==*actual)))return recovery();
                    const auto refused=known_supply_outcome(na::Status::denied,*actual);
                    return refused.status==na::Status::denied&&na::valid(refused)?refused:recovery();
                }
                if(native_result.status!=gear::Status::applied||!native_result.state||!(*native_result.state==*actual)||!(*actual==*projected))return recovery();
                auto applied=known_supply_outcome(na::Status::applied,*actual);
                applied.native_echo_activate=equip;applied.native_echo_deactivate=!equip;
                if(applied.echo_active!=equip||!na::matches_verb(verb,applied))return recovery();
                // Re-stamp actual new slot readiness for future input. A
                // proved native success is distinct from optional readiness.
                (void)endpoint_.set_native_guest_echo_active_host(lease,managed_echo_active_ready(h,lease,binding,*admitted));
                (void)endpoint_.set_native_guest_echo_drop_host(lease,managed_echo_drop_ready(h,lease,binding,*admitted));
                return applied;
            }catch(...){return recovery();}
        }
        if(verb==na::Verb::drop_echo){
            if(!denied.echo_known||!denied.echo_carried||!managed_echo_drop_ready(h,lease,binding,*admitted))return denied;
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_drop(*admitted,personal::Kind::echo));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            // Actual same CSE enters stock ALife custody; pending until
            // ordinary online source + verified native palette and bag.
            row->managed->drop_pending=outcome.status==na::Status::pending;row->managed->echo_drop_pending=row->managed->drop_pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            if(outcome.status==na::Status::applied){
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            return outcome;
        }
        if(na::combat_verb(verb)){
            if(!(caps&na::capability(verb)))return denied; // revalidate the exact negotiated terminal/flight provider before the effect
            return consume_managed_discharge(h,lease,binding,*admitted,accepted,*before);
        }
        if(na::consume_verb(verb)){
            if(!(managed_consumption_mask(h,lease,binding,*admitted)&na::consume_bit(verb))||
               !managed_supply::world_drop::count_kind(*before,na::extended_kinds[na::consume_index(verb)]))return denied;
            // Same exclusive deferred local condition slot as H/K. No action
            // is executed until the next real solved step survives damage.
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::stale};
            row->managed->medkit_party.clear();
            row->managed->medkit_request.emplace(accepted);return {na::Status::pending};
        }
        if(na::treatment_verb(verb)){
            const bool bandage=na::bandage_treatment(verb);
            const auto treatment=bandage?personal::Kind::bandage:personal::Kind::medkit;
            if((bandage&&(!(caps&na::use_bandage_cap)||!before->wounds||before->wounds->rows.empty()))||
               !managed_supply::world_drop::count_kind(*before,treatment)||
               (!row->managed->wound_known&&row->participant->wound_medicine_.active()))return denied;
            row->managed->medkit_party.clear();
            row->managed->medkit_request.emplace(accepted);return {na::Status::pending};
        }
        // Negotiated R/equip/holster are actual owner-only stock magazine
        // and idle slot operations. No arbitrary target, ammo count, stock
        // firing event, global HUD or synthetic active item is accepted.
        if(na::weapon_verb(verb)){
            if(!(caps&na::capability(verb)))return denied;
            namespace gear=managed_supply::reload;
            // Only a failed local postcondition after the actual provider
            // call is recovery. Merely losing a network response/ACK cannot
            // enter this callback or fault already verified native custody.
            const auto recovery=[&]()->na::Outcome{
                pending_inventory::managed_equipment_postcondition_fault(*admitted,owner);
                return {na::Status::recovery};
            };
            try{
                const auto native_result=verb==na::Verb::reload_pm?pending_inventory::managed_reload_pm(*admitted):
                    pending_inventory::managed_pm_hand(*admitted,verb==na::Verb::equip_pm);
                row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||native_result.status==gear::Status::recovery)return recovery();
                const auto actual=managed_medkit_inventory(*row);if(!actual)return recovery();
                if(native_result.status==gear::Status::denied){
                    if(!(*actual==*before)||(native_result.state&&!(*native_result.state==*actual)))return recovery();
                    const auto refused=known_supply_outcome(na::Status::denied,*actual);
                    return refused.status==na::Status::denied&&na::valid(refused)?refused:recovery();
                }
                if(native_result.status!=gear::Status::applied||!native_result.state||!(*native_result.state==*actual))return recovery();
                const auto applied=known_supply_outcome(na::Status::applied,*actual);
                const auto source=known_supply_outcome(na::Status::idle,*before,caps);
                // weapon_follows intentionally accepts non-applied results;
                // an unexpected recovery/invalid receipt is NOT success here.
                if(applied.status!=na::Status::applied||source.status!=na::Status::idle||!na::valid(source)||!na::valid(applied)||
                   !na::weapon_follows(verb,source,applied))return recovery();
                return applied;
            }catch(...){return recovery();}
        }
        // H/G/F and B/N retain their ordinary ground/supply semantics. V/M
        // are independently negotiated exact stock container extractions.
        const bool bandage=na::bandage_verb(verb),extended=na::extended_verb(verb);
        const bool expanded_box=na::expanded_box_verb(verb);
        if(expanded_box&&!(managed_expanded_box_mask(*admitted)&na::expanded_box_bit(verb)))return denied;
        if(bandage&&!pending_inventory::managed_world_bandage_available(*admitted))return denied;
        if(extended&&(!(managed_extended_supply_mask(*admitted)&na::extended_bit(verb))||
           (na::extended_drop(verb)&&!managed_extended_drop_ready(*admitted))))return denied;
        const auto kind=expanded_box?na::extended_kinds[na::expanded_box_index(verb)]:
            (extended?na::extended_kinds[na::extended_index(verb)]:(bandage?personal::Kind::bandage:personal::Kind::medkit));
        if(verb==na::Verb::pickup_medkit||verb==na::Verb::pickup_bandage||na::box_verb(verb)||expanded_box||(extended&&!na::extended_drop(verb))){
            const bool box=na::box_verb(verb)||expanded_box;
            if(box?!pending_inventory::managed_world_box_available(*admitted):!pending_inventory::managed_world_pickup_available(*admitted))return denied;
            const auto outcome=world_drop_outcome(box?pending_inventory::begin_managed_box_pickup(*admitted,kind):pending_inventory::begin_managed_world_pickup(*admitted,kind));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            row->managed->drop_pending=outcome.status==na::Status::pending;
            row->managed->box_pending=expanded_box&&row->managed->drop_pending?na::expanded_box_code(verb):0;
            if(outcome.status==na::Status::applied){ // no synchronous begin is a removal/credit receipt
                (void)pending_inventory::managed_world_postcondition_fault(*admitted,owner);return {na::Status::recovery};
            }
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            return outcome;
        }
        if(!resident_inventory::NativeSupply::config(kind)||!managed_supply::world_drop::count_kind(*before,kind))return denied;
        if(verb==na::Verb::drop_medkit||verb==na::Verb::drop_bandage||(extended&&na::extended_drop(verb))){
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_drop(*admitted,kind));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            row->managed->drop_pending=outcome.status==na::Status::pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            return outcome;
        }
        return denied;
    });
    // Equip/refill/holster changes actual source readiness before the receipt
    // is flushed. A source after the final cartridge is no longer ready.
    if(handled)update_managed_combat_caps(h,lease,binding);
}
// On a new physical step the prior acknowledged solved sample remains the
// exact admission witness. A current solved sample cannot exist before the
// health step is applied; never mint a replacement role or claim broad Ready.
Row* medkit_current(const Handle& h,const Lease& lease,const personal::Binding& binding,u64 step,const native_guest_action::Accepted* accepted,
    const std::vector<Endpoint::NativePartyMember>* retained_party=nullptr){
    namespace nr=native_guest_role;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!r->participant||!managed_motion_||!gate_ready())return nullptr;
    const auto role=r->managed->role_life.mark();const auto ticket=*r->managed->story;
    const auto controller=guest_story::native::verified_managed_controller_scope(ticket,controller_witness(h,lease,binding));
    r=find(h);if(!controller||!r||!r->managed||!r->participant||!r->managed->role_life.mark().same(role)||
       !guest_story::same_owner_scope(*controller,r->managed->exact)||!r->managed->solved||!controller->managed||
       r->managed->solved->step!=r->managed->applied_step||!r->participant->primary_motion_pair(false)||step<=r->managed->applied_step)return nullptr;
    u64 native_step{};if(!r->participant->body_native_exact(native_step)||native_step!=step||r->participant->actor_==g_actor||
       !r->participant->actor_->g_Alive())return nullptr;
    if(!accepted)return r; // previously paid local effect, not another input
    const auto ack=endpoint_.native_guest_role_current(lease);const auto sent=endpoint_.native_solved_body_published(lease);
    const auto& req=accepted->request().ack;
    if(!managed_action_context()||pending_inventory::managed_world_drop_blocked()||!accepted->lease().same_lifetime(lease)||!accepted->live(managed_action_now())||
       !ack||!sent||!sent->sample||!nr::follows(req.scope,ack->scope)||!nr::same_owner(ack->scope,sent->scope)||
       req.sequence>ack->sequence||req.solved.role!=ack->solved.role||req.solved.step>ack->solved.step||
       ack->solved.role!=controller->managed->role||sent->solved.role!=ack->solved.role||ack->solved.step>sent->solved.step||
       sent->solved.step>r->managed->applied_step||ack->scope.identity.id!=controller->native_actor||ack->scope.identity.native_client!=controller->native_client||
       ack->scope.identity.birth!=controller->managed->birth||ack->scope.identity.member!=binding.player()||ack->scope.grant!=controller->managed->grant||
       ack->scope.world!=controller->generation||!(ack->scope.token==lease.offer().token)||!retained_party)return nullptr;
    if(!retained_party->empty()){
        const auto verb=accepted->request().verb;
        if(!native_guest_action::treatment_verb(verb)&&!native_guest_action::consume_verb(verb))return nullptr;
        const auto party=private_medicine_party(h,lease,binding,*controller,step);
        r=find(h);if(!party||!same_private_medicine_party(*retained_party,*party)||!r||!r->managed||
           !r->managed->role_life.mark().same(role)||!private_medicine_ready(*r,step))return nullptr;
        r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role))return nullptr;
    }else if(!endpoint_.native_guest_only_party_member(lease))return nullptr;
    return r;
}
native_guest_action::Outcome consume_managed_medkit(Row& r,personal::Kind kind=personal::Kind::medkit){
    namespace na=native_guest_action;
    const auto before=managed_medkit_inventory(r);if(!before)return {na::Status::denied};
    const auto count=managed_supply::world_drop::count_kind(*before,kind);const auto denied=known_supply_outcome(na::Status::denied,*before);
    const bool known=r.managed->wound_known,bandage=kind==personal::Kind::bandage;
    // A real bandage is available only for this native owner's verified
    // currently durable wounds. Legacy unknown or already clear refuses
    // without touching the actual carried bandage or issuing a receipt.
    if((kind!=personal::Kind::medkit&&!bandage)||(bandage&&(!known||!before->wounds||before->wounds->rows.empty()||count>UINT8_MAX))||!count||r.managed->medkit.active()||(!known&&r.participant->wound_medicine_.active())||!r.participant->medkit_condition(known)||
       known!=before->wounds.has_value()||(known&&!r.participant->damage_wound_owner()))return denied;
    auto& bag=*r.managed->ruck;
    auto exact=[&](const auto& e){return exact_supply(r,e);};
    auto owned=[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);};
    auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
    const auto plan=bag.debit_plan(*before,kind,1,exact,owned);
    if(!plan||plan->units.size()!=1)return denied;
    // Resolve only the actual pointer selected from the verified native bag
    // and exact child ticket, not a peer/native ID or a guessed item recipe.
    auto* object=const_cast<CPhysicsShellHolder*>(static_cast<const CPhysicsShellHolder*>(plan->units.front().object));
    auto* item=managed_medkit::selected_medicine(object,kind);
    if(!item||&item->CInventoryItem::object()!=object||object->H_Parent()!=r.participant->actor_||item->m_pInventory!=&r.participant->actor_->inventory()||
       object->ID()!=plan->units.front().native)return denied;
    const auto medicine=managed_medkit::recipe(*item,known,kind);
    if(!medicine||!managed_medkit::can_use(*medicine,r.participant->actor_->GetfHealth(),r.participant->actor_->conditions().GetMaxHealth(),
       known&&before->wounds&&!before->wounds->rows.empty()))return denied;
    const auto clock=Level().GetGameTime();const auto factor=Level().GetGameTimeFactor();
    managed_medkit::Restore restore;
    if((!known&&!restore.begin(*medicine,clock))||!clock||!std::isfinite(factor)||factor<.01f||factor>1000.f||
       (known?!r.participant->medkit_treatment_ready(*medicine):!r.participant->medkit_condition()))return denied;
    auto fault=[&]()->na::Outcome{
        r.managed->medkit_fault=true;
        if(known)r.managed->wound_capture_fault=true; // uncertain paid native treatment must never become durable
        return {na::Status::recovery};
    };
    // Atomic owner-thread admission: the existing actual stock unit/CSE
    // inverse is the only debit. No callbacks/allocating stock use after it.
    try{
        if(!bag.commit_debit(*plan,exact,owned,remove)){
            const auto after=managed_medkit_inventory(r);if(after&&*after==*before)return denied;
            return fault();
        }
        if(known?!r.participant->apply_medkit_treatment(*medicine):!r.participant->apply_managed_medkit_health(medicine->immediate))return fault();
        r.actor->set_health(r.participant->actor_->GetfHealth());r.managed->medkit=restore;
        const auto after=managed_medkit_inventory(r);
        const auto health=guest_motion::living_health(r.participant->actor_->GetfHealth());
        if(!after||!health)return fault();
        auto expected=plan->after;expected.health=*health;
        if(known){ // Native provider already proved exact actual stock ChangeBleeding result.
            const auto actual=profile_wounds(r);if(!actual||!actual->has_value())return fault();
            expected.wounds=**actual;
        }
        if(managed_supply::world_drop::count_kind(*after,kind)!=count-1||!(*after==expected))return fault();
        auto outcome=known_supply_outcome(na::Status::applied,*after);
        // Actual native pre-debit bandage count travels only on K applied.
        // The guest may have an older OV11 HUD snapshot after an OV7 action.
        if(bandage)outcome.native_bandage_before=static_cast<std::uint8_t>(count);
        return outcome.status==na::Status::applied&&na::valid(outcome)?outcome:fault();
    }catch(...){return fault();}
}
// Only a previously admitted discrete action on a new genuine solver step
// can call this owner-frame provider. Full V5 and wound knowledge is required.
// A missing native recipe/readback is denial before the destructive debit;
// any uncertain paid effect poisons the same actual personal checkpoint.
struct MetabolismSupplyResult {
    enum class Status {denied,applied,recovery};
    Status status=Status::denied;
    std::optional<personal::State> state;
    std::uint8_t before_count{};
};
MetabolismSupplyResult consume_managed_metabolism_supply(Row& r,personal::Kind kind,u64 step){
    using Status=MetabolismSupplyResult::Status;
    const auto before=managed_medkit_inventory(r);
    if(!before)return {};
    const auto denied=MetabolismSupplyResult{Status::denied,*before};
    if(!managed_consumable::supported(kind)||!before->metabolism||!before->wounds||
       !r.managed||!r.managed->metabolism_known||!r.managed->wound_known||r.managed->wound_capture_fault||
       r.managed->medkit.active()||r.managed->medkit_fault||r.managed->drop_pending||!r.participant||
       !r.participant->metabolism_clock_bound_||!r.participant->damage_wound_owner()||
       pending_inventory::managed_world_drop_blocked())return denied;
    const auto count=managed_supply::world_drop::count_kind(*before,kind);if(!count||count>UINT8_MAX)return denied;
    auto& bag=*r.managed->ruck;
    auto exact=[&](const auto& e){return exact_supply(r,e);};
    auto owned=[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);};
    auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
    const auto fault=[&]()->MetabolismSupplyResult{
        r.managed->medkit_fault=true;r.managed->wound_capture_fault=true;
        return {Status::recovery};
    };
    bool spending=false;
    try{
        const auto plan=bag.debit_plan(*before,kind,1,exact,owned);
        if(!plan||plan->units.size()!=1)return denied;
        auto* object=const_cast<CPhysicsShellHolder*>(static_cast<const CPhysicsShellHolder*>(plan->units.front().object));
        if(!object||object->ID()!=plan->units.front().native||object->H_Parent()!=r.participant->actor_)return denied;
        auto* item=smart_cast<CInventoryItem*>(object);
        if(!item||&item->object()!=object||item->m_pInventory!=&r.participant->actor_->inventory())return denied;
        const auto recipe=managed_consumable::selected_recipe(*object,kind);
        if(!recipe)return denied;
        const auto expected_effect=r.participant->preview_metabolism_supply(step,*recipe);
        if(!expected_effect)return denied;
        const auto hp=guest_motion::living_health(managed_wound::value(expected_effect->health_bits));if(!hp)return denied;
        auto expected=plan->after;expected.health=*hp;expected.metabolism=expected_effect->metabolism;expected.wounds=expected_effect->wounds;
        if(!pending_inventory::managed_state(expected))return denied;
        // Preflight projection above before removing the exact local+CSE
        // unit. No stock event, global UI, generic UseBy or duplicated item.
        spending=true;
        if(!bag.commit_debit(*plan,exact,owned,remove)){
            const auto actual=managed_medkit_inventory(r);if(actual&&*actual==*before)return denied;
            return fault();
        }
        if(!r.participant->apply_metabolism_supply(step,*recipe,*expected_effect))return fault();
        r.actor->set_health(r.participant->actor_->GetfHealth());
        const auto actual=managed_medkit_inventory(r);
        if(!actual||!(*actual==expected)||managed_supply::world_drop::count_kind(*actual,kind)+1!=count)return fault();
        return {Status::applied,*actual,static_cast<std::uint8_t>(count)};
    }catch(...){return spending?fault():denied;}
}
bool managed_medkit_step(const Handle& h,const Lease& lease,const personal::Binding& binding,u64 step){
    namespace na=native_guest_action;
    auto* r=find(h);if(!r||!r->managed)return false;
    if(r->managed->medkit.active()){
        auto* live=medkit_current(h,lease,binding,step,nullptr);
        if(!live||!live->participant->medkit_condition(true)){
            r=find(h);if(!r||!r->managed)return false;
            r->managed->medkit.cancel();
        }
        else{
            auto delta=live->managed->medkit.advance(Level().GetGameTime(),Level().GetGameTimeFactor());
            if(delta&&*delta>0.f){
                if(!live->participant->apply_managed_medkit_health(*delta,true)){
                    live->managed->medkit_fault=true;if(live->managed->wound_known)live->managed->wound_capture_fault=true;return false;
                }
                live->actor->set_health(live->participant->actor_->GetfHealth());
            }
        }
    }
    r=find(h);if(!r||!r->managed)return false;
    if(r->managed->medkit_request){
        const auto accepted=*r->managed->medkit_request;auto party=std::move(r->managed->medkit_party);
        r->managed->medkit_party.clear();r->managed->medkit_request.reset();
        auto* live=medkit_current(h,lease,binding,step,&accepted,&party);
        const auto verb=accepted.request().verb;
        const auto treatment=na::bandage_treatment(verb)?personal::Kind::bandage:personal::Kind::medkit;
        auto outcome=live&&na::treatment_verb(verb)?consume_managed_medkit(*live,treatment):na::Outcome{na::Status::stale};
        if(live&&na::consume_verb(verb)){
            const auto used=consume_managed_metabolism_supply(*live,na::extended_kinds[na::consume_index(verb)],step);
            using Status=MetabolismSupplyResult::Status;
            if(used.status==Status::applied&&used.state){
                outcome=known_supply_outcome(na::Status::applied,*used.state);
                outcome.native_consumed_code=na::consume_code(verb);outcome.native_consumed_before=used.before_count;
                if(!na::matches_verb(verb,outcome)){
                    live->managed->medkit_fault=true;live->managed->wound_capture_fault=true;outcome={na::Status::recovery};
                }
            }else if(used.status==Status::denied)outcome=used.state?known_supply_outcome(na::Status::denied,*used.state):na::Outcome{na::Status::denied};
            else outcome={na::Status::recovery};
        }
        r=find(h);if(!r||!r->managed)return false;
        // A paid independent effect is historical, not permission for a
        // new owner. Any lost custody after actual debit must fail recovery
        // rather than endorse an incomplete checkpoint or retry the spend.
        if(!party.empty()&&outcome.status==na::Status::applied&&!private_medicine_ready(*r,step)){
            r=find(h);if(!r||!r->managed)return false;
            r->managed->medkit_fault=true;r->managed->wound_capture_fault=true;outcome={na::Status::recovery};
        }
        r=find(h);if(!r||!r->managed)return false;
        r->managed->action_receipt=outcome;
    }
    if(r->managed->action_receipt&&endpoint_.complete_native_guest_action(lease,*r->managed->action_receipt))r->managed->action_receipt.reset();
    return !r->managed->medkit_fault;
}

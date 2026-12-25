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
        !Device.Paused()&&!party_rollback::actions_blocked()
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        &&!typed_stock_quest::native::transaction_active()
#endif
        ;
}
std::optional<personal::State> managed_medkit_inventory(Row& r){
    if(!r.managed||!r.managed->ruck||!complete_supply_scene(r))return {};
    return r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
}
static native_guest_action::Outcome known_supply_outcome(native_guest_action::Status status,const personal::State& state,native_guest_action::Caps capabilities=0){
    const auto count=managed_supply::world_drop::actual_receipt(managed_supply::world_drop::Status::applied,state);
    const auto weapon=native_guest_action::weapon_state(state);
    if(!count.inventory_known||!count.bandages_known||!weapon)return {native_guest_action::Status::recovery};
    return {status,count.medkits,true,capabilities,count.bandages,true,*weapon};
}
static native_guest_action::Caps managed_supply_caps(const guest_story::Scope& exact){
    namespace na=native_guest_action;na::Caps caps{};
    if(pending_inventory::managed_world_box_available(exact))caps=na::box_caps;
    else if(pending_inventory::managed_world_bandage_available(exact))caps=na::supply_caps;
    else caps=pending_inventory::managed_world_pickup_available(exact)?na::full_caps:na::all_caps;
    // These optional negotiated bits require the actual native PM custody
    // and independently bound provider, not a feature flag or wire label.
    if(pending_inventory::managed_reload_pm_provider_available(exact))caps|=na::reload_pm_cap;
    if(pending_inventory::managed_pm_hand_provider_available(exact))caps|=na::equip_pm_cap|na::holster_pm_cap;
    // A real bound PM owner can re-read the same private bag when the
    // previous request was definitively refused, without repeating it.
    if(caps&(na::reload_pm_cap|na::equip_pm_cap|na::holster_pm_cap))caps|=na::refresh_weapon_cap;
    return caps;
}
static native_guest_action::Outcome world_drop_outcome(const managed_supply::world_drop::Outcome& result){
    using Status=managed_supply::world_drop::Status;
    namespace na=native_guest_action;
    switch(result.status){
    case Status::pending:return {na::Status::pending};
    case Status::applied:return {na::Status::applied,result.medkits,result.inventory_known,0,result.bandages,result.bandages_known};
    case Status::denied:return {na::Status::denied,result.medkits,result.inventory_known,0,result.bandages,result.bandages_known};
    case Status::recovery:return {na::Status::recovery};
    }
    return {na::Status::recovery};
}
void managed_action_frame(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;namespace nr=native_guest_role;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->ruck||!managed_action_context())return;
    if(r->managed->action_receipt&&endpoint_.complete_native_guest_action(lease,*r->managed->action_receipt))r->managed->action_receipt.reset();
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
            if(const auto state=managed_medkit_inventory(*r)){
                const auto complete=known_supply_outcome(outcome.status,*state);
                if(complete.inventory_known&&(!outcome.inventory_known||complete.medkits==outcome.medkits)&&
                   (!outcome.bandages_known||complete.bandages==outcome.bandages))outcome=complete;
            }
        }
        r->managed->drop_pending=false;r->managed->action_receipt=outcome;
        if(endpoint_.complete_native_guest_action(lease,outcome))r->managed->action_receipt.reset();
        return;
    }
    if(r->managed->medkit_request||r->managed->action_receipt||pending_inventory::managed_world_drop_blocked()||
       !endpoint_.enable_native_guest_action_host(managed_supply_caps(r->managed->exact)))return;
    (void)endpoint_.handle_native_guest_action(lease,[&](const na::Accepted& accepted)->na::Outcome{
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
        const auto caps=managed_supply_caps(*admitted);
        if(na::subscription(verb))return known_supply_outcome(na::Status::idle,*before,caps);
        if(verb==na::Verb::refresh_weapon)return (caps&na::refresh_weapon_cap)?known_supply_outcome(na::Status::applied,*before):denied;
        if(row->managed->medkit.active()||row->managed->medkit_fault)return denied;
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
        const bool bandage=na::bandage_verb(verb);
        if(bandage&&!pending_inventory::managed_world_bandage_available(*admitted))return denied;
        const auto kind=bandage?personal::Kind::bandage:personal::Kind::medkit;
        if(verb==na::Verb::pickup_medkit||verb==na::Verb::pickup_bandage||na::box_verb(verb)){
            const bool box=na::box_verb(verb);
            if(box?!pending_inventory::managed_world_box_available(*admitted):!pending_inventory::managed_world_pickup_available(*admitted))return denied;
            const auto outcome=world_drop_outcome(box?pending_inventory::begin_managed_box_pickup(*admitted,kind):pending_inventory::begin_managed_world_pickup(*admitted,kind));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            row->managed->drop_pending=outcome.status==na::Status::pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            return outcome;
        }
        if(!managed_supply::world_drop::count_kind(*before,kind))return denied;
        if(verb==na::Verb::drop_medkit||verb==na::Verb::drop_bandage){
            const auto outcome=world_drop_outcome(pending_inventory::begin_managed_world_drop(*admitted,kind));
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {na::Status::recovery};
            row->managed->drop_pending=outcome.status==na::Status::pending;
            if(outcome.status==na::Status::denied&&!pending_inventory::managed_world_drop_blocked()){
                const auto actual=managed_medkit_inventory(*row);return actual?known_supply_outcome(na::Status::denied,*actual):na::Outcome{na::Status::denied};
            }
            return outcome;
        }
        if(verb!=na::Verb::use_medkit)return denied;
        row->managed->medkit_request.emplace(accepted);return {na::Status::pending};
    });
}
// On a new physical step the prior acknowledged solved sample remains the
// exact admission witness. A current solved sample cannot exist before the
// health step is applied; never mint a replacement role or claim broad Ready.
Row* medkit_current(const Handle& h,const Lease& lease,const personal::Binding& binding,u64 step,const native_guest_action::Accepted* accepted){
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
       ack->scope.world!=controller->generation||!(ack->scope.token==lease.offer().token))return nullptr;
    return r;
}
native_guest_action::Outcome consume_managed_medkit(Row& r){
    namespace na=native_guest_action;
    const auto before=managed_medkit_inventory(r);if(!before)return {na::Status::denied};
    const auto count=medkit_count(*before);const auto denied=known_supply_outcome(na::Status::denied,*before);
    const bool known=r.managed->wound_known;
    if(!count||r.managed->medkit.active()||r.participant->wound_medicine_.active()||!r.participant->medkit_condition(known)||
       known!=before->wounds.has_value()||(known&&!r.participant->damage_wound_owner()))return denied;
    auto& bag=*r.managed->ruck;
    auto exact=[&](const auto& e){return exact_supply(r,e);};
    auto owned=[&](const auto& e,const auto& t,const auto& birth){return owned_supply(r,e,t,birth);};
    auto remove=[&](auto& e,const auto& t){return remove_supply(r,e,t);};
    const auto plan=bag.debit_plan(*before,personal::Kind::medkit,1,exact,owned);
    if(!plan||plan->units.size()!=1)return denied;
    // Resolve only the actual pointer selected from the verified native bag
    // and exact child ticket, not a peer/native ID or a guessed item recipe.
    auto* object=const_cast<CPhysicsShellHolder*>(static_cast<const CPhysicsShellHolder*>(plan->units.front().object));
    auto* item=smart_cast<CMedkit*>(object);
    if(!item||&item->CInventoryItem::object()!=object||object->H_Parent()!=r.participant->actor_||item->m_pInventory!=&r.participant->actor_->inventory()||
       object->ID()!=plan->units.front().native)return denied;
    const auto medicine=managed_medkit::recipe(*item,known);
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
        if(medkit_count(*after)!=count-1||!(*after==expected))return fault();
        const auto outcome=known_supply_outcome(na::Status::applied,*after);
        return outcome.status==na::Status::applied&&na::valid(outcome)?outcome:fault();
    }catch(...){return fault();}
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
        const auto accepted=*r->managed->medkit_request;r->managed->medkit_request.reset();
        auto* live=medkit_current(h,lease,binding,step,&accepted);
        const auto outcome=live?consume_managed_medkit(*live):na::Outcome{na::Status::stale};
        r=find(h);if(!r||!r->managed)return false;
        r->managed->action_receipt=outcome;
    }
    if(r->managed->action_receipt&&endpoint_.complete_native_guest_action(lease,*r->managed->action_receipt))r->managed->action_receipt.reset();
    return !r->managed->medkit_fault;
}

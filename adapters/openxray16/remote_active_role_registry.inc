// The same actual local ManagedState, native HostParticipant, CActor,
// protected stock ruck, condition loader and HostController used by the
// existing local native actor. Only the admission/custody and transport
// proof are different. No duplicate player object or stock gameplay Ready.
std::optional<std::pair<managed_supply::Source,managed_supply::TransportWorld>> remote_durable(const remote_native_owner_startup::Source& source){
    if(source.custody().origin!=remote_native_owner_startup::Origin::returning_checkpoint||!source.custody().restored||
       !g_pGameLevel)return {};
    const auto& package=source.package();
    const auto writer=party_rollback::host_writer_scope();const auto authority=native::companion_authority();
    const auto birth=private_route_native::scene_serial(&Level());const auto load=managed_scripted_emission::native_load_serial();
    if(!writer.valid()||writer.epoch!=package.base.epoch||writer.level!=package.base.level||!(writer.world==package.world)||
       !authority.open()||authority.endpoint!=&endpoint_||authority.session!=scope_.session||authority.world!=scope_.world||!birth||!load)return {};
    if(remote_fault_load_&&load<=remote_fault_load_)return {};
    const auto root=source.transfer_directory().parent_path();
    const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
    const auto group=personal::Store(root).load_checkpoint(package.target,package.campaign,key);
    pending_inventory::Roster roster;for(const auto& row:group.members)roster.push_back(row.key);
    if(!pending_inventory::exact_group(group,roster,true))return {};
    const auto* member=pending_inventory::select_member(group.members,source.member());
    if(!member||member->expected_revision!=source.custody().restored->expected_revision||
       !(member->state==source.custody().restored->state))return {};
    managed_supply::Source durable{package.target,package.campaign,key,*member,group.members.size()>1?group.members:pending_inventory::Members{}};
    managed_supply::TransportWorld world{package.target,package.world,package.campaign,root,birth,writer.epoch,writer.actor,load};
    if(!managed_supply::valid(durable)||!world.valid())return {};
    // A genuinely newer completed native reader supersedes detached values
    // from older worlds/campaigns. No transport restart alone may purge them.
    for(auto& slot:remote_retired_)if(slot&&slot->world.stock_load<world.stock_load)slot.reset();
    return std::pair<managed_supply::Source,managed_supply::TransportWorld>{std::move(durable),std::move(world)};
}
// A returning link must prepare its real stock children from the last audited
// detached bag in this exact actual native world, not the older exported
// snapshot. Acquisition independently checks that same immutable source and
// consumes the retained slot only after successful native activation.
std::optional<personal::State> remote_resume_state(const remote_native_owner_startup::Source& source){
    const auto exact=remote_durable(source);if(!exact)return {};
    const auto& durable=exact->first;const auto& world=exact->second;
    const RemoteRetired* retained=nullptr;
    for(const auto& slot:remote_retired_)if(slot){
        const auto* old=slot->custody.retired_source();if(!old)return {};
        if(!pending_inventory::same(old->member.key,durable.member.key))continue;
        if(retained)return {};
        retained=&*slot;
    }
    if(!retained)return durable.member.state;
    // Only the actual completed stock reader may intentionally reset an
    // older Handoff. A new endpoint, socket, or writer alone is not a load.
    if(!managed_supply::same_stock_world(retained->world,world))
        return world.stock_load>retained->world.stock_load?std::optional<personal::State>(durable.member.state):std::nullopt;
    if(retained->world.epoch>world.epoch||!managed_supply::same(*retained->custody.retired_source(),durable))return {};
    const auto capture=retained->custody.snapshot(durable);
    const auto* member=capture?pending_inventory::select_member(capture->members,durable.member.key):nullptr;
    if(!member||member->expected_revision!=durable.member.expected_revision)return {};
    return member->state;
}
// A retired Handoff is actual audited value-only local custody, not an
// actor/socket. A reconnect must NOT silently reset a changed live bag to
// its old immutable image. It can reuse the exact same captured state, or
// a genuinely newer completed stock load may restore the old checkpoint.
bool take_remote_retired(RemoteActive& active,const personal::State& prepared,std::optional<std::size_t>& retained){
    for(std::size_t index=0;index<remote_retired_.size();++index)if(auto& slot=remote_retired_[index];slot){
        const auto* old=slot->custody.retired_source();
        if(!old)continue;
        if(!pending_inventory::same(old->member.key,active.durable.member.key))continue;
        if(!managed_supply::same_stock_world(slot->world,active.world)){
            if(active.world.stock_load>slot->world.stock_load){slot.reset();return true;} // actual completed reader, not new socket
            return false;
        }
        if(slot->world.epoch>active.world.epoch||!managed_supply::same(*old,active.durable))return false;
        const auto capture=slot->custody.snapshot(active.durable);
        const auto* latest=capture?pending_inventory::select_member(capture->members,active.durable.member.key):nullptr;
        if(!latest||!(latest->state==prepared))return false;
        // Value-only retired Handoff is copied before native acquisition.
        // On any failed activation the still-audited old slot survives.
        active.custody=slot->custody;retained=index;return true;
    }
    return true;
}
bool retain_remote_retired(RemoteActive& active){
    if(!active.custody.retired_source())return false;
    for(const auto& slot:remote_retired_)if(slot){
        const auto* old=slot->custody.retired_source();
        if(old&&pending_inventory::same(old->member.key,active.durable.member.key))return false;
    }
    for(auto& slot:remote_retired_)if(!slot){
        auto world=active.world;slot.emplace(RemoteRetired{std::move(active.custody),std::move(world)});return true;
    }
    return false;
}
bool remote_receipt_current(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_body_current(h,lease,binding,exact))return false;
    const auto* row=find(h);if(!row||!row->managed||!row->managed->remote_active||!row->managed->remote_active->approval_sent)return false;
    const auto& active=*row->managed->remote_active;const auto role=row->managed->role_life.mark();
    const auto receipts=endpoint_.checkpoint_native_host_receipts();
    unsigned matched=0;
    for(const auto& receipt:receipts)if(receipt.live()&&receipt.side()==checkpoint_transfer::NativeSide::host&&
        receipt.link_lifetime().same(lease.control_lifetime())&&receipt.owner_lifetime().same(role)&&
        observer_action::same(receipt.member(),binding)&&receipt.request_serial()==active.pending.request_serial()&&
        bootstrap::same(receipt.offer(),active.pending.offer())&&receipt.digest()==active.pending.digest()&&
        receipt.content_digest()==active.pending.content_digest())++matched;
    return matched==1;
}
bool begin_authenticated_managed(const Handle& h,const Lease& lease,const personal::Binding& binding,
    const checkpoint_transfer::NativeRequest& pending,const native_guest_role::Scope& request,
    const checkpoint_transfer::Digest& installed_content){
    if(!remote_pending_mode_||!gate_ready()||!frame_active_||!verify(h,lease,binding)||managed_generation_==UINT64_MAX)return false;
    auto* r=find(h);
    if(!r||r->managed||!r->remote_prepared||!r->remote_prepared->plan.returning())return true; // wait real first receipt
    if(!remote_stock_ready(h,lease,binding)||!native_guest_role::valid(request)||!pending.live()||
       !pending.link_lifetime().same(lease.control_lifetime())||!(request.token==lease.offer().token))return false;
    const auto source=remote_native_owner_startup::inspect(endpoint_,remote_listener_,pending,installed_content,true);
    const auto durable=source?remote_durable(*source):std::nullopt;
    if(!source||!durable||!source->current(pending)||!remote_stock_ready(h,lease,binding))return true;
    auto& first_bank=remote_live_group_save::first_bank();first_bank.discard_older(durable->second.stock_load);
    // An existing exact once-issued first proof is stronger than a merely
    // similar restored starter. An incompatible still-present row is not
    // returning/no-proof permission, and it must not be consumed yet.
    if(first_bank.contains(binding)&&!first_bank.ready(durable->first,durable->second.stock_load))return false;
    r=find(h);if(!r||!r->participant||!r->remote_prepared||!r->remote_prepared->bag||r->managed)return false;
    const auto actual=native_observation(*r);const auto current=endpoint_.native_guest_role_request(lease);
    if(!actual||!current||!native_guest_role::same_owner(request,*current)||
       request.actor_sequence!=current->actor_sequence||request.game_sequence!=current->game_sequence||
       request.world!=scope_.world||!(request.identity==native_guest_actor::game_identity(*actual)))return false;
    // Exactly the same native physical admission preflight as existing
    // local managed participants: every already active owner must have
    // independently acknowledged real body and actual solver step.
    std::array<HostParticipant*,bootstrap::max_managed_guests> prior{};u32 count=0;
    for(auto& old:rows_)if(old&&old->managed){
        const auto prior_handle=handle(*old);const auto prior_lease=old->lease;const auto prior_member=old->member;
        const auto exact=old->managed->exact;
        if(!old->managed->remote_active||!remote_receipt_current(prior_handle,prior_lease,prior_member,exact)||
           !acknowledged_motion(prior_handle,prior_lease,prior_member,exact))return true;
        auto* body=find(prior_handle);u64 step{};
        if(!body||!body->participant||!body->managed||!body->managed->solved||
           !body->participant->body_native_exact(step)||step!=body->managed->solved->step||count>=prior.size())return true;
        prior[count++]=body->participant.get();
    }
    if(count>=bootstrap::max_managed_guests)return true;
    r=find(h);if(!r||!r->participant||!r->remote_prepared||!r->participant->managed_admission_preflight(prior.data(),count))return true;
    auto& p=*r->participant;const auto actor_mark=p.actor_witness(),controller=p.controller_resource_witness();
    auto* actor=p.actor_;auto* owner=smart_cast<CInventoryOwner*>(actor);
    if(!actor_mark||!controller||!actor||!owner||actor==g_actor||owner->inventory().GetOwner()!=owner||!p.resources_intact())return false;
    const auto world=campaign_world::capture();if(!(world==source->package().world))return false;
    const StoryScope scope{guest_story::Role::managed_host_participant,lease.offer().target,world,binding,{},scope_.session,lease.peer(),scope_.world,r->id,r->client_id.value(),
        lifecycle_life_.mark(),*actor_mark,r->client_lifetime,lease.body_lifetime(),scope_.scene,actor,static_cast<CGameObject*>(actor),owner,&owner->inventory(),r->client,
        guest_story::ManagedIdentity{guest_story::StoryOwnerKey{binding.campaign()},r->birth,request.grant,++managed_generation_,static_cast<IGameObject*>(actor)}};
    if(!guest_story::valid(scope))return false;
    auto managed=std::make_unique<ManagedState>(scope);
    auto active=std::make_unique<RemoteActive>(durable->first,durable->second,pending);
    const auto role=managed->role_life.mark();
    std::optional<std::size_t> retained;
    if(!take_remote_retired(*active,r->remote_prepared->plan.state,retained))return true;
    const auto state=active->custody.acquire(active->durable,role);
    if(!state||!(*state==r->remote_prepared->plan.state))return false;
    managed->wound_seed=*state;
    // Move the existing real stock ruck into the existing ManagedState.
    // No second bag, no new PM/medkit, no duplicate CSE children.
    managed->ruck=std::move(r->remote_prepared->bag);
    managed->remote_active=std::move(active);
    r->remote_prepared.reset();r->managed=std::move(managed);
    if(!managed_clock_change::watch(scope_.scene,scope_.server,role))return false;
    auto owner_current=[this,h,lease,binding](const StoryScope& s){return managed_owner_current(h,lease,binding,s);};
    const auto witness=controller_witness(h,lease,binding);
    StoryWitness motion=[this,h,lease,binding](const StoryScope& s){
        return remote_receipt_current(h,lease,binding,s)&&acknowledged_motion(h,lease,binding,s);
    };
    const auto claim=guest_story::native::claim_managed(guest_story::native::ManagedEvidence(scope,role,*controller,owner_current,witness,{},motion));
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role)||!claim)return false;
    r->managed->story=*claim;
    // Transfer the exact existing Book Lease; never arm another pending
    // observer or let the old kinematic walker step this physical body.
    if(!resident::pending_residents().hold_authenticated_body(endpoint_,remote_listener_,remote_writer_,pending,lease,role))return false;
    r->managed->held=true;
    if(!r->participant->activate_body(role)||!r->participant->active_body_witness())return false;
    u64 wound_step{};
    if(!r->participant->body_native_exact(wound_step)){
        r->managed->wound_capture_fault=true;return false;
    }
    // Only the actual ready physical CActor/owner can now take its exact
    // historical proof immediately before real condition binding. Earlier
    // staging/lease/claim/activation failure leaves the unspent bank row
    // untouched. If this native binding fails after entering, preserve the
    // existing uncertain-custody fault rather than reissue the spent proof.
    auto& actual_active=*r->managed->remote_active;
    if(first_bank.contains(binding)){
        auto receipt=first_bank.take(actual_active.durable,actual_active.world.stock_load);
        if(!receipt||!receipt->consume(actual_active.durable.checkpoint,actual_active.durable.member)||
           !actual_active.custody.expect_first_survival(role,actual_active.durable,*state,*receipt,managed_pstor::installed_functions().has_value())){
            r->managed->wound_capture_fault=true;return false;
        }
        r->managed->wound_fresh=true; // actual immutable first group + real stock trial receipt
    }
    if(!bind_profile_wounds(*r,wound_step)){
        r->managed->wound_capture_fault=true;return false;
    }
    if(!r->participant->primary_motion_pair(true)||!r->managed->controller.open(*claim,witness))return false;
    r->managed->started=true;
    u64 before{},after{};
    if(!r->participant->body_native_exact(before)||!r->managed->controller.drive(*claim,witness)||
       !r->participant->body_native_exact(after)||after!=before)return false;
    r->managed->applied_step=after; // actual first solver still has to advance
    if(retained)remote_retired_[*retained].reset(); // exact actual role now owns the value
    return true;
}
#include "remote_inventory_registry.inc"
#include "remote_gift_registry.inc"
bool frame_authenticated_managed(const Handle& h,const Lease& lease,const personal::Binding& binding){
    if(!verify(h,lease,binding))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->story||
       !r->managed->started||!r->managed->held||!r->participant)return false;
    const auto story=*r->managed->story;const auto role=r->managed->role_life.mark();const auto exact=r->managed->exact;
    const auto witness=controller_witness(h,lease,binding);
    if(!r->managed->remote_active->approval_sent&&!r->managed->remote_active->pending.live())return false;
    u64 step{};if(!r->participant->body_native_exact(step)||step<r->managed->applied_step)return false;
    const bool advanced=step>r->managed->applied_step;
    // Before actual receipt no dynamic world damage/action authority. A
    // real condition clock and solver advance are still required.
    if(remote_receipt_current(h,lease,binding,exact)){
        if(!sample_managed_life(r,lease,binding,step))return false;
        if(advanced&&!remote_inventory_step(*r,step))return false;
    }else{
        if(!observe_wound_step(*r,step)||!r->participant->actor_->g_Alive())return false;
    }
    const auto solved=r->managed->controller.observe(story,witness);
    r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->participant||!r->managed->role_life.mark().same(role))return false;
    if(advanced!=bool(solved)||(solved&&solved->step!=step))return false;
    if(solved){
        const auto actual=r->participant->observe_body(*solved);
        if(!actual||actual->step!=solved->step||!(actual->body==solved->body)||actual->pitch!=solved->pitch)return false;
        const auto native_hp=r->participant->actor_->GetfHealth();
        if(!r->participant->actor_->g_Alive()||!r->actor->apply({actual->body,actual->pitch},native_hp))return false;
        r->managed->solved=*solved;
        if(!resident::pending_residents().record_authenticated_body(endpoint_,remote_listener_,remote_writer_,lease,role,
            {{actual->body,actual->pitch},actual->step,solved->moving,solved_direction(*solved),actual->rig}))return false;
        const auto proof=evidence(h,lease,binding);if(!proof||!gate_ready())return false;
        (void)endpoint_.publish_guest_actor(*proof);
        if(!gate_ready()||!verify(h,lease,binding))return false;
        publish_solved_body_observation(h,lease,binding);
    }
    publish_movement_grant(h,lease,binding); // only real sent solved native body
    r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role))return false;
    // Actual independently acknowledged role approval is handled only
    // after frame_active_ has unwound; the strict final native verifier
    // intentionally rejects a mutation while this stock frame is active.
    r=find(h);if(!r||!r->managed||!r->managed->remote_active)return false;
    StoryWitness stance;
    if(remote_receipt_current(h,lease,binding,exact)&&acknowledged_motion(h,lease,binding,exact)){
        if(solved&&!r->managed->controller.stamina(story,witness,solved->step))return false;
        remote_inventory_frame(*r,step);
        if(!r->managed->wound_capture_fault&&!r->managed->medkit_fault)remote_echo_scan(*r,step);
        remote_inventory_bag_stamp(*r,step);
        if(r->managed->wound_capture_fault||r->managed->medkit_fault)return false;
        if(const auto input=endpoint_.take_native_guest_motion(lease))
            (void)r->managed->controller.submit(*input,story,witness);
        stance=witness;
    }
    // The existing controller consumes only a signed own-role input after
    // the actual native receipt. No arbitrary legacy action/quest dispatch.
    u64 still{};if(!r->managed->controller.drive(story,witness,stance)||!r->participant->body_native_exact(still)||still!=step)return false;
    r->managed->applied_step=still;return true;
}
bool finish_authenticated_admissions(){
    if(!remote_pending_mode_||frame_active_||!gate_ready()||thread_!=std::this_thread::get_id())return false;
    for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active&&!row->managed->remote_active->approval_sent){
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
        const auto exact=row->managed->exact;const auto role=row->managed->role_life.mark();
        if(!acknowledged_motion(h,lease,member,exact))continue;
        auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role))return false;
        auto& active=*r->managed->remote_active;
        const auto state=complete_supply_scene(*r)?r->managed->ruck->capture([&](const auto& e){return exact_supply(*r,e);}):std::nullopt;
        if(!state||!active.custody.snapshot_live(active.durable,role,*state))return false;
        // Actual independently installed OT role ACK + exact native bag
        // readback. The one-shot request remains pending until this owner
        // thread can run the complete durable admission postcondition.
        const auto pending=active.pending;
        if(approve_remote_checkpoint_member(pending,pending.content_digest(),true)){
            r=find(h);
            if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role))return false;
            r->managed->remote_active->approval_sent=true;
        }else join_trace::note("host: final handoff to the guest was refused");
        if(!gate_ready()||!verify(h,lease,member))return false;
    }
    return true;
}
#include "remote_quest_handoff_registry.inc"
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
// Only the same active native row's actual complete physical StockRuck and
// immutable Handoff form a read-only dialogue predicate source. A socket,
// peer GUID, offered row, stale bag or unrelated fixture cannot authorize it.
void drive_authenticated_dialogues(){
    if(frame_active_||!remote_pending_mode_||!gate_ready()||thread_!=std::this_thread::get_id())return;
    for(auto& row:rows_)if(row&&row->managed&&row->managed->remote_active&&row->managed->story){
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
        const auto exact=row->managed->exact;const auto role=row->managed->role_life.mark();
        if(!remote_receipt_current(h,lease,member,exact)||!acknowledged_motion(h,lease,member,exact))continue;
        std::optional<checkpoint_transfer::NativeReceipt> receipt;
        for(const auto& current:endpoint_.checkpoint_native_host_receipts())if(current.live()&&
            current.side()==checkpoint_transfer::NativeSide::host&&current.link_lifetime().same(lease.control_lifetime())&&
            current.owner_lifetime().same(role)&&observer_action::same(current.member(),member)){
            if(receipt){receipt.reset();break;}receipt=current;
        }
        if(!receipt)continue;
        const auto owned=[this,h,lease,member,exact,role](const StoryScope& scope){
            return !frame_active_&&role.alive()&&guest_story::same_owner_scope(exact,scope)&&
                remote_receipt_current(h,lease,member,exact)&&acknowledged_motion(h,lease,member,exact);
        };
        const typed_stock_quest::native::RemoteBagReader read=[&](const StoryScope& expected)->std::optional<personal::State>{
            if(!owned(expected))return {};
            const auto capture=[&]()->std::optional<personal::State>{
                auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role)||
                   r->managed->wound_capture_fault||!r->managed->ruck||!complete_supply_scene(*r))return {};
                const auto audited=r->managed->ruck->capture([&](const auto& e){return exact_supply(*r,e);});
                if(!audited||!pending_inventory::managed_checkpoint_state(*audited))return {};
                const auto& active=*r->managed->remote_active;
                const auto image=active.custody.snapshot_live(active.durable,role,*audited);
                const auto* selected=image?pending_inventory::select_member(image->members,member):nullptr;
                return selected&&selected->state==*audited?audited:std::nullopt;
            };
            const auto first=capture();if(!first||!owned(expected))return {};
            const auto second=capture();return second&&*first==*second?second:std::nullopt;
        };
        // A separate wallet-only witness refuses all unsettled native
        // inventory/physics/condition/save/level transitions. The read is
        // repeated by NativeFields on both sides of the actual original
        // finite CInventoryOwner + server CSE money write, never by a peer.
        const typed_stock_quest::native::RemoteWalletReader wallet=[&](const StoryScope& expected)->std::optional<personal::State>{
            const auto stable=[&](){
                if(!owned(expected)||Device.Paused()||g_bRendering||Device.dwPrecacheFrame||staging_||!prepared_clients_exact()||
                   !remote_writer_.alive()||managed_sleep::busy()||managed_clock_change::checkpoint_blocked()||
                   party_rollback::actions_blocked()||pending_inventory::managed_checkpoint_faulted()||!party_rollback::native_custody_clear())return false;
                auto* r=find(h);
                bool own_delivery=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
                // Only this already-verified actual delivered original
                // handoff may admit its own canonical money settlement
                // while the NPC journal remains held for that last receipt.
                own_delivery=r&&remote_quest_delivered(*r);
#endif
                if(pending_inventory::managed_world_drop_blocked()&&!own_delivery)return false;
                if(!r||!r->managed||!r->managed->remote_active||!r->managed->story||
                   !r->managed->role_life.mark().same(role)||!r->participant||!r->managed->ruck||
                   r->participant->ruck_!=r->managed->ruck.get()||!r->managed->started||!r->managed->held||r->managed->closing||
                   r->managed->wound_capture_fault||r->managed->medkit_fault||r->managed->medkit.active()||r->managed->medkit_request||
                   r->managed->independent_ground||r->managed->drop_pending||r->managed->projectiles.pending()||r->managed->melee.pending()||
                   r->managed->zones.pending()||r->managed->controller.zone_pull_pending()||r->participant->wound_medicine_.active()||
                   !r->participant->checkpoint_resources_clear()||!complete_supply_scene(*r))return false;
                const auto& active=*r->managed->remote_active;
                // No other remote member may hold an unresolved physical
                // world inventory write while the canonical stock Gate is
                // about to commit a finite named NPC's personal balance.
                for(const auto& other:rows_)if(other&&other->managed&&other->managed->remote_active){
                    const auto& a=*other->managed->remote_active;
                    if(a.inventory_medkit||a.inventory_pickup||a.inventory_drop||a.inventory_receipt||a.host_menu_transfer||a.host_credit)return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
                    if(a.quest_handoff&&(&*other!=r||!own_delivery))return false;
#endif
                }
                const auto writer=party_rollback::host_writer_scope();const auto authority=native::companion_authority();
                const auto load=managed_scripted_emission::native_load_serial();
                u64 step{};
                return active.custody.owns(role)&&active.world.valid()&&observer_action::same(active.durable.member.key,member)&&
                    writer.valid()&&writer.epoch==active.world.epoch&&writer.actor==active.world.actor&&
                    writer.level==active.durable.checkpoint.level&&writer.world==active.world.world&&
                    authority.open()&&authority.endpoint==&endpoint_&&authority.session==scope_.session&&authority.world==scope_.world&&
                    private_route_native::scene_serial(&Level())==active.world.scene_birth&&load==active.world.stock_load&&
                    (!remote_fault_load_||load>remote_fault_load_)&&r->managed->solved&&r->participant->body_native_exact(step)&&
                    r->managed->solved->step==step&&r->managed->applied_step==step&&
                    (!r->managed->wound_known||r->participant->wound_clock_current(step));
            };
            if(!stable())return {};
            const auto actual=read(expected);
            return actual&&actual->money&&stable()?actual:std::nullopt;
        };
        typed_stock_quest::native::RemoteHandoffProvider quest;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
        // Synchronous exact owner-frame provider. The retained physical
        // receipt lives inside this Member's RemoteActive and the existing
        // host-wide native journals; no borrowed callback survives here.
        quest={
            [&](const StoryScope& scope){
                if(!owned(scope))return false;
                if(remote_quest_source(h,lease,member,exact,role,false))return true;
                if(auto* r=remote_quest_source(h,lease,member,exact,role,true))return remote_quest_delivered(*r);
                return false;
            },
            [&](const StoryScope& scope,const personal::State& state,personal::Kind kind,u16 count){
                return owned(scope)?remote_quest_debit(h,lease,member,exact,role,state,kind,count):std::nullopt;
            },
            [&](const StoryScope& scope,CGameObject& npc,const managed_supply::debit::Plan& plan){
                return owned(scope)?remote_quest_begin(h,lease,member,exact,role,npc,plan):QuestHandoffOutcome{};
            },
            [&](const StoryScope& scope,CGameObject& npc){
                return owned(scope)?remote_quest_poll(h,lease,member,exact,role,npc):QuestHandoffOutcome{managed_supply::world_drop::Status::pending};
            },
            [&](const StoryScope& scope,CGameObject& npc,const QuestHandoffReceipt& receipt,bool committed,std::optional<std::uint32_t> rewarded_wallet){
                return owned(scope)&&remote_quest_finish(h,lease,member,exact,role,npc,receipt,committed,rewarded_wallet);
            },
            [&]{(void)remote_quest_fault(h,role);}
        };
#endif
        (void)visit_managed_quest(lease,[&](Endpoint& endpoint,const Lease& selected,const guest_story::Book::Ticket& story,
            const guest_story::Book::Witness& native_witness){
            const guest_story::Book::Witness live=[&](const StoryScope& scope){return native_witness(scope)&&owned(scope);};
            (void)typed_stock_quest::native::conversation_update_remote(endpoint,*receipt,selected,story,live,read,wallet,quest);
        });
        if(!gate_ready())return;
    }
}
#endif
// Detached audited values survive an empty Registry. Recheck the exact
// actual stock reader and immutable member group before merging them.
static std::optional<remote_live_group_save::Images> remote_detached_checkpoint_images(const remote_live_group_save::Source& source){
    const auto& world=source.world;
    if(!world.valid()||(remote_fault_load_&&world.stock_load<=remote_fault_load_))return {};
    remote_live_group_save::Images images;
    for(const auto& slot:remote_retired_)if(slot){
        if(slot->world.stock_load<world.stock_load)continue; // actual newer loaded world, not a missing socket
        const auto* durable=slot->custody.retired_source();
        if(!durable||!managed_supply::same_stock_world(slot->world,world)||slot->world.epoch>world.epoch||
           !remote_live_group_save::same(source,*durable))return {};
        const auto capture=slot->custody.snapshot(*durable);if(!capture)return {};
        images.push_back({*durable,world,*capture});
    }
    return remote_live_group_save::merge(source,images)?std::optional<remote_live_group_save::Images>(std::move(images)):std::nullopt;
}
bool remote_live_checkpoint_images(const remote_live_group_save::Source& source,remote_live_group_save::Images& images,
    const pending_inventory::Roster* trial_members=nullptr){
    if(thread_!=std::this_thread::get_id()||frame_active_||staging_||!remote_pending_mode_||!gate_ready()||
       source.world.epoch!=scope_.session||source.world.stock_load!=managed_scripted_emission::native_load_serial())return false;
    for(const auto& row:rows_)if(row){
        // A pending/prepared/excluded body is not an admitted owner. Do not
        // serialize while its independent first trial is unsettled.
        if(!row->owned_client)return false;
        if(trial_members&&!row->managed&&row->remote_prepared&&
           row->remote_prepared->plan.origin==remote_native_owner_startup::Origin::supplemental_trial&&
           !row->remote_prepared->plan.expected_revision&&std::count_if(trial_members->begin(),trial_members->end(),[&](const auto& member){
               return pending_inventory::same(row->member,member);
           })==1)continue; // all independently verified exact actual trials; none belong to the old enrolled group
        if(!row->managed||!row->managed->remote_active)return false;
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
        if(!verify(h,lease,member))return false;
        auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->participant)return false;
        const auto exact=r->managed->exact;const auto role=r->managed->role_life.mark();
        if(!remote_receipt_current(h,lease,member,exact)||!acknowledged_motion(h,lease,member,exact))return false;
        u64 step{};r=find(h);
        if(!r||!r->managed||!r->participant||!r->participant->body_native_exact(step)||!sample_managed_life(r,lease,member,step))return false;
        auto& m=*r->managed;auto& active=*m.remote_active;
        if(!checkpoint_clock_clear(*r,step)||m.wound_capture_fault||m.projectiles.pending()||m.melee.pending()||m.zones.pending()||
           m.controller.zone_pull_pending()||m.medkit.active()||r->participant->wound_medicine_.active()||m.medkit_fault||
           active.inventory_medkit||active.inventory_receipt||active.inventory_pickup||active.inventory_drop||active.host_menu_transfer||active.host_credit||
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT)
           active.quest_handoff||
#endif
           !r->participant->checkpoint_resources_clear()||!m.ruck||r->participant->ruck_!=m.ruck.get()||
           !remote_live_group_save::same(source,active.durable)||!managed_supply::same_stock_world(active.world,source.world)||
           active.world.epoch!=source.world.epoch)return false;
        const auto native_hp=r->participant->actor_->GetfHealth();
        const auto hp=guest_motion::living_health(native_hp);if(!hp||r->actor->get_killer_id()!=UINT16_MAX)return false;
        r->actor->set_health(native_hp);
        if(r->actor->get_health()!=native_hp||guest_motion::living_health(r->actor->get_health())!=hp||!complete_supply_scene(*r))return false;
        const auto state=m.ruck->capture([&](const auto& e){return exact_supply(*r,e);});
        const auto capture=state?active.custody.snapshot_live(active.durable,role,*state):std::nullopt;
        if(!capture||state->health!=*hp||!checkpoint_clock_clear(*r,step)||!complete_supply_scene(*r))return false;
        images.push_back({active.durable,source.world,*capture});
    }
    return remote_live_group_save::merge(source,images).has_value();
}
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)
std::optional<remote_live_group_save::LateCapture> remote_late_checkpoint_images(const remote_live_group_save::Source& source,
    const checkpoint_transfer::Digest& installed,std::uint32_t generation){
    if(thread_!=std::this_thread::get_id()||frame_active_||!remote_pending_mode_||!gate_ready()||staging_||!generation||
       source.original.empty()||source.original.size()>=bootstrap::max_managed_guests)return {};
    auto& first_bank=remote_live_group_save::first_bank();
    first_bank.discard_older(source.world.stock_load);
    // One NEW durable member per actual common writer; multiple real
    // pending supplemental guests are permitted and each owns its own
    // separately verified trial and signed retry notice. Never reject the
    // entire cohort merely because two friends finished joining together.
    if(!first_bank.can_add(source.key,source.world.stock_load))return {};
    const auto requests=endpoint_.checkpoint_native_guest_requests();
    if(requests.empty()||requests.size()>bootstrap::max_managed_guests-source.original.size())return {};
    struct Prepared {
        Handle h;Lease lease;checkpoint_transfer::NativeRequest request;personal::Binding member;
        native_guest_role::Scope role;lifetime::Mark row,actor,controller,bag;
        std::size_t ticket{};
    };
    std::vector<Prepared> waiting;pending_inventory::Roster trials;
    for(const auto& request:requests){
        Row* row=nullptr;
        for(auto& candidate:rows_)if(candidate&&!candidate->managed&&observer_action::same(candidate->member,request.member())){
            if(row)return {};row=&*candidate;
        }
        // A returning existing member still awaiting its actual native
        // admission is not a new kit. Let it activate before any writer.
        if(!row||!row->owned_client||!row->remote_prepared||
           row->remote_prepared->plan.origin!=remote_native_owner_startup::Origin::supplemental_trial||
           pending_inventory::select_member(source.original,row->member)||first_bank.contains(row->member)||!row->lease.alive()||
           !row->lease.control_lifetime().same(request.link_lifetime()))return {};
        const auto h=handle(*row);const auto lease=row->lease;const auto member=row->member;
        if(!remote_stock_ready(h,lease,member))return {};
        const auto role=endpoint_.native_guest_role_request(lease);
        row=find(h);if(!role||!row||!row->remote_prepared||!row->participant||!row->remote_prepared->bag||
            row->remote_prepared->plan.expected_revision||
            !(row->remote_prepared->plan.state==personal::managed_armed_starter())||!native_guest_role::valid(*role))return {};
        const auto actual=native_observation(*row);if(!actual||!(role->token==lease.offer().token)||
            role->world!=scope_.world||!(role->identity==native_guest_actor::game_identity(*actual)))return {};
        const auto actor=row->participant->actor_witness(),controller=row->participant->controller_resource_witness();
        const auto bag=row->remote_prepared->bag->pickup_bag(),row_mark=row->mark.mark();
        if(!actor||!controller||!bag.alive()||!row_mark.alive())return {};
        waiting.push_back({h,lease,request,member,*role,row_mark,*actor,*controller,bag,0});trials.push_back(member);
    }
    const auto order=remote_native_owner_startup::supplemental_order(source.original,trials);if(!order)return {};
    std::sort(waiting.begin(),waiting.end(),[](const auto& a,const auto& b){return a.member.player()<b.member.player();});
    // Every actual native row is either an approved returning role or an
    // explicitly known supplemental trial. No other pending body may be
    // omitted from the original private-inventory/load reconciliation.
    for(const auto& row:rows_)if(row){
        if(row->managed){if(!row->managed->remote_active||!row->managed->remote_active->approval_sent)return {};continue;}
        if(std::count_if(waiting.begin(),waiting.end(),[&](const auto& entry){
            return entry.lease.same_lifetime(row->lease)&&observer_action::same(entry.member,row->member)&&entry.row.same(row->mark.mark());
        })!=1)return {};
    }
    const auto matches=[&](const LateTicket& t,const Prepared& entry){
        return remote_native_owner_startup::same_request(t.request,entry.request)&&t.lease.same_lifetime(entry.lease)&&
            native_guest_motion::exact_scope(t.role,entry.role)&&t.generation==generation&&t.actor.same(entry.actor)&&
            t.controller.same(entry.controller)&&t.bag.same(entry.bag)&&t.row.same(entry.row)&&t.trial.mark().alive();
    };
    const auto source_current=[&](const Prepared& entry){
        // Recheck the real immutable writer, role request and exact actual
        // starter bag after each bounded network wait. No duplicate disk
        // hash, no reissued trial identity, no newly constructed equipment.
        const auto verified=remote_native_owner_startup::detail::capture_scope(endpoint_,remote_listener_,entry.request,installed);
        if(!verified||!entry.request.live()||verified->package.campaign!=source.world.campaign||
           !managed_supply::same_profile(verified->package.target,source.world.profile)||
           verified->package.base.level!=source.key.level||verified->package.base.receipt!=source.key.receipt||
           verified->package.base.byte_count!=source.key.byte_count||verified->package.base.epoch!=source.world.epoch||
           verified->directory.parent_path()!=source.world.root||!remote_stock_ready(entry.h,entry.lease,entry.member))return false;
        const auto role=endpoint_.native_guest_role_request(entry.lease);
        auto* row=find(entry.h);if(!role||!native_guest_motion::exact_scope(*role,entry.role)||!row||row->managed||
           !row->participant||!row->remote_prepared||!row->remote_prepared->bag||
           row->remote_prepared->plan.origin!=remote_native_owner_startup::Origin::supplemental_trial||
           row->remote_prepared->plan.expected_revision||!(row->remote_prepared->plan.state==personal::managed_armed_starter())||
           !row->mark.mark().same(entry.row)||!row->remote_prepared->bag->pickup_bag().same(entry.bag))return false;
        const auto actor=row->participant->actor_witness(),controller=row->participant->controller_resource_witness();
        return actor&&controller&&actor->same(entry.actor)&&controller->same(entry.controller);
    };
    // Never reset a still-present trial to create a replacement nonce.
    // Reap only a genuinely departed exact request; each sibling retains
    // its original trial lifetime and independently signed response.
    for(auto& ticket:late_tickets_)if(ticket&&std::none_of(waiting.begin(),waiting.end(),[&](const auto& entry){
        return remote_native_owner_startup::same_request(ticket->request,entry.request)&&ticket->lease.same_lifetime(entry.lease);
    }))ticket.reset();
    bool all_ready=true;
    for(auto& entry:waiting){
        if(!source_current(entry))return {};
        auto found=std::find_if(late_tickets_.begin(),late_tickets_.end(),[&](const auto& ticket){
            return ticket&&remote_native_owner_startup::same_request(ticket->request,entry.request)&&ticket->lease.same_lifetime(entry.lease);
        });
        if(found==late_tickets_.end()){
            found=std::find_if(late_tickets_.begin(),late_tickets_.end(),[](const auto& ticket){return !ticket;});
            if(found==late_tickets_.end())return {};
            found->emplace(LateTicket{entry.request,entry.lease,entry.role,entry.row,entry.actor,entry.controller,entry.bag,generation,{}});
        }
        if(!matches(**found,entry))return {};
        entry.ticket=std::size_t(found-late_tickets_.begin());
        const auto mark=(*found)->trial.mark();
        // Queue ALL current exact trials, including later-arriving guests.
        // Ack on one socket cannot substitute for another member. A queue
        // retry uses the original nonce/mark/deadline even if congested.
        if(!endpoint_.request_checkpoint_native_late_first(entry.request,entry.lease,entry.role,mark,generation)||
           !endpoint_.checkpoint_native_late_first_ready(entry.request,entry.lease,entry.role,mark,generation))all_ready=false;
    }
    if(!all_ready)return {}; // wait every actual pending guest's own signed rejoin ACK
    const auto still_ready=[&](const Prepared& entry){
        const auto& ticket=late_tickets_[entry.ticket];
        return ticket&&matches(*ticket,entry)&&source_current(entry)&&
            endpoint_.checkpoint_native_late_first_ready(entry.request,entry.lease,entry.role,ticket->trial.mark(),generation);
    };
    for(const auto& entry:waiting)if(!still_ready(entry))return {};
    auto images=remote_detached_checkpoint_images(source);
    if(!images||!remote_live_checkpoint_images(source,*images,&*order))return {};
    const auto live=endpoint_.checkpoint_native_guest_requests();
    if(live.size()!=waiting.size())return {}; // never strand a new request under this writer
    for(const auto& entry:waiting)if(!still_ready(entry)||std::count_if(live.begin(),live.end(),[&](const auto& request){
        return remote_native_owner_startup::same_request(request,entry.request);
    })!=1)return {};
    // Exactly one new physical kit is sealed with this immutable writer.
    // Its siblings were NOT enrolled or copied from another bag; they now
    // hold independent authenticated retry notices for the newer writer.
    // Deterministic stable order progresses one per generation, so after
    // the first reconnect the next previously absent member can enroll.
    const auto& selected=waiting.front();auto* row=find(selected.h);
    if(!pending_inventory::same(selected.member,order->front())||!row||!row->remote_prepared||!still_ready(selected))return {};
    remote_live_group_save::LateTrial trial({selected.member,1,row->remote_prepared->plan.state},generation,
        late_tickets_[selected.ticket]->trial.mark());
    return remote_live_group_save::LateCapture{std::move(trial),std::move(*images)};
}
#endif
bool close_authenticated_managed(Row& r){
    if(!r.managed||!r.managed->remote_active||!r.participant)return false;
    auto& m=*r.managed;auto& active=*m.remote_active;
    if(m.closing)return false;
    if(active.shared_quest_before){stock_quest_pickup::fault(m.role_life.mark());(void)remote_inventory_fault(r);}
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    typed_stock_quest::native::conversation_cancel_managed(r.lease); // exact visit, before any inverse
#endif
    const auto role=m.role_life.mark();
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    if(active.quest_handoff){
        // A promoted ordinary quest item is already actual world custody;
        // no old private bag can overwrite the unresolved one-shot effect.
        (void)remote_quest_fault(handle(r),role);
    }
#endif
    if(active.inventory_drop){
        // Actual public spawn plus a retained private escrow must never
        // write a new checkpoint or a healthy retired member image.
        managed_supply::world_drop::journal().fail();managed_supply::reload::journal().fail();
        m.wound_capture_fault=true;m.medkit_fault=true;
        const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
        party_rollback::managed_condition_fault(r.lease.offer().base.epoch,r.lease.offer().base.level,scope_.world,r.member.campaign(),m.exact.world);
    }
    if(active.host_credit){
        // A possibly paid real public actor0 item with private escrow is
        // never a captured new common save. Retire only into the previous
        // durable source and require actual stock checkpoint recovery.
        managed_supply::reload::journal().fail();m.wound_capture_fault=true;m.medkit_fault=true;
        const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
        party_rollback::managed_condition_fault(r.lease.offer().base.epoch,r.lease.offer().base.level,scope_.world,r.member.campaign(),m.exact.world);
    }
    if(active.inventory_pickup){
        // A removed public stock source awaiting credit is not a complete
        // private checkpoint. Only actual stock load can recover this fault.
        managed_supply::world_pickup::journal().fail();m.wound_capture_fault=true;
        const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
    }
    // Only actual last complete native bag/condition readback is retained.
    // In particular a failed/terminal/stale row cannot overwrite its
    // immutable prior common group with an invented healthy starter.
    if(m.started&&m.wound_bound){
        u64 step{};const bool exact=r.participant->body_native_exact(step)&&!m.wound_capture_fault&&
            observe_wound_step(r,step)&&r.participant->actor_->g_Alive()&&complete_supply_scene(r);
        const auto native_hp=exact?r.participant->actor_->GetfHealth():0.f;
        const auto hp=exact&&r.actor->get_killer_id()==UINT16_MAX?guest_motion::living_health(native_hp):std::nullopt;
        if(hp)r.actor->set_health(native_hp);
        const auto audited=hp&&r.actor->get_health()==native_hp?m.ruck->capture([&](const auto& e){return exact_supply(r,e);}):std::nullopt;
        if(!audited||!active.custody.retire(role,*audited)||!retain_remote_retired(active)){
            const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
        }
    }
    m.closing=true;endpoint_.retire_native_guest_role(r.lease);
    auto& bag=*m.ruck;auto exact=[&](const auto& e){return exact_supply(r,e);};
    if(r.participant->ruck_!=&bag||!complete_supply_scene(r)||!bag.cancel_pending(exact)||
       !bag.unlink([&](auto& e,const auto& ticket){return remove_supply(r,e,ticket);},exact))return false;
    r.participant->ruck_=nullptr;m.ruck.reset();
    if(m.held&&!resident::pending_residents().retire_authenticated_body(r.lease,role))return false;
    m.held=false;m.role_life.retire();
    if(!r.participant->close())return false;
    r.participant.reset();
    if(m.started&&!m.controller.retire_after_detach())return false;
    m.started=false;
    if(m.story&&!guest_story::native::release(*m.story))return false;
    m.story.reset();r.managed.reset();return true;
}

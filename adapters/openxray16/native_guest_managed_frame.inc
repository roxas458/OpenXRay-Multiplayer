// Included inside Registry. This matched, explicitly opted-in fixture hands
// off the pending CDB body to a real native host CActor solver. The current
// bootstrap collider deliberately excludes dynamic object callbacks. The
// extra motion mode must first prove the genuine actor0 pair, sent solved
// body and actual local ACK; no configured mode grants generic stock actions.
#include "managed_ruck_registry.inc"
using StoryScope=guest_story::Scope;
using StoryWitness=guest_story::Book::Witness;
// The only producer of the live bag wound field. No peer, inventory row, or
// legacy profile may infer a clear native actor. This local callback also
// works during the exact retirement inverse (before actual body removal),
// independent of Endpoint admission that has already been withdrawn.
std::optional<std::optional<managed_wound::Snapshot>> profile_wounds(Row& r){
    if(managed_clock_change::checkpoint_blocked()||thread_!=std::this_thread::get_id()||!r.managed||!r.managed->wound_bound||r.managed->wound_capture_fault||!r.managed->ruck||
       !r.managed->role_life.mark().alive()||!r.participant||r.participant->ruck_!=r.managed->ruck.get())return {};
    u64 step{};if(!r.participant->body_native_exact(step))return {};
    const auto actual=r.participant->capture_wounds(step,r.participant->committed_jacket());if(!actual)return {};
    if(r.managed->wound_known){
        if(!r.participant->wound_clock_current(step))return {};
        return std::optional<std::optional<managed_wound::Snapshot>>{std::in_place,*actual};
    }
    if(!actual->rows.empty()||actual->bleeding)return {}; // legacy unknown may never hide a live wound
    return std::optional<std::optional<managed_wound::Snapshot>>{std::in_place,std::nullopt};
}
// Same exact live private actor and consumed game-clock step as wounds.
// Unknown V1-V4 stays absent; no peer, HUD or source profile fills a
// native hunger/radiation value that has not been witnessed.
std::optional<std::optional<managed_metabolism::Snapshot>> profile_metabolism(Row& r){
    if(managed_clock_change::checkpoint_blocked()||thread_!=std::this_thread::get_id()||!r.managed||!r.managed->wound_bound||r.managed->wound_capture_fault||
       !r.managed->ruck||!r.managed->role_life.mark().alive()||!r.participant||r.participant->ruck_!=r.managed->ruck.get())return {};
    u64 step{};if(!r.participant->body_native_exact(step))return {};
    const auto actual=r.participant->capture_metabolism(step,r.participant->committed_jacket());if(!actual)return {};
    if(r.managed->metabolism_known){
        if(!r.participant->metabolism_clock_bound_||!r.participant->wound_clock_current(step))return {};
        return std::optional<std::optional<managed_metabolism::Snapshot>>{std::in_place,*actual};
    }
    if(r.participant->metabolism_clock_bound_||actual->satiety_bits!=managed_metabolism::one||actual->radiation_bits)return {};
    // The old movement-only power operation is not retroactively made
    // durable. Only V5 and true first enrollment know all four values.
    return std::optional<std::optional<managed_metabolism::Snapshot>>{std::in_place,std::nullopt};
}
// The private native psyche has independent durable V6 knowledge, but
// shares the exact consumed wound/metabolism game clock. A restored V1-V5
// actor is verified actually full and remains unknown, never auto-promoted.
std::optional<std::optional<u32>> profile_psy(Row& r){
    if(managed_clock_change::checkpoint_blocked()||thread_!=std::this_thread::get_id()||!r.managed||!r.managed->wound_bound||r.managed->wound_capture_fault||
       !r.managed->ruck||!r.managed->role_life.mark().alive()||!r.participant||r.participant->ruck_!=r.managed->ruck.get())return {};
    u64 step{};if(!r.participant->body_native_exact(step))return {};
    const auto actual=r.participant->capture_psy(step,r.participant->committed_jacket());if(!actual)return {};
    if(r.managed->psy_known){
        if(!r.managed->metabolism_known||!r.participant->psy_clock_bound_||!r.participant->wound_clock_current(step))return {};
        return std::optional<std::optional<u32>>{std::in_place,*actual};
    }
    if(r.participant->psy_clock_bound_||*actual!=managed_metabolism::one)return {};
    return std::optional<std::optional<u32>>{std::in_place,std::nullopt};
}
// Independent exact native info owner. Returning unknown remains unknown
// and no original Lua flag/counter can be read from the canonical story actor.
std::optional<std::optional<managed_survival::Snapshot>> profile_survival(Row& r){
    if(thread_!=std::this_thread::get_id()||!r.managed||!r.managed->wound_bound||r.managed->wound_capture_fault||
       !r.managed->ruck||!r.managed->role_life.mark().alive()||!r.participant||r.participant->ruck_!=r.managed->ruck.get())return {};
    u64 step{};if(!r.participant->body_native_exact(step))return {};
    const auto actual=r.participant->capture_survival_info(step);
    if(!actual||actual->has_value()!=r.managed->survival_known)return {};
    return actual;
}
bool bind_profile_wounds(Row& r,u64 step){
    auto& m=*r.managed;auto& p=*r.participant;
    if(!m.ruck)return !m.wound_seed&&!m.wound_fresh; // movement-only fixture remains outside durable wound ownership
    if(!m.wound_seed||m.wound_bound||p.ruck_!=m.ruck.get())return false;
    const auto seed=*m.wound_seed;
    const auto actual_clear=p.capture_wounds(step);
    if(!actual_clear||!actual_clear->rows.empty()||actual_clear->bleeding)return false;
    // Existing V1/V2 unknown is NEVER silently promoted. Only the exact
    // first enrollment receipt (already verified against its immutable
    // inventory recipe) may establish a known clear fresh native actor.
    const bool known=seed.wounds.has_value()||m.wound_fresh;
    if(m.wound_fresh&&seed.wounds)return false;
    auto expected=seed;
    if(known){
        const auto restore=seed.wounds?*seed.wounds:*actual_clear;
        if(!p.restore_wounds(step,restore)||!p.wound_clock_current(step))return false;
        expected.wounds=restore;
    }
    m.wound_known=known;m.wound_bound=true;
    // The same exact first-enrollment receipt can establish the actual
    // freshly prepared native condition baseline. Old groups are not
    // upgraded merely because the new actor happened to initialize clear.
    const auto actual_metabolism=p.capture_metabolism(step);
    const bool metabolism_known=seed.metabolism.has_value()||m.wound_fresh;
    if(!actual_metabolism||(m.wound_fresh&&seed.metabolism)||(!known&&metabolism_known))return false;
    if(metabolism_known){
        const auto restore=seed.metabolism?*seed.metabolism:*actual_metabolism;
        if(!p.restore_metabolism(step,restore)||!p.metabolism_clock_bound_)return false;
        expected.metabolism=restore;
    }
    m.metabolism_known=metabolism_known;
    const auto actual_psy=p.capture_psy(step);
    const bool psy_known=seed.psy_health_bits.has_value()||m.wound_fresh;
    // Only an actual first-enrollment receipt supplies a newly known full
    // native psyche. V1-V5 returning profiles remain explicitly unknown.
    if(!actual_psy||*actual_psy!=managed_metabolism::one||(m.wound_fresh&&seed.psy_health_bits)||(!metabolism_known&&psy_known))return false;
    if(psy_known){
        const auto restore=seed.psy_health_bits?*seed.psy_health_bits:*actual_psy;
        if(!p.restore_psy(step,restore)||!p.psy_clock_bound_)return false;
        expected.psy_health_bits=restore;
    }
    m.psy_known=psy_known;
    if(!p.bind_survival_info(step,seed.survival,m.wound_fresh))return false;
    const auto survival=p.capture_survival_info(step);
    if(!survival||survival->has_value()!=(seed.survival.has_value()||m.wound_fresh))return false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(m.remote_active){
        if(!m.remote_active->custody.survival_matches(m.role_life.mark(),*survival))return false;
    }else
#endif
    if(!pending_inventory::managed_survival_bound(m.role_life.mark(),*survival))return false;
    m.survival_known=survival->has_value();expected.survival=*survival;
    if(m.survival_known&&!psy_known)return false;
    const auto h=handle(r);const auto owner=m.role_life.mark();
    if(!m.ruck->bind_wound_capture([this,h,owner]()->std::optional<std::optional<managed_wound::Snapshot>>{
        auto* row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {};
        return profile_wounds(*row);
    }))return false;
    if(!m.ruck->bind_metabolism_capture([this,h,owner]()->std::optional<std::optional<managed_metabolism::Snapshot>>{
        auto* row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {};
        return profile_metabolism(*row);
    }))return false;
    if(!m.ruck->bind_psy_capture([this,h,owner]()->std::optional<std::optional<u32>>{
        auto* row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {};
        return profile_psy(*row);
    }))return false;
    if(!m.ruck->bind_survival_capture([this,h,owner]()->std::optional<std::optional<managed_survival::Snapshot>>{
        auto* row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner))return {};
        return profile_survival(*row);
    }))return false;
    if(!m.ruck->bind_worn_capture([this,h,owner](auto& jacket,const auto& child,u16 logical){
        auto* row=find(h);
        if(!row||!row->managed||!row->participant||!row->managed->role_life.mark().same(owner)||
           !row->managed->ruck||!complete_supply_scene(*row))return std::optional<personal::NativeWornOutfit>{};
        auto& bag=*row->managed->ruck;
        if(bag.exact_worn_jacket([&](const auto& e){return exact_supply(*row,e);},
            [&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);})!=&jacket)return std::optional<personal::NativeWornOutfit>{};
        return row->participant->worn_jacket_identity(jacket,child,logical);
    }))return false;
    if(!m.ruck->bind_medusa_clock(seed.medusa_clock))return false;
    if(seed.native_worn){
        if(m.wound_fresh||!pending_inventory::managed_worn_checkpoint_state(seed)||
           !(expected==seed)||p.wound_medicine_.active()||!p.wound_clock_current(step))return false;
        // The acquired complete immutable member image supplied the only
        // permitted V9 identity. Materialize the exact inventory passive,
        // restore physiology on its original rig, THEN install actual
        // native outfit skin and slot before any controller grant.
        auto worn_without_hand=seed;worn_without_hand.hand=0;
        auto worn_without_belt=worn_without_hand;worn_without_belt.belt=0;
        auto passive=worn_without_belt;passive.outfit=0;passive.native_worn.reset();
        auto& stock=*m.ruck;
        const auto exact=[&](const auto& e){return exact_supply(r,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(r,e,t,b);};
        const auto before=stock.capture(exact);
        if(!before||!(*before==passive))return false;
        bool inverse_fault=false;
        const bool restored=stock.visit_passive_jacket(exact,owned,[&](auto& jacket,const auto& child,u16 logical,const auto& slot){
            return p.jacket_skin_preflight(jacket,child,logical,slot,inverse_fault,[&](const personal::NativeWornOutfit& identity){
                if(!(identity==*seed.native_worn)||!complete_supply_scene(r)||stock.exact_worn_jacket(exact,owned)!=&jacket||
                   !p.wound_clock_current(step))return false;
                auto actual=stock.capture_inventory(exact);const auto wounds=p.capture_wounds(step,&jacket);
                const auto metabolism=p.capture_metabolism(step,&jacket);const auto psyche=p.capture_psy(step,&jacket);
                const auto survival=profile_survival(r);const auto clock=stock.capture_medusa_clock();
                if(!actual||!wounds||!metabolism||!psyche||!survival||!clock)return false;
                actual->native_worn=identity;actual->wounds=*wounds;actual->metabolism=*metabolism;actual->psy_health_bits=*psyche;actual->survival=*survival;actual->medusa_clock=*clock;
                // Refusal runs the original physical model/slot inverse.
                return *actual==worn_without_belt&&pending_inventory::managed_worn_checkpoint_state(*actual);
            },true);
        },true);
        if(!restored||inverse_fault)return false;
        if(seed.belt){
            const auto belt=stock.set_medusa_belt(worn_without_belt,true,exact,owned);
            if(belt.status!=managed_supply::reload::Status::applied||!belt.state||!(*belt.state==worn_without_hand))return false;
        }
        if(seed.hand){
            // The body and actual weapon use independently verified native
            // slots. Never restore on the old rig, or substitute the first
            // carried weapon for the exact saved logical hand.
            const auto equipped=stock.restore_saved_worn_hand(worn_without_hand,seed,exact,owned);
            if(equipped.status!=managed_supply::hand::Status::applied||!equipped.state||!(*equipped.state==seed))return false;
        }
    }
    // Only AFTER actual body creation + condition resource Load, restore and
    // full wound readback may the entire original personal state be proved.
    const auto readback=complete_supply_scene(r)?m.ruck->capture([&](const auto& e){return exact_supply(r,e);}):std::nullopt;
    if(!readback||!(*readback==expected))return false;
    m.wound_seed.reset();m.wound_fresh=false;return true;
}
bool checkpoint_wounds(Row& r,u64 step){
    if(!r.managed||!r.participant)return false;
    if(r.managed->ruck){
        const auto actual=profile_wounds(r);const auto metabolism=profile_metabolism(r);const auto psyche=profile_psy(r);
        const auto survival=profile_survival(r);
        if(!actual||!metabolism||!psyche||!survival)return false;
        return r.managed->wound_bound&&r.managed->wound_known==actual->has_value()&&r.managed->metabolism_known==metabolism->has_value()&&
            r.managed->psy_known==psyche->has_value()&&r.managed->survival_known==survival->has_value();
    }
    const auto actual=r.participant->capture_wounds(step);const auto psyche=r.participant->capture_psy(step);
    return actual&&actual->rows.empty()&&!actual->bleeding&&psyche&&*psyche==managed_metabolism::one; // no durable bag, no wounded/psyche image
}
bool observe_wound_step(Row& r,u64 step){
    if(managed_clock_change::checkpoint_blocked()||!r.managed||!r.participant)return false;
    if(!r.managed->ruck)return true; // no durable wound lane on movement-only fixture
    if(!r.managed->wound_bound||r.managed->wound_capture_fault||r.managed->metabolism_known!=r.participant->metabolism_clock_bound_||
       r.managed->psy_known!=r.participant->psy_clock_bound_)return false;
    if(r.managed->wound_known)return r.participant->advance_wound_clock(step);
    // Unknown legacy remains unknown; inspect real native clear state but
    // neither start a hidden wound clock nor authorize a wound mutation.
    const auto actual=r.participant->capture_wounds(step);const auto actual_psy=r.participant->capture_psy(step);
    return actual&&actual->rows.empty()&&!actual->bleeding&&actual_psy&&*actual_psy==managed_metabolism::one;
}

bool managed_owner_current(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!gate_ready()||!verify(h,lease,binding))return false;
    auto* r=find(h);if(!r||!r->managed||r->managed->closing||!r->participant||!r->managed->role_life.mark().alive()||
       !guest_story::same_owner_scope(r->managed->exact,exact))return false;
    auto& p=*r->participant;const auto actor=p.actor_witness(),controller=p.controller_resource_witness();
    return actor&&controller&&actor->same(exact.actor_life)&&p.actor_==exact.actor&&p.resources_intact();
}
bool managed_body_current(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_owner_current(h,lease,binding,exact))return false;
    const auto* r=find(h);return r&&r->participant&&r->participant->active_body_intact()&&r->participant->active_body_witness().has_value();
}
StoryWitness controller_witness(const Handle& h,const Lease& lease,const personal::Binding& binding){
    return [this,h,lease,binding](const StoryScope& s){return managed_body_current(h,lease,binding,s);};
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
// An OV4 movement grant can cite only a fresh OV8 step we really sent for
// this exact paired body. Polling, a bootstrap pose or a current world clock
// cannot establish it. Do not equate moving apart with loss of collision.
std::optional<native_guest_role::Solved> movement_grant_sample(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    bool motion=managed_motion_;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(const auto* row=find(h);row&&row->managed&&row->managed->remote_active)motion=true;
#endif
    if(!motion||!exact.managed||!managed_body_current(h,lease,binding,exact))return {};
    const auto sent=endpoint_.native_solved_body_published(lease);
    const auto request=endpoint_.native_guest_role_request(lease);
    auto* r=find(h);if(!sent||!sent->sample||!request||!r||!r->managed||!r->managed->solved||!r->participant||
       !r->participant->primary_motion_pair(false)||!native_guest_role::follows(*request,sent->scope)||
       sent->scope.identity.id!=exact.native_actor||sent->scope.identity.native_client!=exact.native_client||
       sent->scope.identity.birth!=exact.managed->birth||sent->scope.identity.member!=binding.player()||
       sent->scope.grant!=exact.managed->grant||sent->scope.world!=exact.generation||sent->solved.role!=exact.managed->role||
       !sent->sample->body_step||sent->solved.step>r->managed->solved->step)return {};
    u64 current{};return r->participant->body_native_exact(current)&&r->managed->solved->step==current?std::optional<native_guest_role::Solved>(sent->solved):std::nullopt;
}
bool acknowledged_motion(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    const auto sample=movement_grant_sample(h,lease,binding,exact);
    const auto ack=endpoint_.native_guest_role_current(lease);
    return sample&&ack&&ack->solved.role==sample->role&&ack->solved.step<=sample->step;
}
void publish_movement_grant(const Handle& h,const Lease& lease,const personal::Binding& binding){
    const auto req=endpoint_.native_guest_role_request(lease);
    auto* r=find(h);bool motion=managed_motion_;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(r&&r->managed&&r->managed->remote_active)motion=true;
#endif
    if(!motion||!req||!r||!r->managed||!r->participant)return;
    const auto exact=r->managed->exact;
    if(!movement_grant_sample(h,lease,binding,exact))return;
    r=find(h);if(!r||!r->managed||!r->participant)return;
    const auto body=r->participant->active_body_witness();if(!body)return;
    const native_guest_role::HostEvidence proof(native_guest_role::HostSource(native_guest_actor::Source(life_.mark(),r->mark.mark(),r->client_lifetime),
        r->managed->role_life.mark(),*body),lease,binding,*req,[this,h,lease,binding,exact]{return movement_grant_sample(h,lease,binding,exact);});
    (void)endpoint_.publish_native_guest_role(proof);
}
#include "managed_medkit_registry.inc"
#include "managed_projectile_registry.inc"
#include "managed_zone_registry.inc"
#endif
static Direction solved_direction(const guest_motion::SolvedBody& solved){
    const auto yaw=float(solved.body.yaw*orientation::rad),sn=std::sin(yaw),cs=std::cos(yaw);
    const auto forward=sn*solved.velocity[0]+cs*solved.velocity[2],side=cs*solved.velocity[0]-sn*solved.velocity[2];
    return std::abs(side)>std::abs(forward)?(side<0?Direction::left:Direction::right):(forward<0?Direction::backward:Direction::forward);
}
// A prepared descriptor is not a native role. In particular a multi-peer
// pending cohort must never consume durable inventory or install a story
// scope merely because there is a free numeric slot. This read-only gate
// checks a prospective body and every already-live independent owner first.
bool managed_admission_ready(const Handle& h,const Lease& lease,const personal::Binding& binding,const native_guest_role::Scope& request){
    if(!managed_hooks_||!gate_ready()||!frame_active_||staging_||!verify(h,lease,binding)||!prepared_clients_exact()||
       managed_generation_==UINT64_MAX||managed_clock_change::checkpoint_blocked()||party_rollback::actions_blocked())return false;
    auto* candidate=find(h);if(!candidate||candidate->managed||!candidate->participant||!candidate->owned_client)return false;
    const bool durable=pending_inventory::managed_requested();
    // The independently restored immutable checkpoint cohort is supplied by
    // the actual custody/recovery owner. A nonintegrated or movement-only
    // development fixture must remain single-active.
#if defined(OXRMP_MANAGED_ADMISSION_READY_PRESENT)
    if(durable&&!pending_inventory::managed_admission_ready(lease,binding))return false;
#endif
    if(!managed_hooks_.available(lease)||!verify(h,lease,binding))return false;
    candidate=find(h);if(!candidate||candidate->managed||!candidate->participant||!candidate->owned_client)return false;
    const auto actual=native_observation(*candidate);const auto current_request=endpoint_.native_guest_role_request(lease);
    if(!actual||!current_request||!native_guest_role::valid(request)||!native_guest_role::same_owner(request,*current_request)||
       request.actor_sequence!=current_request->actor_sequence||request.game_sequence!=current_request->game_sequence||
       !(request.token==lease.offer().token)||request.world!=scope_.world||!(request.identity==native_guest_actor::game_identity(*actual)))return false;
    const auto previous=std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return row&&row->managed;});
    if(previous>=bootstrap::max_managed_guests)return false;
    if(previous){
#if defined(OXRMP_MANAGED_ADMISSION_READY_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!durable||!managed_motion_)return false;
#else
        return false;
#endif
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_){
        struct Prior {Handle h;Lease lease;personal::Binding binding;StoryScope exact;lifetime::Mark role;u64 step{};};
        std::vector<Prior> witnessed;witnessed.reserve(bootstrap::max_managed_guests);
        for(auto& row:rows_)if(row&&row->managed){
            const auto& m=*row->managed;
            if(!m.held||!m.started||m.closing||!m.story||!m.solved||!m.ruck||!row->participant||!m.role_life.mark().alive())return false;
            witnessed.push_back({handle(*row),row->lease,row->member,m.exact,m.role_life.mark(),m.solved->step});
        }
        if(witnessed.size()!=std::size_t(previous)||pending_inventory::managed_world_drop_blocked()||managed_sleep::busy()
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
           ||typed_stock_quest::native::transaction_active()
#endif
           )return false;
        for(const auto& w:witnessed){
            if(!acknowledged_motion(w.h,w.lease,w.binding,w.exact))return false;
            auto* r=find(w.h);u64 step{};
            if(!r||!r->managed||!r->participant||!r->managed->role_life.mark().same(w.role)||!r->managed->solved||
               r->managed->solved->step!=w.step||!r->participant->body_native_exact(step)||step!=w.step)return false;
            const auto& m=*r->managed;
            // Do not change the body cohort while an already-authorized
            // native effect, item promotion or wound treatment is unresolved.
            if(!m.wound_bound||m.wound_capture_fault||m.medkit_fault||m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending()||
               m.medkit.active()||r->participant->wound_medicine_.active()||m.medkit_request||m.action_receipt||m.drop_pending||
               m.jacket_pending||m.jacket_drop_pending||m.echo_pending||m.echo_drop_pending||m.medusa_pending||m.box_pending||
               !r->participant->checkpoint_resources_clear()||!complete_supply_scene(*r)||!checkpoint_wounds(*r,step)||!checkpoint_clock_clear(*r,step))return false;
        }
        if(!verify(h,lease,binding)||!gate_ready()||pending_inventory::managed_world_drop_blocked())return false;
        // Prior checks may synchronously hit a native boundary. Borrow only
        // exact still-current owner pointers after all witness callbacks.
        std::array<HostParticipant*,bootstrap::max_managed_guests> exact{};u32 count=0;
        for(const auto& w:witnessed){
            auto* r=find(w.h);
            if(!r||!r->managed||!r->participant||!r->managed->role_life.mark().same(w.role)||!r->managed->solved||
               r->managed->solved->step!=w.step||!guest_story::same_owner_scope(r->managed->exact,w.exact))return false;
            exact[count++]=r->participant.get();
        }
        candidate=find(h);
        if(!candidate||candidate->managed||!candidate->participant||
           !candidate->participant->managed_admission_preflight(exact.data(),count))return false;
        if(!gate_ready()||!find(h))return false;
        for(const auto& w:witnessed){const auto* r=find(w.h);if(!r||!r->managed||!r->managed->role_life.mark().same(w.role))return false;}
        return std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return row&&row->managed;})==previous;
    }
#endif
    return !previous; // the original explicit body-only development fixture
}
bool begin_managed(const Handle& h,const Lease& lease,const personal::Binding& binding,const native_guest_role::Scope& request){
    if(!managed_hooks_||!verify(h,lease,binding)||managed_generation_==UINT64_MAX)return false;
    // Recheck immediately before the first local mutation; an unavailable
    // independent body/ACK/custody prerequisite simply leaves the dormant
    // candidate pending. Never consume a role or recovery reservation.
    if(!managed_admission_ready(h,lease,binding,request))return true;
    auto* r=find(h);if(!r||r->managed||!r->participant||!r->owned_client)return false;
    const auto actual=native_observation(*r);auto& p=*r->participant;
    const auto actor_mark=p.actor_witness(),controller=p.controller_resource_witness();
    if(!actual||!actor_mark||!controller||!p.resources_intact()||!native_guest_role::valid(request)||
       !(request.token==lease.offer().token)||request.world!=scope_.world||!(request.identity==native_guest_actor::game_identity(*actual)))return false;
    const auto world=campaign_world::capture();auto* actor=p.actor_;auto* owner=smart_cast<CInventoryOwner*>(actor);
    if(!actor||!owner||actor==g_actor||!world.valid()||owner->inventory().GetOwner()!=owner)return false;
    const StoryScope scope{guest_story::Role::managed_host_participant,lease.offer().target,world,binding,{},scope_.session,lease.peer(),scope_.world,r->id,r->client_id.value(),
        lifecycle_life_.mark(),*actor_mark,r->client_lifetime,lease.body_lifetime(),scope_.scene,actor,static_cast<CGameObject*>(actor),owner,&owner->inventory(),r->client,
        guest_story::ManagedIdentity{guest_story::StoryOwnerKey{binding.campaign()},r->birth,request.grant,++managed_generation_,static_cast<IGameObject*>(actor)}};
    if(!guest_story::valid(scope))return false;
    r->managed=std::make_unique<ManagedState>(scope);const auto role=r->managed->role_life.mark();
    // Watch only this exact native staged role, while all original world
    // and owner checks still hold. This remains live across ACK loss and
    // reentrant stock callbacks; weak lifetime expires on actual retirement.
    if(!managed_clock_change::watch(scope_.scene,scope_.server,role))return false;
    // Private genuine candidate exclusion BEFORE creating the active native
    // body. The separate action witness is intentionally absent: bootstrap
    // static contacts do not establish safe actual dynamic gameplay authority.
    auto owner_current=[this,h,lease,binding](const StoryScope& s){return managed_owner_current(h,lease,binding,s);};
    const auto witness=controller_witness(h,lease,binding);
    StoryWitness motion;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_)motion=[this,h,lease,binding](const StoryScope& s){return acknowledged_motion(h,lease,binding,s);};
#endif
    const auto claim=guest_story::native::claim_managed(guest_story::native::ManagedEvidence(scope,role,*controller,owner_current,witness,{},motion));
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role)||!claim)return false;
    r->managed->story=*claim;
    if(!install_ruck(*r))return false;
    // Stop old kinematic input/feedback and its item/quest actions before
    // actual stock body registration. The exact lease never falls back.
    if(!managed_hooks_.begin(lease,role))return false;
    r=find(h);if(!r||!r->managed||!r->participant||!r->managed->role_life.mark().same(role))return false;
    r->managed->held=true;
    if(!r->participant->activate_body(role)||!r->participant->active_body_witness())return false;
    u64 wound_step{};
    if(!r->participant->body_native_exact(wound_step)||!bind_profile_wounds(*r,wound_step)){
        r->managed->wound_capture_fault=true;return false;
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_&&!r->participant->primary_motion_pair(true))return false;
#endif
    if(!r->managed->controller.open(*claim,witness))return false;
    r->managed->started=true;
    // Level owner frame is before the actual matched non-MT stock solver.
    // First step is driven neutral; the solver must really advance.
    u64 before{},after{};if(!r->participant->body_native_exact(before)||!r->managed->controller.drive(*claim,witness)||!r->participant->body_native_exact(after)||after!=before)return false;
    r->managed->applied_step=after;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_&&std::count_if(rows_.begin(),rows_.end(),[](const auto& owner){return owner&&owner->managed;})>1){
        // Revoke any previously broad sole-guest action before the staged
        // new role can become an acknowledged physical party member.
        for(const auto& owner:rows_)if(owner&&owner->managed)(void)endpoint_.set_native_guest_action_readonly_host(owner->lease);
    }
#endif
    Msg("OXRMP fixture: actual host native solver body provisioned; no stock gameplay grant");return true;
}
// Observation only: this actual native sample is independent of OV4 role
// admission. The current bootstrap is real stock static solver proof, so it
// may report its solved stance without minting a gameplay grant.
std::optional<native_solved_body::NativeSample> solved_body_observation(const Handle& h,const Lease& lease,const personal::Binding& binding,const StoryScope& exact){
    if(!managed_body_current(h,lease,binding,exact))return {};
    auto* r=find(h);if(!r||!r->managed||!r->managed->solved||!r->participant||!exact.managed)return {};
    const auto& s=*r->managed->solved;u64 step{};
    if(!r->participant->body_native_exact(step)||step!=s.step||!r->participant->active_sample_||r->participant->active_sample_->step!=step)return {};
    native_solved_body::Sample sample{s.body,s.pitch,s.dimensions,s.wheel_radius,s.velocity,s.body_step,s.step_seconds,s.elapsed_seconds,
        static_cast<native_solved_body::Stance>(s.stance),s.jumping,s.moving,s.grounded,s.at_wall,s.support_contact,r->participant->active_sample_->path_distance};
    // Immutable original movement observation from the controller's same
    // completed stock body step, not a second potentially changed read.
    sample.hud_motion=s.hud_motion;
    // The unacknowledged bootstrap body may still be observed for admission,
    // but no private condition is presented unless its real current role
    // and actual V6 native condition clock both already exist.
    const auto ack=endpoint_.native_guest_role_current(lease);
    if(r->managed->psy_known&&ack&&ack->solved.role==exact.managed->role&&ack->solved.step<=step){
        const auto actual=profile_psy(*r);
        if(actual&&actual->has_value())sample.psy_health_bits=**actual;
    }
    return native_solved_body::valid(sample,step)?std::optional<native_solved_body::NativeSample>{{{exact.managed->role,step},sample}}:std::nullopt;
}
void publish_solved_body_observation(const Handle& h,const Lease& lease,const personal::Binding& binding){
    auto* r=find(h);if(!r||!r->managed||!r->managed->solved||!r->participant)return;
    const auto exact=r->managed->exact;const auto identity=native_observation(*r);const auto body=r->participant->active_body_witness();
    if(!identity||!body||!exact.managed)return;
    const native_solved_body::HostEvidence proof(native_solved_body::HostSource(native_guest_actor::Source(life_.mark(),r->mark.mark(),r->client_lifetime),
        r->managed->role_life.mark(),*body),lease,binding,*identity,exact.managed->role,[this,h,lease,binding,exact]{return solved_body_observation(h,lease,binding,exact);});
    (void)endpoint_.publish_native_solved_body(proof);
}
// Shared by the normal owner frame and the pre-writer/pre-route boundary.
// A real native solver step may finish immediately before a stock save or
// change_level callback. Inspect it while the exact private row and ACK still
// resolve; retirement first would silently lose the terminal life edge.
bool sample_managed_life(Row* r,const Lease& lease,const personal::Binding& binding,u64 current_step){
    if(!r||!r->managed||!r->participant||!r->actor||!r->participant->actor_||r->participant->actor_==g_actor||!r->managed->started||!r->managed->held||r->managed->closing||
       current_step<r->managed->applied_step)return false;
    // Sample before controller.observe: its alive-only witness cannot
    // represent the terminal frame. No guest HP/input, stock Hit/Die or
    // actor0 substitution. A provisioned observer without an ACK never votes.
    const auto role=r->managed->role_life.mark();
    const bool advanced=current_step>r->managed->applied_step;
    {
        auto& m=*r->managed;auto& p=*r->participant;
        const auto body=p.active_body_witness();
        auto ack=endpoint_.native_guest_role_current(lease); // exact retained acknowledged grant
        if(!body||!m.exact.managed||!m.exact.actor_life.alive()||p.actor_!=m.exact.actor||
           !m.exact.world.valid()||m.exact.managed->birth!=r->birth||m.exact.native_actor!=r->id||
           m.exact.native_client!=r->client_id.value()){
            m.native_life.gap();m.damage_armed=false;party_rollback::managed_presence(m.native_life,lease.body_lifetime());return false;
        }
        const auto link=lease.body_lifetime();
        const native_guest_actor::GameIdentity identity{r->id,r->client_id.value(),r->birth,binding.player()};
        native_guest_role::Scope expected{};
        bool exact_ack=false;
        if(ack&&ack->op==native_guest_role::Op::grant){
            // Independent game/actor sequence numbers may advance. Authority
            // identity, native birth, owner and solver role may not.
            expected=ack->scope;expected.identity=identity;
            expected.token=lease.offer().token;expected.world=scope_.world;expected.grant=m.exact.managed->grant;
            ack->op=native_guest_role::Op::acknowledge;
            exact_ack=native_guest_role::valid(*ack)&&native_guest_role::same_owner(expected,ack->scope)&&
                ack->solved.role==m.exact.managed->role&&ack->solved.step<=current_step;
        }
        if(ack&&!exact_ack)m.native_life.gap(); // hard mismatch, not transient absence
        auto fault=[&](){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
            if(m.remote_active){const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;}
#endif
            m.wound_capture_fault=true;m.native_life.gap();m.damage_armed=false;
            party_rollback::managed_condition_fault(lease.offer().base.epoch,lease.offer().base.level,scope_.world,binding.campaign(),m.exact.world);
            return false;
        };
        auto confirmed=[&](host_only_rollback::ManagedEdge& edge){
            // Keep the paired private CSE terminal too, before its exact
            // inverse. No dead role is published or rehydrated.
            r->actor->set_health(0.f);
            party_rollback::managed_death(edge);
            return false;
        };
        auto coherent=[](bool alive,float hp){return std::isfinite(hp)&&hp<=1.f&&alive==(hp>0.f);};
        auto terminal_ack=[&](float hp){
            if(exact_ack)if(auto edge=m.native_life.observe(lease.offer().base,binding,m.exact.world,expected,
                   m.exact.managed->role,role,*body,*ack,current_step,false,hp,m.wound_known?link:lifetime::Mark{}))return confirmed(*edge);
            return fault();
        };
        const auto before=p.actor_->GetfHealth();const bool before_alive=p.actor_->g_Alive()!=FALSE;
        if(!coherent(before_alive,before))return fault();
        // A synchronous already-verified native effect (e.g. scripted HP
        // pulse) can call this on an already terminal body at the same solve.
        // Dead condition cannot legally be wound-captured/ticked; observe
        // the actual terminal edge BEFORE that alive-only provider.
        if(!before_alive)return terminal_ack(before);
        // Sample actual native wound progression before the terminal-life
        // decision and any later body/HP publication. Idempotent same solve
        // also covers a checkpoint preflight followed by normal owner frame.
        if(!observe_wound_step(*r,current_step))return fault();
        const auto after=p.actor_->GetfHealth();const bool after_alive=p.actor_->g_Alive()!=FALSE;
        if(!coherent(after_alive,after))return fault();
        if(m.wound_known&&(!ack||exact_ack)){
            // The genuine prior native acknowledged role/body/lease may die
            // from its own already-owned stock wound clock during a missing
            // ACK. Never consume queued impacts or grant any stale action.
            if(auto edge=m.native_life.observe_wound_clock(lease.offer().base,binding,m.exact.world,
                   lease.offer().token,m.exact.managed->grant,scope_.world,identity,m.exact.managed->role,role,*body,link,
                   current_step,before_alive,before,after_alive,after))return confirmed(*edge);
        }
        // Clock death wins before taking even an expired/failed queued batch.
        if(!after_alive)return terminal_ack(after);
        if(!exact_ack){
            if(!ack&&m.wound_known)m.native_life.ack_gap();else m.native_life.gap();
            party_rollback::managed_presence(m.native_life,lease.body_lifetime());
            m.damage_armed=false;
            // The preceding exact stock callbacks already admitted these
            // effects, and a radio contact may already have advanced its
            // source clock. A later missing ACK must not quietly erase
            // them or authorize a stale hit. Fence the prior durable image
            // only when the necessary next solve cannot settle a real queue.
            if(advanced&&(m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending()))return fault();
            if(advanced&&!p.apply_static_impact(current_step,current_step,false))return fault();
        }else{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            // All actual stock event lanes were captured at the preceding
            // solved step. Apply their exact local order before a NEW solver
            // contact; the terminal sample still wins every downstream step.
            if(advanced&&!consume_managed_damage(*r,current_step,exact_ack))return fault();
            // The one actual static contact read may invoke the same exact
            // worn owner/child condition transaction as the previous queue.
            if(advanced&&p.actor_->g_Alive()&&!p.apply_static_impact(m.damage_armed?m.damage_after:current_step,current_step,m.damage_armed&&exact_ack,
                [&](float power,const std::array<float,3>& direction){return apply_worn_static_strike(*r,current_step,power,direction);})){
                if(m.wound_known)m.wound_capture_fault=true;return fault();
            }
            // Exact solved-body material component follows earlier queued
            // hits and this solve's stock contact. It can change only the
            // actual durable private radiation word, not incoming peer HP.
            if(advanced&&p.actor_->g_Alive()&&m.wound_known&&m.metabolism_known){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
                if(m.remote_active){if(!remote_material_radiation(*r,m.applied_step,current_step))return fault();}
                else
#endif
                if(!p.apply_material_radiation(m.applied_step,current_step,[&]{return complete_supply_scene(*r);}))return fault();
            }
#else
            if(advanced&&p.actor_->g_Alive()&&!p.apply_static_impact(m.damage_armed?m.damage_after:current_step,current_step,m.damage_armed&&exact_ack))return fault();
#endif
            m.damage_after=current_step;m.damage_armed=exact_ack;
            const auto hp=p.actor_->GetfHealth();const bool alive=p.actor_->g_Alive()!=FALSE;
            if(!coherent(alive,hp))return fault();
            if(auto edge=m.native_life.observe(lease.offer().base,binding,m.exact.world,expected,
                   m.exact.managed->role,role,*body,*ack,current_step,alive,hp,m.wound_known?link:lifetime::Mark{}))return confirmed(*edge);
            if(!alive)return fault();
            party_rollback::managed_presence(m.native_life,lease.body_lifetime());
        }
    }
    // A terminal/indeterminate native value is never a valid new save or
    // movement sample, even when no acknowledged edge could be certified.
    const auto hp=r->participant->actor_->GetfHealth();
    if(!std::isfinite(hp)||hp<=0.f||hp>1.f||!r->participant->actor_->g_Alive())return false;
    if(r->managed->wound_known){
        // Current stock wound tick may change HP before the inventory action
        // phase. The actual private CSE must agree before any native bag
        // captures State; no separate client-supplied HP projection.
        const auto read=guest_motion::living_health(hp);if(!read||r->actor->get_killer_id()!=UINT16_MAX)return false;
        r->actor->set_health(hp);
        if(r->actor->get_health()!=hp||guest_motion::living_health(r->actor->get_health())!=read)return false;
    }
    return true;
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
void managed_readonly_action_frame(const Handle& h,const Lease& lease,const personal::Binding& binding){
    namespace na=native_guest_action;
    if(!endpoint_.set_native_guest_action_readonly_host(lease)||!managed_action_context())return;
    (void)endpoint_.handle_native_guest_action(lease,[&](const na::Accepted& accepted)->na::Outcome{
        auto* row=find(h);if(!row||!row->managed||!row->managed->story||!row->managed->ruck||
           !accepted.lease().same_lifetime(lease)||!accepted.live(managed_action_now()))return {na::Status::stale};
        if(!na::subscription(accepted.request().verb))return {na::Status::denied};
        const auto mark=row->managed->role_life.mark();
        const auto exact=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,binding));
        if(!exact||!acknowledged_motion(h,lease,binding,*exact))return {na::Status::stale};
        row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(mark)||
           !guest_story::same_owner_scope(*exact,row->managed->exact))return {na::Status::stale};
        const auto state=managed_medkit_inventory(*row);return state?known_supply_outcome(na::Status::idle,*state,0):na::Outcome{na::Status::denied};
    });
}
#endif
bool frame_managed(const Handle& h,const Lease& lease,const personal::Binding& binding){
    if(!verify(h,lease,binding))return false;
    auto* r=find(h);if(!r||!r->managed||!r->managed->story||!r->managed->started||!r->managed->held||!r->participant)return false;
    const auto story=*r->managed->story;const auto role=r->managed->role_life.mark();const auto witness=controller_witness(h,lease,binding);
    // Observe the previous genuine stock physics step, not the next wish.
    u64 current_step{};
    if(!r->participant->body_native_exact(current_step)||current_step<r->managed->applied_step)return false;
    const bool advanced=current_step>r->managed->applied_step;
    if(!sample_managed_life(r,lease,binding,current_step))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Consume a previously staged exact local action only after terminal
    // damage observation and before this new native body/HP is captured.
    if(advanced&&!managed_medkit_step(h,lease,binding,current_step))return false;
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role))return false;
#endif
    const auto solved=r->managed->controller.observe(story,witness);
    r=find(h);if(!r||!r->managed||!r->participant||!r->managed->role_life.mark().same(role))return false;
    if(advanced!=bool(solved)||(solved&&solved->step!=current_step))return false;
    if(solved){
        // Independent exact native owner's same-step Body/CForm/AI readback
        // must agree with the actual movement controller sample.
        const auto actual=r->participant->observe_body(*solved);
        if(!actual||actual->step!=solved->step||!(actual->body==solved->body)||actual->pitch!=solved->pitch)return false;
        const auto native_hp=r->participant->actor_->GetfHealth();
        if(!r->participant->actor_->g_Alive()||!r->actor->apply({actual->body,actual->pitch},native_hp))return false;
        r->managed->solved=*solved;
        if(!managed_hooks_.feedback(lease,role,{{actual->body,actual->pitch},actual->step,solved->moving,solved_direction(*solved),actual->rig}))return false;
        if(!verify(h,lease,binding))return false;
        const auto proof=evidence(h,lease,binding);if(!proof||!gate_ready())return false;
        (void)endpoint_.publish_guest_actor(*proof); // actual solved OV1/OV2, NOT a role grant
        if(!gate_ready()||!verify(h,lease,binding))return false;
        publish_solved_body_observation(h,lease,binding);
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_){
        r=find(h);if(!r||!r->participant||!r->participant->primary_motion_pair(false))return false;
        publish_movement_grant(h,lease,binding);
        r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role))return false;
        if(solved&&!r->managed->controller.stamina(story,witness,solved->step))return false;
        if(std::count_if(rows_.begin(),rows_.end(),[](const auto& owner){return owner&&owner->managed;})>1)
            managed_independent_medicine_frame(h,lease,binding);
        else managed_action_frame(h,lease,binding);
        if(const auto input=endpoint_.take_native_guest_motion(lease)){
            r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role))return false;
            // A stale/displaced receipt is disposable, not a session fault.
            (void)r->managed->controller.submit(*input,story,witness);
        }
    }
#endif
    r=find(h);if(!r||!r->managed||!r->managed->role_life.mark().same(role))return false;
    StoryWitness stance;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(managed_motion_)stance=witness; // drive independently rechecks real OV4 + owner pair before mutation
#endif
    u64 still{};if(!r->managed->controller.drive(story,witness,stance)||!r->participant||!r->participant->body_native_exact(still)||still!=current_step)return false;
    r->managed->applied_step=still;return true;
}
bool close_managed_participant(Row& r){
    if(!r.managed)return true;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(r.managed->remote_active)return close_authenticated_managed(r);
#endif
    auto& m=*r.managed;if(m.closing)return false;
    // Preserve the last actual body wound state on an ordinary retirement,
    // before native role/body/rig marks disappear. A refused/terminal sample
    // must not replace its prior durable image; native cleanup still follows.
    if(m.wound_bound&&m.wound_known&&!m.wound_capture_fault&&m.started&&m.held&&r.participant){
        u64 step{};
        if(!r.participant->body_native_exact(step)||!sample_managed_life(&r,r.lease,r.member,step))
            m.wound_capture_fault=true; // inverse must still run, cannot retain a partial/stale state
        else if(!checkpoint_clock_clear(r,step)){
            // A disconnect before the next genuine condition tick cannot
            // retain the old V5 state against a newly advanced/rewound world
            // clock. The old durable group survives; no synthetic sleep or
            // death event, no delayed clock effect in a replacement body.
            m.wound_capture_fault=true;
            party_rollback::managed_condition_fault(r.lease.offer().base.epoch,r.lease.offer().base.level,scope_.world,r.member.campaign(),m.exact.world);
        }
    }
    // At retirement the pending impact queues will lose their actual
    // body/role. If that preceding genuine solver step could not drain an
    // accepted receipt (including a same-step disconnect), do not commit a
    // conveniently undamaged returning profile. The exact current host
    // lineage/authority check inside this fence excludes unrelated/new
    // worlds and a previously confirmed terminal rollback.
    if(m.projectiles.pending()||m.melee.pending()||m.zones.pending()||m.controller.zone_pull_pending()){
        m.wound_capture_fault=true;m.native_life.gap();m.damage_armed=false;
        party_rollback::managed_condition_fault(r.lease.offer().base.epoch,r.lease.offer().base.level,scope_.world,r.member.campaign(),m.exact.world);
    }
    // The existing durable profile has no active treatment timer. A live
    // paid boost must never be silently discarded and saved as complete.
    if(m.wound_known&&r.participant&&(m.medkit.active()||r.participant->wound_medicine_.active()||m.medkit_fault))m.wound_capture_fault=true;
    m.closing=true;
    // Withdraw role first, but preserve exact local marks until the actual
    // native inverse. No callback into the stock scheduler at this point.
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    typed_stock_quest::native::conversation_cancel_managed(r.lease);
#endif
    endpoint_.retire_native_guest_role(r.lease);
    const auto role=m.role_life.mark();
    if(!retire_ruck(r))return false;
    if(m.held&&!managed_hooks_.retire(r.lease,role))return false;
    m.held=false;m.role_life.retire();
    // Close real stock body/model/actor and exact protected NETID row before
    // clearing the independent movement owner. No lease-current callback or
    // generic net_Destroy is needed during this native inverse.
    if(!r.participant||!r.participant->close())return false;
    r.participant.reset();
    if(m.started&&!m.controller.retire_after_detach())return false;
    m.started=false;
    if(m.story&&!guest_story::native::release(*m.story))return false;
    m.story.reset();r.managed.reset();return true;
}

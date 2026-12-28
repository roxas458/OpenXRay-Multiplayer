// Inside the matched contact Registry. All method calls come from the
// owner-thread sleep coordinator, never directly from a peer request.
private:
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
std::optional<std::vector<Endpoint::NativePartyMember>> remote_sleep_members(){return remote_condition_members();}
bool remote_sleep_party_current(const std::vector<Lease>& expected){
    const auto party=remote_sleep_members();if(!party||party->size()!=expected.size())return false;
    for(const auto& row:*party)
        if(std::count_if(expected.begin(),expected.end(),[&](const auto& lease){return lease.same_lifetime(row.lease);})!=1)return false;
    return true;
}
Row* remote_sleep_row(const Lease& lease,bool stationary){
    auto* r=remote_condition_row(lease);if(!r||!r->managed||!r->managed->solved)return nullptr;
    const auto& solved=*r->managed->solved;
    if(stationary&&(!solved.grounded||solved.stance!=guest_motion::Box::standing||solved.moving||solved.jumping))return nullptr;
    return r;
}
#endif
Row* sleep_row(const Lease& lease){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return remote_sleep_row(lease,true);
#endif
    bool visited=false;
    if(!visit_managed_zone_member(lease,[&](const CActor&,const CSE_ALifeCreatureActor&,const Lease& exact,
        const Observation&,const guest_motion::SolvedBody& solved){visited=exact.same_lifetime(lease)&&solved.step&&solved.grounded&&solved.stance==guest_motion::Box::standing&&!solved.moving&&!solved.jumping;} )||!visited)return nullptr;
    for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&row->managed&&row->participant)return &*row;
    return nullptr;
}
managed_sleep::Scope sleep_scope(const Row& r)const noexcept{
    return {scope_.session,scope_.level,private_route_native::scene_serial(scope_.scene),managed_scripted_emission::native_load_serial(),scope_.world,
        r.lease.body_lifetime(),r.managed->role_life.mark()};
}
Row* sleep_reborrow(const Handle& h,const Lease& lease,const managed_sleep::Scope& exact)noexcept{
    auto* row=find(h);
    return gate_ready()&&row&&row->lease.same_lifetime(lease)&&row->actor&&row->managed&&row->participant&&
        row->managed->solved&&sleep_scope(*row).same(exact)?row:nullptr;
}
bool sleep_effect_clear(const Row& r)const noexcept{
    const auto& m=*r.managed;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_&&(!m.remote_active||m.remote_active->inventory_medkit||m.remote_active->inventory_pickup||
       m.remote_active->inventory_receipt||m.remote_active->host_menu_transfer||m.remote_active->host_credit||m.independent_ground))return false;
#endif
    return m.held&&m.started&&!m.closing&&m.ruck&&m.wound_bound&&m.wound_known&&m.metabolism_known&&!m.wound_capture_fault&&
        !m.projectiles.pending()&&!m.melee.pending()&&!m.zones.pending()&&!m.controller.zone_pull_pending()&&!m.medkit.active()&&!r.participant->wound_medicine_.active()&&
        !m.medkit_request&&!m.drop_pending&&!m.jacket_pending&&!m.jacket_drop_pending&&!m.echo_pending&&!m.echo_drop_pending&&!m.medusa_pending&&!m.box_pending&&!m.medkit_fault&&
        !pending_inventory::managed_world_drop_blocked()&&!managed_clock_change::checkpoint_blocked()
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        &&!typed_stock_quest::native::transaction_active()
#endif
        ;
}
std::optional<personal::State> sleep_inventory(Row& r,u64 step){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return remote_inventory_capture(r,step);
#endif
    // This is a private condition-only snapshot, not an ordinary medkit
    // action. Preserve native worn identity even in the matched local path.
    if(!r.managed||!r.managed->ruck||!r.participant||!complete_supply_scene(r))return {};
    const auto state=r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
    return state&&pending_inventory::managed_checkpoint_state(*state)?state:std::nullopt;
}
public:
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
template<class Callback>bool with_remote_sleep_party(const std::vector<Lease>& expected,Callback&& cb){
    if(frame_active_||thread_!=std::this_thread::get_id())return false;
    struct End{bool& flag;~End(){flag=false;}} end{frame_active_};frame_active_=true;
    return remote_sleep_party_current(expected)&&cb(*this,expected)&&remote_sleep_party_current(expected);
}
template<class Visitor>bool visit_remote_sleep_party(Visitor&& inspect){
    if(frame_active_||thread_!=std::this_thread::get_id())return false;
    struct End{bool& flag;~End(){flag=false;}} end{frame_active_};frame_active_=true;
    const auto party=remote_sleep_members();if(!party)return false;
    std::vector<Lease> expected;
    for(const auto& member:*party)expected.push_back(member.lease);
    for(const auto& member:*party){
        auto* r=remote_sleep_row(member.lease,true);if(!r||!r->actor||!r->participant||!r->managed||!r->managed->solved)return false;
        const auto pose=native_observation(*r);if(!pose)return false;
        inspect(static_cast<const CActor&>(*r->participant->actor_),static_cast<const CSE_ALifeCreatureActor&>(*r->actor),
            member.lease,*pose,*r->managed->solved,true);
        if(!remote_sleep_party_current(expected)||!remote_sleep_row(member.lease,true))return false;
    }
    return remote_sleep_party_current(expected);
}
#endif
// Independent complete endpoint roster proof before/after the owner
// transaction. Unlike the pre-clock geometry witness, this does not need
// the old solved HP after a real condition commit changed it. Per-member
// native body/step/condition readbacks remain mandatory below.
bool sleep_party_current(const std::vector<Lease>& expected){
    if(thread_!=std::this_thread::get_id()||frame_active_||!gate_ready()||!managed_motion_||staging_||!prepared_clients_exact())return false;
    const auto party=endpoint_.native_guest_party_members();
    if(!party||party->empty()||party->size()!=expected.size()||
       std::size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& row){return bool(row);}))!=party->size())return false;
    for(const auto& member:*party){
        if(std::count_if(expected.begin(),expected.end(),[&](const auto& lease){return lease.same_lifetime(member.lease);})!=1)return false;
        unsigned found=0;
        for(const auto& row:rows_)if(row&&row->lease.same_lifetime(member.lease)&&observer_action::same(row->member,member.binding)&&
           row->managed&&row->managed->solved&&row->managed->story&&row->actor&&row->participant)++found;
        if(found!=1)return false;
    }
    return true;
}
struct SleepPrepared{managed_sleep::Scope scope;u64 step;personal::State bag;};
std::optional<managed_sleep::Scope> sleep_current(const Lease& lease){
    auto* row=sleep_row(lease);if(!row)return {};
    const auto exact=sleep_scope(*row);return exact.valid()?std::optional<managed_sleep::Scope>(exact):std::nullopt;
}
std::optional<SleepPrepared> sleep_prepare(const Lease& lease,std::uint8_t hours,u64 before_game,bool hold){
    auto* row=sleep_row(lease);if(!row||!sleep_effect_clear(*row)||!row->actor)return {};
    const auto h=handle(*row);const auto exact=sleep_scope(*row);u64 step{};
    if(!exact.valid()||!row->participant->body_native_exact(step)||row->actor->get_killer_id()!=UINT16_MAX)return {};
    row=sleep_reborrow(h,lease,exact);
    if(!row||!sleep_effect_clear(*row)||step!=row->managed->solved->step||!row->participant->wound_clock_current(step))return {};
    const auto bag=sleep_inventory(*row,step);
    row=sleep_reborrow(h,lease,exact);
    if(!row||!sleep_effect_clear(*row)||!bag||!bag->wounds||!bag->metabolism||!bag->wounds->rows.empty()||bag->wounds->bleeding||
       bag->metabolism->radiation_bits||(bag->belt&&!bag->medusa_clock)||
       bool(bag->native_worn)!=bool(row->participant->committed_jacket())||row->managed->psy_known!=bag->psy_health_bits.has_value()||
       !row->participant->prepare_sleep(step,hours,before_game,bag->psy_health_bits,bag->belt,bag->medusa_clock))return {};
    row=sleep_reborrow(h,lease,exact);
    if(!row||!sleep_effect_clear(*row)){(void)sleep_cancel_prepared(lease,exact);return {};}
    // The local non-mutating plan exists now. Do not lose it if constructing
    // the complete private-state receipt throws or the post-check refused.
    try{
        SleepPrepared result{exact,step,*bag};
        if(!hold)row->participant->cancel_sleep();
        return result;
    }catch(...){(void)sleep_cancel_prepared(lease,exact);return {};}

}
bool sleep_commit(const Lease& lease,const SleepPrepared& prepared,u64 before_game,u64 after_game){
    auto* row=sleep_row(lease);if(!row||!sleep_effect_clear(*row)||!row->actor||!sleep_scope(*row).same(prepared.scope))return false;
    const auto h=handle(*row);u64 step{};
    if(!row->participant->body_native_exact(step)||step!=prepared.step)return false;
    row=sleep_reborrow(h,lease,prepared.scope);
    std::optional<u32> resulting_psy;std::optional<managed_medusa_belt::Clock> resulting_clock;
    if(!row||!sleep_effect_clear(*row)||(prepared.bag.belt&&!prepared.bag.medusa_clock)||
       bool(prepared.bag.native_worn)!=bool(row->participant->committed_jacket())||row->managed->psy_known!=prepared.bag.psy_health_bits.has_value()||
       !row->participant->commit_sleep(step,before_game,after_game,resulting_psy,resulting_clock))return false;
    row=sleep_reborrow(h,lease,prepared.scope);
    if(!row||!sleep_effect_clear(*row)||!row->participant->actor_)return false;
    const auto native_hp=row->participant->actor_->GetfHealth();
    const auto hp=guest_motion::living_health(native_hp);if(!hp||!row->participant->actor_->g_Alive()||row->actor->get_killer_id()!=UINT16_MAX)return false;
    // Keep the actual binary32 native actor and authoritative CSE identical.
    // Quantization belongs only to the independent logical/wire health.
    row->actor->set_health(native_hp);
    if(row->actor->get_health()!=native_hp||guest_motion::living_health(row->actor->get_health())!=hp)return false;
    // Native condition provider changed only permitted health/metabolism/psyche;
    // prove the complete real private ruck and unchanged durable equipment,
    // money, hand slot, wounds and logical IDs. No mint/debit on sleeping.
    const auto actual=sleep_inventory(*row,step);
    row=sleep_reborrow(h,lease,prepared.scope);
    if(!row||!sleep_effect_clear(*row)||!actual||!actual->metabolism||actual->health!=*hp||
       resulting_psy.has_value()!=prepared.bag.psy_health_bits.has_value()||actual->psy_health_bits!=resulting_psy)return false;
    auto expected=prepared.bag;expected.health=*hp;expected.metabolism=actual->metabolism;expected.psy_health_bits=resulting_psy;
    expected.medusa_clock=resulting_clock;
    return *actual==expected&&row->participant->wound_clock_current(step);
}
// The exact just-committed HP can differ from the previously published
// SolvedBody. The immediately following Lua time_end runs before the next
// native pose publication; reborrow its same actual body/role without
// demanding an impossible already-updated solved HP. No new mutation here.
bool sleep_post_clock_current(const Lease& lease,const managed_sleep::Scope& exact,u64 step){
    if(!step||!endpoint_.native_guest_role_current(lease))return false;
    for(auto& slot:rows_)if(slot&&slot->lease.same_lifetime(lease)&&slot->managed&&slot->participant&&sleep_scope(*slot).same(exact)){
        const auto h=handle(*slot);const auto member=slot->member;
        if(!verify(h,lease,member))return false;
        auto* row=sleep_reborrow(h,lease,exact);if(!row||!sleep_effect_clear(*row))return false;
        u64 actual{};if(!row->participant->body_native_exact(actual)||actual!=step)return false;
        row=sleep_reborrow(h,lease,exact);
        if(!row||!row->participant->actor_||!row->participant->wound_clock_current(step)||!endpoint_.native_guest_role_current(lease))return false;
        const auto hp=guest_motion::living_health(row->participant->actor_->GetfHealth());
        return hp&&row->participant->actor_->g_Alive()&&row->actor->get_health()==row->participant->actor_->GetfHealth()&&guest_motion::living_health(row->actor->get_health())==hp;
    }
    return false;
}
// Original dream_callback2 already restored host UI/input. Do not demand
// the same standing/restrictor pose while waiting for stock INFO echoes.
// This final read requires a fresh genuine solved body AFTER the committed
// clock, same exact lease/role/world, consumed condition clock and complete
// private native bag. No new healing, voting or world operation admitted.
bool sleep_wake_current(const Lease& lease,const managed_sleep::Scope& exact,u64 settled_step){
    if(!settled_step||!exact.valid())return false;
    u64 observed{};
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_){
        auto* current=remote_sleep_row(lease,false);if(!current||!current->managed->solved||current->managed->solved->step<=settled_step)return false;
        observed=current->managed->solved->step;
    }else
#endif
    if(!visit_managed_zone_member(lease,[&](const CActor&,const CSE_ALifeCreatureActor&,const Lease& current,
        const Observation&,const guest_motion::SolvedBody& solved){if(current.same_lifetime(lease)&&solved.step>settled_step)observed=solved.step;})||!observed)return false;
    for(auto& slot:rows_)if(slot&&slot->lease.same_lifetime(lease)&&slot->managed&&slot->participant&&sleep_scope(*slot).same(exact)){
        const auto h=handle(*slot);u64 step{};
        if(!slot->participant->body_native_exact(step)||step!=observed)return false;
        auto* row=sleep_reborrow(h,lease,exact);
        if(!row||!row->managed->held||row->managed->closing||row->managed->wound_capture_fault||!row->managed->wound_known||
           !row->managed->metabolism_known||!row->participant->actor_||!row->participant->wound_clock_current(step))return false;
        const auto actual=sleep_inventory(*row,step);
        row=sleep_reborrow(h,lease,exact);
        if(!row||!row->participant->actor_||!actual||!actual->wounds||!actual->metabolism||!row->participant->wound_clock_current(step))return false;
        const auto hp=guest_motion::living_health(row->participant->actor_->GetfHealth());
        return hp&&row->participant->actor_->g_Alive()&&actual->health==*hp&&row->actor->get_health()==row->participant->actor_->GetfHealth()&&guest_motion::living_health(row->actor->get_health())==hp;
    }
    return false;
}
bool sleep_cancel_prepared(const Lease& lease,const managed_sleep::Scope& exact)noexcept{
    if(thread_!=std::this_thread::get_id())return false;
    // Retired local role destroys its read-only plan. A still-live old role
    // can discard that plan by exact weak lifetime and world identity alone;
    // no new body capture, solved-pose/ACK authority, stock mutation or mint.
    if(!exact.role.alive())return true;
    for(auto& row:rows_)if(row&&row->managed&&row->participant&&row->managed->role_life.mark().same(exact.role)){
        const auto actual=sleep_scope(*row);
        if(actual.epoch!=exact.epoch||actual.level!=exact.level||actual.scene!=exact.scene||actual.load!=exact.load||
           actual.generation!=exact.generation||row->lease.session()!=lease.session()||row->lease.world()!=lease.world()||
           !bootstrap::same(row->lease.offer(),lease.offer())||(lease.alive()&&!row->lease.same_lifetime(lease)))return false;
        // A dead lease can coexist briefly with the old still-live native
        // role during teardown. The exact weak ROLE identity and original
        // value-only world/offer still name that read-only plan uniquely.
        row->participant->cancel_sleep();return true;
    }
    return !exact.role.alive();
}
std::optional<std::uint64_t> sleep_request(const std::vector<Lease>& leases,std::uint8_t hours){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return endpoint_.request_checkpoint_native_sleep(leases,hours);
#endif
    return endpoint_.request_native_party_sleep(leases,hours);
}
std::optional<native_party_sleep::Vote> sleep_vote(const Lease& lease,std::uint64_t ticket)const{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return endpoint_.checkpoint_native_sleep_vote(lease,ticket);
#endif
    return endpoint_.native_party_sleep_vote(lease,ticket);
}
bool sleep_begin(const std::vector<Lease>& leases,std::uint64_t ticket){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return endpoint_.begin_checkpoint_native_sleep(leases,ticket);
#endif
    return endpoint_.begin_native_party_sleep(leases,ticket);
}
bool sleep_finish(const std::vector<Lease>& leases,std::uint64_t ticket){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    if(remote_pending_mode_)return endpoint_.finish_checkpoint_native_sleep(leases,ticket);
#endif
    return endpoint_.finish_native_party_sleep(leases,ticket);
}

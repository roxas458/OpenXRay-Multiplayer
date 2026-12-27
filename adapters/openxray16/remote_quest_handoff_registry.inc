// Included only in the actual authenticated native Registry when the
// independent signed OL original-choice deferred receipt channel exists.
// This uses the existing real stock CSE/ALife promotion and NPC take, the
// same global world custody journals, and this member's actual Handoff.
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
using QuestHandoff=managed_supply::npc_handoff::Pending;
using QuestHandoffOutcome=managed_supply::npc_handoff::Outcome;
using QuestHandoffReceipt=managed_supply::npc_handoff::Receipt;
QuestHandoffOutcome remote_quest_fault(const Handle& h,const lifetime::Mark& role)noexcept{
    namespace nh=managed_supply::npc_handoff;namespace wd=managed_supply::world_drop;
    nh::journal().fail();wd::journal().fail();
    if(auto* r=find(h);r&&r->managed&&r->managed->remote_active&&r->managed->role_life.mark().same(role)){
        r->managed->wound_capture_fault=true;
        const auto load=managed_scripted_emission::native_load_serial();remote_fault_load_=load?load:UINT64_MAX;
        party_rollback::managed_condition_fault(r->lease.offer().base.epoch,r->lease.offer().base.level,scope_.world,r->member.campaign(),r->managed->exact.world);
    }
    return {wd::Status::recovery};
}
// Post-solver owner-frame source (never use the legacy fixture's action
// admission or read a hidden private actor through public object lookup).
Row* remote_quest_source(const Handle& h,const Lease& lease,const personal::Binding& member,const StoryScope& exact,
    const lifetime::Mark& role,bool pending){
    namespace nh=managed_supply::npc_handoff;namespace wd=managed_supply::world_drop;
    if(frame_active_||!remote_pending_mode_||thread_!=std::this_thread::get_id()||!role.alive()||
       !gate_ready()||!remote_writer_.alive()||Device.Paused()||g_bRendering||Device.dwPrecacheFrame||staging_||
       !prepared_clients_exact()||managed_sleep::busy()||managed_clock_change::checkpoint_blocked()||
       party_rollback::actions_blocked()||pending_inventory::managed_checkpoint_faulted()||
       !remote_receipt_current(h,lease,member,exact)||!acknowledged_motion(h,lease,member,exact))return nullptr;
    auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->story||
       !guest_story::same_owner_scope(r->managed->exact,exact)||!r->managed->role_life.mark().same(role)||
       !r->participant||!r->managed->ruck||r->participant->ruck_!=r->managed->ruck.get()||
       !r->managed->started||!r->managed->held||r->managed->closing||r->managed->wound_capture_fault||r->managed->medkit_fault||
       r->managed->medkit.active()||r->managed->medkit_request||r->managed->independent_ground||r->managed->drop_pending||
       r->managed->projectiles.pending()||r->managed->melee.pending()||r->managed->zones.pending()||
       r->managed->controller.zone_pull_pending()||r->participant->wound_medicine_.active()||!r->participant->checkpoint_resources_clear()||
       !complete_supply_scene(*r))return nullptr;
    auto& active=*r->managed->remote_active;
    if(bool(active.quest_handoff)!=pending)return nullptr;
    for(const auto& row:rows_)if(row&&row->managed&&row->managed->remote_active){
        const auto& other=*row->managed->remote_active;
        if(other.inventory_medkit||other.inventory_pickup||other.inventory_receipt||(&*row!=r&&other.quest_handoff))return nullptr;
    }
    if(pending){
        const auto& q=*active.quest_handoff;
        // A retained actual handoff alone may continue through its two
        // journals. Never use global blocked state as permission to begin
        // another item movement or reinterpret a public object as paid.
        if(!typed_stock_quest::native::npc_handoff_active()||!nh::matches(q.ticket,q.promotion.key)||
           !r->managed->ruck->pickup_bag().same(q.ticket.bag)||managed_supply::world_pickup::journal().blocked()||
           managed_supply::reload::journal().blocked())return nullptr;
        const auto phase=nh::journal().phase(q.ticket,nh::Clock::now());
        if(phase==nh::Journal::Phase::fault||phase==nh::Journal::Phase::idle||
           (phase==nh::Journal::Phase::promoting?!wd::journal().owns_awaiting(q.promotion.key):wd::journal().blocked()))return nullptr;
    }else if(pending_inventory::managed_world_drop_blocked()||!party_rollback::native_custody_clear())return nullptr;
    const auto writer=party_rollback::host_writer_scope();const auto authority=native::companion_authority();
    const auto load=managed_scripted_emission::native_load_serial();u64 step{};
    return active.custody.owns(role)&&active.world.valid()&&observer_action::same(active.durable.member.key,member)&&
        writer.valid()&&writer.epoch==active.world.epoch&&writer.actor==active.world.actor&&
        writer.level==active.durable.checkpoint.level&&writer.world==active.world.world&&authority.open()&&
        authority.endpoint==&endpoint_&&authority.session==scope_.session&&authority.world==scope_.world&&
        private_route_native::scene_serial(&Level())==active.world.scene_birth&&load==active.world.stock_load&&
        (!remote_fault_load_||load>remote_fault_load_)&&r->managed->solved&&r->participant->body_native_exact(step)&&
        r->managed->solved->step==step&&r->managed->applied_step==step&&
        (!r->managed->wound_known||r->participant->wound_clock_current(step))?r:nullptr;
}
std::optional<personal::State> remote_quest_capture(Row& r){
    if(!r.managed||!r.managed->remote_active||!r.managed->ruck||!complete_supply_scene(r))return {};
    const auto actual=r.managed->ruck->capture([&](const auto& e){return exact_supply(r,e);});
    auto& active=*r.managed->remote_active;
    if(!actual||!pending_inventory::managed_state(*actual))return {}; // only passive ordinary reviewed supplies, no worn profile downgrade
    const auto snapshot=active.custody.snapshot_live(active.durable,r.managed->role_life.mark(),*actual);
    const auto* selected=snapshot?pending_inventory::select_member(snapshot->members,r.member):nullptr;
    return selected&&selected->state==*actual?actual:std::nullopt;
}
bool remote_quest_delivered(Row& r)const noexcept{
    namespace nh=managed_supply::npc_handoff;namespace wd=managed_supply::world_drop;
    if(!r.managed||!r.managed->remote_active||!r.managed->remote_active->quest_handoff||!r.managed->ruck||
       !typed_stock_quest::native::npc_handoff_active())return false;
    const auto& q=*r.managed->remote_active->quest_handoff;
    return nh::matches(q.ticket,q.promotion.key)&&r.managed->ruck->pickup_bag().same(q.ticket.bag)&&
        nh::journal().phase(q.ticket,nh::Clock::now())==nh::Journal::Phase::delivered&&
        !wd::journal().blocked()&&!managed_supply::world_pickup::journal().blocked()&&!managed_supply::reload::journal().blocked();
}
std::optional<managed_supply::debit::Plan> remote_quest_debit(const Handle& h,const Lease& lease,const personal::Binding& member,const StoryScope& exact,
    const lifetime::Mark& role,const personal::State& expected,personal::Kind kind,u16 count){
    namespace wd=managed_supply::world_drop;namespace d=managed_supply::debit;
    if(count!=1||!wd::reviewed_handoff(kind)||!typed_stock_quest::unique_handoff_supply(expected,kind))return {};
    auto* r=remote_quest_source(h,lease,member,exact,role,false);if(!r)return {};
    const auto actual=remote_quest_capture(*r);if(!actual||!(*actual==expected))return {};
    auto& stock=*r->managed->ruck;
    const auto plan=stock.debit_plan(expected,kind,count,[&](const auto& e){return exact_supply(*r,e);},
        [&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);});
    return plan&&d::valid(*plan)&&stock.pickup_bag().same(plan->owner)?plan:std::nullopt;
}
QuestHandoffOutcome remote_quest_begin(const Handle& h,const Lease& lease,const personal::Binding& member,const StoryScope& exact,
    const lifetime::Mark& role,CGameObject& npc,const managed_supply::debit::Plan& plan){
    namespace wd=managed_supply::world_drop;namespace nh=managed_supply::npc_handoff;namespace d=managed_supply::debit;
    if(!typed_stock_quest::native::npc_handoff_active()||!d::valid(plan)||!wd::reviewed_handoff(plan.kind)||plan.count!=1)return {};
    const auto* scene=g_pGameLevel;const auto npc_id=npc.ID();const auto* npc_object=static_cast<IGameObject*>(&npc);
    if(!scene||npc_id==UINT16_MAX||Level().Objects.net_Find(npc_id)!=npc_object)return {};
    try{
        const auto fresh=remote_quest_debit(h,lease,member,exact,role,plan.before,plan.kind,plan.count);
        auto* r=remote_quest_source(h,lease,member,exact,role,false);
        if(!fresh||!d::same(*fresh,plan)||!r||g_pGameLevel!=scene||Level().Objects.net_Find(npc_id)!=npc_object)return {};
        const auto site=managed_drop_site(*r);if(!site)return {};
        auto& stock=*r->managed->ruck;
        const auto current=[&](const auto& e){return exact_supply(*r,e);};
        const auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(*r,e,t,b);};
        const auto original=stock.debit_plan(plan.before,plan.kind,plan.count,current,owned);
        if(!original||!d::same(*original,plan)||!stock.pickup_bag().same(plan.owner))return {};
        const auto receiver=ground_native::npc_receiver(npc,*r->participant->actor_,plan.kind,true);if(!receiver)return {};
        // This is the original exact physical object, same reserved CSE ID,
        // native ALife registration and stock switch, not deletion/credit.
        auto promoted=stock.drop_first(plan.before,plan.kind,current,owned,
            [&](auto& e,const auto& t,const auto& b,const auto& bag,u32 flags){return promote_drop(*r,*site,e,t,b,bag,flags);});
        if(!promoted)return pending_inventory::managed_world_drop_blocked()?remote_quest_fault(h,role):QuestHandoffOutcome{};
        const auto& key=promoted->key;const auto& unit=plan.units.front();
        if(key.kind!=plan.kind||key.entity!=unit.entity||key.id!=unit.native||!key.birth.same(unit.birth)||
           !key.bag.same(plan.owner)||!(promoted->after==plan.after)||!wd::journal().owns_awaiting(key))return remote_quest_fault(h,role);
        const auto ticket=nh::journal().begin({*receiver,key.entity,key.id,key.birth,key.bag,key.kind},nh::Clock::now());
        if(!ticket||!nh::journal().blocked())return remote_quest_fault(h,role);
        r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role))return remote_quest_fault(h,role);
        r->managed->remote_active->quest_handoff.emplace(QuestHandoff{std::move(*promoted),*ticket});
        const auto state=remote_quest_capture(*r);
        if(state&&!(*state==plan.after))return remote_quest_fault(h,role);
        return {wd::Status::pending};
    }catch(...){return pending_inventory::managed_world_drop_blocked()?remote_quest_fault(h,role):QuestHandoffOutcome{};}
}
QuestHandoffOutcome remote_quest_poll(const Handle& h,const Lease& lease,const personal::Binding& member,const StoryScope& exact,
    const lifetime::Mark& role,CGameObject& npc,std::optional<std::uint32_t> rewarded_wallet={}){
    namespace wd=managed_supply::world_drop;namespace nh=managed_supply::npc_handoff;
    if(!typed_stock_quest::native::npc_handoff_active())return {};
    try{
        auto* r=find(h);if(!r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role)||
           !r->managed->remote_active->quest_handoff)return remote_quest_fault(h,role);
        const auto& initial=*r->managed->remote_active->quest_handoff;
        const auto ticket=initial.ticket;const auto key=initial.promotion.key;const auto receipt=nh::receipt(ticket,key);
        auto expected=initial.promotion.after;
        if(rewarded_wallet){
            if(!expected.money||*rewarded_wallet<=*expected.money||nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::delivered)
                return remote_quest_fault(h,role);
            expected.money=rewarded_wallet;
        }
        if(nh::journal().phase(ticket,nh::Clock::now())==nh::Journal::Phase::fault||!g_pGameLevel||g_pGameLevel!=ticket.receiver.scene||
           &npc!=ticket.receiver.object||Level().Objects.net_Find(ticket.receiver.id)!=ticket.receiver.parent)return remote_quest_fault(h,role);
        r=remote_quest_source(h,lease,member,exact,role,true);if(!r)return {wd::Status::pending}; // ACK gap, keep exact receipt only
        const auto current=remote_quest_capture(*r);if(!current)return {wd::Status::pending};
        if(!typed_stock_quest::same_visit_assets(expected,*current))return remote_quest_fault(h,role);
        const auto result=ground_native::poll_npc_handoff(ticket,key,npc,*r->participant->actor_);
        if(result==wd::Status::pending)return {result};
        if(result!=wd::Status::applied||nh::journal().phase(ticket,nh::Clock::now())!=nh::Journal::Phase::delivered)return remote_quest_fault(h,role);
        // Real actual NPC native/ALife and child ownership after stock Take.
        // Reborrow the exact row after the engine event, never use stale pointers.
        r=remote_quest_source(h,lease,member,exact,role,true);if(!r)return {wd::Status::pending};
        if(!r->managed->remote_active->quest_handoff||!nh::same(r->managed->remote_active->quest_handoff->ticket,ticket))return remote_quest_fault(h,role);
        unsigned owners=0;for(const auto& row:server_.entities){const auto* entity=row.second;if(!entity)return remote_quest_fault(h,role);
            const auto copies=std::count(entity->children.begin(),entity->children.end(),ticket.id);
            if(copies){if(copies!=1||static_cast<const CSE_Abstract*>(entity)!=ticket.receiver.entity)return remote_quest_fault(h,role);++owners;}}
        const auto after=remote_quest_capture(*r);
        if(owners!=1||!after||!typed_stock_quest::same_visit_assets(expected,*after))return remote_quest_fault(h,role);
        return {wd::Status::applied,receipt};
    }catch(...){return remote_quest_fault(h,role);}
}
bool remote_quest_finish(const Handle& h,const Lease& lease,const personal::Binding& member,const StoryScope& exact,
    const lifetime::Mark& role,CGameObject& npc,const QuestHandoffReceipt& receipt,bool committed,std::optional<std::uint32_t> rewarded_wallet){
    namespace wd=managed_supply::world_drop;namespace nh=managed_supply::npc_handoff;
    if(!committed){(void)remote_quest_fault(h,role);return false;}
    const auto confirmed=remote_quest_poll(h,lease,member,exact,role,npc,rewarded_wallet);
    auto* r=find(h);
    if(confirmed.status!=wd::Status::applied||!confirmed.receipt||!nh::same(*confirmed.receipt,receipt)||
       !r||!r->managed||!r->managed->remote_active||!r->managed->role_life.mark().same(role)||!r->managed->remote_active->quest_handoff||
       !nh::journal().committed(r->managed->remote_active->quest_handoff->ticket,receipt,nh::Clock::now())){
        (void)remote_quest_fault(h,role);return false;
    }
    r->managed->remote_active->quest_handoff.reset();return true;
}
#endif

// Included only inside the matched host Registry. Ordinary private supplies
// receive real server IDs but are never sent through the stock spawn route.
bool exact_supply(const Row& r,const CSE_ALifeItem& e)const{
    return gate_&&server_.ID_to_entity(e.ID)==&e&&gate_->exclude_connect(&server_,e.ID,static_cast<const CSE_Abstract*>(&e))&&
        r.actor&&r.actor->ID==r.id&&server_.ID_to_entity(r.id)==r.actor.get()&&r.client_lifetime.alive()&&r.client&&
        r.client==r.actor->owner&&server_.ID_to_client(r.client_id)==r.client;
}
bool complete_supply_scene(const Row& r)const{
    if(!g_pGameLevel||&Level()!=scope_.scene||Level().Server!=&server_||!r.actor||!r.participant||!r.participant->actor_||
       !managed_supply::complete_server_children(server_.entities,r.id,r.actor->children))return false;
    // Our real local supply objects are deliberately invisible to stock Level
    // update/render containers. A foreign attached object or duplicated Level
    // ID would make a purported private bag/save incomplete.
    auto& list=Level().Objects;
    const auto n=list.o_count();if(n>UINT16_MAX)return false;
    std::array<u16,personal::capacity> ids{};
    auto end=std::copy(r.actor->children.begin(),r.actor->children.end(),ids.begin());std::sort(ids.begin(),end);
    for(const auto id:r.actor->children)if(list.net_Find(id))return false;
    for(u32 i=0;i<n;++i){const auto* object=list.o_get_by_iterator(i);
        if(!object||object->H_Parent()==r.participant->actor_||std::binary_search(ids.begin(),end,object->ID()))return false;}
    return true;
}
bool assign_supply(Row& r,CSE_ALifeItem& e,const lifetime::Mark& life,std::optional<Gate::ChildTicket>& slot){
    if(!gate_ready()||!r.row_ticket||slot||e.ID!=UINT16_MAX||!r.client_lifetime.alive()||!life.alive()||!g_pGameLevel)return false;
    auto id=server_.PerformIDgen(UINT16_MAX);
    if(!id||id==UINT16_MAX||server_.ID_to_entity(id))return false;
    auto unwind=[&]{server_.FreeID(id,Device.TimerAsync());if(slot&&!gate_->untrack_child(lifecycle_life_.mark(),*slot))std::terminate();slot.reset();};
    // Neither a peer ID nor an ALife ID is accepted as an item selector.
    if(Level().Objects.net_Find(id)||!g_ai_space||!g_ai_space->get_alife()||ai().alife().objects().object(id,true)){unwind();return false;}
    slot=gate_->track_child(lifecycle_life_.mark(),*r.row_ticket,id,static_cast<CSE_Abstract*>(&e),life);
    if(!slot){unwind();return false;}
    try{if(!server_.entities.emplace(id,&e).second){unwind();return false;}}catch(...){unwind();return false;}
    e.ID=id;return true;
}
bool owned_supply(Row& r,const CSE_ALifeItem& e,const Gate::ChildTicket& ticket,const lifetime::Mark& birth){
    return gate_ready()&&r.row_ticket&&exact_supply(r,e)&&gate_->owns_child(lifecycle_life_.mark(),
        {*r.row_ticket,r.id,static_cast<CSE_Abstract*>(r.actor.get()),static_cast<IClient*>(r.client)},
        ticket,e.ID,static_cast<const CSE_Abstract*>(&e),birth);
}
bool remove_supply(Row& r,CSE_ALifeItem& e,const Gate::ChildTicket& slot){
    if(!exact_supply(r,e)||e.owner||e.ID_Parent!=UINT16_MAX)return false;
    auto id=e.ID;server_.entities.erase(id);server_.FreeID(id,Device.TimerAsync());e.ID=UINT16_MAX;
    return gate_->untrack_child(lifecycle_life_.mark(),slot);
}
#include "managed_world_drop_registry.inc"
bool install_ruck(Row& initial){
    if(!pending_inventory::managed_requested())return true;
    if(!initial.participant||!initial.managed||initial.managed->ruck||initial.participant->ruck_||!initial.row_ticket)return false;
    const auto h=handle(initial);const auto lease=initial.lease;const auto member=initial.member;
    const auto owner=initial.managed->role_life.mark();
    // Only an explicit fresh first-armed enrollment may ask for this
    // preflight. Construct the exact actual stock bag without linking any
    // object or registering any server ID; no persisted kit is minted until
    // all local resources, real CSEs and native capacity have been proved.
    const auto preflight=[this,h,owner]{
        auto* row=find(h);
        if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!row->row_ticket||!row->participant||
           !row->participant->actor_||!row->actor||!row->client||row->managed->ruck||row->participant->ruck_||!gate_ready())return false;
        auto& p=*row->participant;
        managed_supply::StockRuck trial(*p.actor_,*row->actor,*row->client,p.managed_balance());
        return trial.prepare(personal::managed_armed_starter()); // no link
    };
    const auto source=pending_inventory::acquire_managed(lease,member,owner,preflight);
    if(!source||!pending_inventory::managed_checkpoint_state(*source))return false;
    struct Cancel {lifetime::Mark m;bool done{};~Cancel(){if(!done)pending_inventory::abandon_managed(m);}} cancel{owner};
    // Current source checks may consult owner hooks. Refetch the row before
    // touching any previously borrowed actor or CSE.
    auto* found=find(h);
    if(!found||!found->managed||!found->managed->role_life.mark().same(owner)||!found->participant||!found->row_ticket||!gate_ready())return false;
    auto& r=*found;auto& p=*r.participant;
    r.managed->wound_seed=*source;
    r.managed->wound_fresh=pending_inventory::managed_first_pending(owner);
    // Actual native condition is loaded only during body activation. Compare
    // inventory/HP now; never claim an un-restored wound field matches.
    auto inventory_source=*source;if(source->native_worn)inventory_source.hand=0; // original skin first, then exact PM on replacement rig
    inventory_source.outfit=0;inventory_source.native_worn.reset();inventory_source.wounds.reset();inventory_source.metabolism.reset();inventory_source.psy_health_bits.reset();inventory_source.survival.reset();inventory_source.belt=0;inventory_source.medusa_clock.reset();
    auto bag=std::make_unique<managed_supply::StockRuck>(*p.actor_,*r.actor,*r.client,p.managed_balance());
    auto put=[&](auto& e,const auto& birth,auto& ticket){return assign_supply(r,e,birth,ticket);};
    auto remove=[&](auto& e,const auto& ticket){return remove_supply(r,e,ticket);};
    auto exact=[&](const auto& e){return exact_supply(r,e);};
    if(!bag->prepare(inventory_source)||!bag->link(put,remove,exact))return false;
    r.managed->ruck=std::move(bag);p.ruck_=r.managed->ruck.get();
    // Only the independently allocated protected pair, before any body is
    // activated. Never restore an unrelated story actor's health or save.
    const auto hp=source->health*.001f;
    p.actor_->SetfHealth(hp);r.actor->set_health(hp);
    const auto actual=complete_supply_scene(r)?r.managed->ruck->capture(exact):std::nullopt;
    if(!actual||!(*actual==inventory_source))return false; // exact inventory inverse on failed pre-admission
    const auto scope=r.managed->exact;
    if(!pending_inventory::bind_managed_view(owner,scope,[this,h,lease,member,scope,owner](const guest_story::Scope* expected)->std::optional<personal::State>{
        // Check the current host role twice because its trusted witness can
        // synchronously detach us. A freeze-only snapshot does not need an
        // action grant; predicate reads require the exact actual acknowledged
        // motion/body scope, not a general write permission.
        auto read=[&]()->std::optional<personal::State>{
            if(!owner.alive()||!managed_body_current(h,lease,member,scope))return {};
            if(expected){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
                if(!guest_story::same_owner_scope(scope,*expected))return {};
                auto* row=find(h);if(!row||!row->managed||!row->managed->story)return {};
                const auto proof=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,member));
                if(!proof||!guest_story::same_owner_scope(*proof,*expected)||!acknowledged_motion(h,lease,member,*proof))return {};
#else
                return {}; // no actual acknowledged motion in a body-only development kit
#endif
            }
            auto* row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!row->managed->ruck||!complete_supply_scene(*row))return {};
            const auto state=row->managed->ruck->capture([&](const auto& e){return exact_supply(*row,e);});
            if(expected&&state&&!pending_inventory::managed_state(*state))return {}; // native freeze capture is separate from action predicates
            return state;
        };
        auto first=read();if(!first)return {};auto second=read();return second&&*first==*second?second:std::nullopt;
    }))return false;
    if(!pending_inventory::bind_managed_bag(owner,r.managed->ruck->pickup_bag()))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Debit additionally needs the admitted *dialogue contact* source, not a
    // motion-only token or generic old observer action. Reacquire after every
    // potentially revoking witness. The typed quest gate supplies the actual
    // original action/NPC/one-shot commit proof and the native effect window.
    const auto debit_owner=[this,h,lease,member,scope,owner](const guest_story::Scope& expected)->Row*{
        if(!owner.alive()||!guest_story::same_owner_scope(scope,expected)||!managed_body_current(h,lease,member,scope))return nullptr;
        auto* row=find(h);if(!row||!row->managed||!row->managed->story)return nullptr;
        const auto verified=guest_story::native::verified_managed_dialogue_contact(*row->managed->story,controller_witness(h,lease,member));
        if(!verified||!guest_story::same_owner_scope(verified->scope,expected)||!acknowledged_motion(h,lease,member,verified->scope))return nullptr;
        row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!row->managed->ruck||
            !row->participant||row->participant->actor_!=verified->actor||row->actor.get()!=verified->entity||row->client!=verified->client||
            !complete_supply_scene(*row))return nullptr;
        return row;
    };
    const auto drop_owner=[this,h,lease,member,scope,owner](const guest_story::Scope& exact)->Row*{
        if(!owner.alive()||!guest_story::same_owner_scope(scope,exact)||!managed_body_current(h,lease,member,scope))return nullptr;
        auto* row=find(h);if(!row||!row->managed||!row->managed->story)return nullptr;
        const auto verified=guest_story::native::verified_managed_motion_scope(*row->managed->story,controller_witness(h,lease,member));
        if(!verified||!guest_story::same_owner_scope(*verified,exact)||!acknowledged_motion(h,lease,member,*verified))return nullptr;
        row=find(h);return row&&row->managed&&row->managed->role_life.mark().same(owner)&&row->managed->ruck&&
            complete_supply_scene(*row)?row:nullptr;
    };
    // Internal native owner-frame refill only. No current network action
    // subscribes to this provider and no slot/active weapon is fabricated.
    if(!pending_inventory::bind_managed_hand(owner,
        [this,drop_owner,h,owner](const guest_story::Scope& exact,const personal::State& state,bool equip)->pending_inventory::HandOutcome{
            namespace rl=managed_supply::reload;namespace ph=managed_supply::hand;
            if(!managed_action_context()||!rl::journal().owns(owner))return {};
            auto* row=drop_owner(exact);if(!row||!managed_action_context()||!rl::journal().owns(owner))return {};
            auto& bag=*row->managed->ruck;
            auto result=bag.set_carried_pm_hand(state,equip,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);});
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!rl::journal().owns(owner)||!complete_supply_scene(*row))return {ph::Status::recovery,{}};
            return result;
        }))return false;
    if(!pending_inventory::bind_managed_echo_active(owner,
        [this,drop_owner,h,owner](const guest_story::Scope& exact,const personal::State& state,bool equip)->pending_inventory::HandOutcome{
            namespace rl=managed_supply::reload;namespace ph=managed_supply::hand;
            if(!managed_action_context()||!rl::journal().owns(owner))return {};
            auto* row=drop_owner(exact);if(!row||!managed_action_context()||!rl::journal().owns(owner))return {};
            const auto result=row->managed->ruck->set_carried_echo_active(state,equip,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);});
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!rl::journal().owns(owner)||!complete_supply_scene(*row))return {ph::Status::recovery,{}};
            return result;
        },
        [this,drop_owner](const guest_story::Scope& exact,const personal::State& state,bool equip){
            if(!managed_action_context())return false;
            auto* row=drop_owner(exact);if(!row||!managed_action_context())return false;
            return row->managed->ruck->can_change_echo(state,equip,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);});
        }))return false;
    if(!pending_inventory::bind_managed_reload(owner,
        [this,drop_owner,h,owner](const guest_story::Scope& exact,const personal::State& state)->pending_inventory::ReloadOutcome{
            namespace rl=managed_supply::reload;
            if(!managed_action_context()||!rl::journal().owns(owner))return {};
            auto* row=drop_owner(exact);if(!row||!managed_action_context()||!rl::journal().owns(owner))return {};
            auto& bag=*row->managed->ruck;
            auto result=bag.reload_carried_pm(state,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);},
                [&](auto& e,const auto& t){return remove_supply(*row,e,t);});
            row=find(h);if(!row||!row->managed||!row->managed->role_life.mark().same(owner)||!rl::journal().owns(owner)||!complete_supply_scene(*row))return {rl::Status::recovery,{}};
            return result;
        }))return false;
    if(!pending_inventory::bind_managed_world_drop(owner,
        [this,drop_owner](const guest_story::Scope& exact,const personal::State& state,personal::Kind kind)->std::optional<pending_inventory::WorldPromotion>{
            if(!managed_supply::world_drop::promotion_supported(kind))return {};
            auto* row=drop_owner(exact);if(!row)return {};
            const auto site=managed_drop_site(*row);if(!site)return {};
            return row->managed->ruck->drop_first(state,kind,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& m){return owned_supply(*row,e,t,m);},
                [&](auto& e,const auto& t,const auto& b,const auto& bag,u32 flags){return promote_drop(*row,*site,e,t,b,bag,flags);});
        },
        [drop_owner](const guest_story::Scope& exact,const managed_supply::world_drop::Key& key){
            using S=managed_supply::world_drop::Status;
            if(!managed_supply::world_drop::promotion_supported(key.kind))return S::recovery;
            if(!drop_owner(exact))return S::pending; // a fresh current ACK may arrive next owner frame
            if(!g_ai_space||!g_ai_space->get_alife()||!g_pGameLevel)return S::recovery;
            const auto& registry=ai().alife().objects();if(&registry!=key.registry)return S::recovery;
            const auto* e=dynamic_cast<const CSE_ALifeItem*>(registry.object(key.id,true));
            if(!e||static_cast<const CSE_Abstract*>(e)!=key.entity||e->ID!=key.id||e->ID_Parent!=UINT16_MAX||!e->m_bALifeControl||
               !e->can_save())return S::recovery;
            if(!e->m_bOnline)return e->owner?S::recovery:S::pending;
            if(key.kind==personal::Kind::jacket)return ground_native::confirm_promoted_jacket(key.id,key.registry,key.entity,key.birth,key.origin)?S::applied:S::pending;
            if(key.kind==personal::Kind::echo)return ground_native::confirm_promoted_echo(key.id,key.registry,key.entity,key.birth,key.origin)?S::applied:S::pending;
            return ground_native::confirm_promoted(key.id,key.registry,key.entity,key.birth,key.origin,key.kind)?S::applied:S::pending;
        }))return false;
    if(!pending_inventory::bind_managed_world_pickup(owner,
        [this,drop_owner](const guest_story::Scope& exact,const personal::State& state,personal::Kind kind,bool box)->std::optional<pending_inventory::PickupKey>{
            if(!managed_supply::world_pickup::supported(kind)||(box&&(kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa)))return {};
            auto* row=drop_owner(exact);if(!row||!managed_pickup_origin(*row))return {};
            auto& bag=*row->managed->ruck;
            if(!bag.can_pickup(state,[&](const auto& e){return exact_supply(*row,e);},kind))return {};
            return box?ground_native::begin_box_pickup(*row->participant->actor_,bag.pickup_bag(),kind):ground_native::begin_pickup(*row->participant->actor_,bag.pickup_bag(),kind);
        },
        [this,drop_owner](const guest_story::Scope& exact,const pending_inventory::PickupKey& key,const personal::State& before){
            using S=managed_supply::world_drop::Status;
            auto* row=drop_owner(exact);if(!row)return S::pending;
            if(!row->managed->ruck->pickup_bag().same(key.bag))return S::recovery;
            const auto result=ground_native::poll_pickup(key);if(result!=S::applied)return result;
            auto& bag=*row->managed->ruck;
            return bag.grant_removed_supply(key,before,[&](const auto& e){return exact_supply(*row,e);},
                [&](auto& e,const auto& birth,auto& ticket){return assign_supply(*row,e,birth,ticket);},
                [&](auto& e,const auto& ticket){return remove_supply(*row,e,ticket);})&&complete_supply_scene(*row)?S::applied:S::recovery;
        }))return false;
    if(!pending_inventory::bind_managed_npc_handoff(owner,
        [this,debit_owner](const guest_story::Scope& exact,CGameObject& npc,const pending_inventory::DebitPlan& plan)->std::optional<pending_inventory::NpcHandoffPending>{
            namespace nh=managed_supply::npc_handoff;
            if(!typed_stock_quest::native::npc_handoff_active()||!managed_supply::debit::valid(plan)||!managed_supply::world_drop::reviewed_handoff(plan.kind)||plan.count!=1)return {};
            const auto* scene=g_pGameLevel;const auto npc_id=npc.ID();const auto* npc_object=static_cast<IGameObject*>(&npc);
            if(!scene||npc_id==UINT16_MAX||Level().Objects.net_Find(npc_id)!=npc_object)return {};
            auto* row=debit_owner(exact);if(!row||g_pGameLevel!=scene||Level().Objects.net_Find(npc_id)!=npc_object)return {};
            const auto site=managed_drop_site(*row);if(!site)return {};
            auto& bag=*row->managed->ruck;
            auto current=[&](const auto& e){return exact_supply(*row,e);};
            auto owned=[&](const auto& e,const auto& t,const auto& b){return owned_supply(*row,e,t,b);};
            const auto fresh=bag.debit_plan(plan.before,plan.kind,plan.count,current,owned);
            if(!fresh||!managed_supply::debit::same(plan,*fresh))return {};
            // Original reviewed a:object(section) must be unambiguous in this actual
            // carried inventory; a stack of multiple matching objects is not
            // a reviewed original item selection.
            unsigned count=0;for(const auto& item:plan.before.items)if(item.kind==plan.kind)count+=item.count;
            if(count!=1)return {};
            const auto receiver=ground_native::npc_receiver(npc,*row->participant->actor_,plan.kind,true);if(!receiver)return {};
            auto promoted=bag.drop_first(plan.before,plan.kind,current,owned,
                [&](auto& e,const auto& t,const auto& b,const auto& owner_bag,u32 flags){return promote_drop(*row,*site,e,t,b,owner_bag,flags);});
            if(!promoted)return {};
            const auto& unit=plan.units.front();const auto& key=promoted->key;
            if(key.kind!=plan.kind||key.entity!=unit.entity||key.id!=unit.native||!key.birth.same(unit.birth)||!key.bag.same(plan.owner)||!(promoted->after==plan.after))return {};
            const auto ticket=nh::journal().begin({*receiver,key.entity,key.id,key.birth,key.bag,key.kind},nh::Clock::now());
            // WD remains blocked if this second exact receipt cannot be formed.
            if(!ticket)return {};
            return pending_inventory::NpcHandoffPending{std::move(*promoted),*ticket};
        },
        [this,drop_owner](const guest_story::Scope& exact,CGameObject& npc,const managed_supply::npc_handoff::Ticket& ticket,const managed_supply::world_drop::Key& key){
            using S=managed_supply::world_drop::Status;
            if(!typed_stock_quest::native::npc_handoff_active())return S::denied;
            auto* row=drop_owner(exact);if(!row)return S::pending;
            if(!row->managed->ruck->pickup_bag().same(ticket.bag))return S::recovery;
            const auto result=ground_native::poll_npc_handoff(ticket,key,npc,*row->participant->actor_);
            if(result!=S::applied)return result;
            unsigned owners=0;for(const auto& entry:server_.entities){const auto* entity=entry.second;if(!entity)return S::recovery;
                const auto n=std::count(entity->children.begin(),entity->children.end(),ticket.id);
                if(n){if(n!=1||static_cast<const CSE_Abstract*>(entity)!=ticket.receiver.entity)return S::recovery;++owners;}}
            return owners==1&&complete_supply_scene(*row)?S::applied:S::recovery;
        }))return false;
    if(!pending_inventory::bind_managed_debit(owner,
        [this,debit_owner](const guest_story::Scope& expected,const personal::State& state,personal::Kind kind,u16 count)
            ->std::optional<pending_inventory::DebitPlan>{
            auto* row=debit_owner(expected);if(!row)return {};
            return row->managed->ruck->debit_plan(state,kind,count,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& m){return owned_supply(*row,e,t,m);});
        },
        [this,debit_owner](const guest_story::Scope& expected,const pending_inventory::DebitPlan& plan){
            if(!typed_stock_quest::native::transaction_active())return false;
            auto* row=debit_owner(expected);if(!row)return false;
            return row->managed->ruck->commit_debit(plan,
                [&](const auto& e){return exact_supply(*row,e);},
                [&](const auto& e,const auto& t,const auto& m){return owned_supply(*row,e,t,m);},
                [&](auto& e,const auto& t){return remove_supply(*row,e,t);})&&complete_supply_scene(*row);
        }))return false;
#endif
    // All native custody hooks are installed now. Re-read the exact actual
    // stock bag before consuming the single first-enrollment recovery proof.
    const auto stocked=complete_supply_scene(r)?r.managed->ruck->capture(exact):std::nullopt;
    if(!stocked||!(*stocked==inventory_source)||!pending_inventory::confirm_managed_first(owner,*stocked))return false;
    cancel.done=true;return true;
}
// Shared writer/route preflight. Existing life sampling already owns the
// exact native row and solved step. For a real private bag read it ONCE,
// including the bound wound/metabolism/psyche/survival providers, and prove
// Handoff against its immutable group before any stock writer retires it.
bool checkpoint_managed_ruck(const Handle& h,const Lease& lease,const personal::Binding& binding,u64 step){
    auto* r=find(h);if(!r||!r->managed||!r->participant||!r->actor)return false;
    if(!r->managed->ruck)return !pending_inventory::managed_requested()&&!r->participant->ruck_&&checkpoint_wounds(*r,step); // explicit movement-only path
    const auto owner=r->managed->role_life.mark();const auto* bag=r->managed->ruck.get();
    const auto current=[&]()->Row*{
        auto* row=find(h);
        if(!row||!row->lease.same_lifetime(lease)||!observer_action::same(row->member,binding)||!row->managed||!row->participant||
           !row->managed->role_life.mark().same(owner)||!owner.alive()||row->managed->ruck.get()!=bag||row->participant->ruck_!=bag||
           !row->participant->checkpoint_resources_clear())return nullptr;
        return row;
    };
    r=current();if(!r||!complete_supply_scene(*r))return false;
    auto state=bag->capture([&](const auto& e){const auto* row=current();return row&&exact_supply(*row,e);});
    r=current();if(!r||!state||!complete_supply_scene(*r)||!pending_inventory::managed_checkpoint_state(*state))return false;
    if(!pending_inventory::checkpoint_managed(lease,binding,owner,*state))return false;
    // The local disk/group check does not invoke a native bag or effect
    // callback. Reborrow its actual role and already consumed clock/HP;
    // no second native condition or stock can_save witness is needed.
    r=current();return r&&checkpoint_clock_clear(*r,step)&&r->actor&&
        guest_motion::living_health(r->participant->actor_->GetfHealth())==state->health&&
        guest_motion::living_health(r->actor->get_health())==state->health;
}
bool retire_ruck(Row& r){
    if(!r.managed||!r.managed->ruck)return !r.participant||!r.participant->ruck_;
    auto& bag=*r.managed->ruck;auto* p=r.participant.get();
    if(!p||p->ruck_!=&bag)return false;
    const auto owner=r.managed->role_life.mark();auto exact=[&](const auto& e){return exact_supply(r,e);};
    if(!complete_supply_scene(r)||!bag.cancel_pending(exact)||!complete_supply_scene(r)){pending_inventory::abandon_managed(owner);return false;}
    auto snapshot=bag.capture(exact);
    if(!snapshot||!pending_inventory::retire_managed(owner,*snapshot)){
        // An unrepresentable or terminal state must never replace a good
        // checkpoint. Native cleanup is still mandatory on world teardown.
        pending_inventory::abandon_managed(owner);
    }
    if(!bag.unlink([&](auto& e,const auto& ticket){return remove_supply(r,e,ticket);},exact))return false;
    p->ruck_=nullptr;r.managed->ruck.reset();return true;
}

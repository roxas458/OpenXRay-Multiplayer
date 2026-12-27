// Included inside Registry only with actual host participant/resource/body
// adapters and authenticated pending feedback. Reuse the stock actor,
// controller/model and exact native child IDs from existing local code.
bool remote_stock_ready(const Handle& h,const Lease& lease,const personal::Binding& member){
    if(!remote_pending_mode_||!gate_ready()||!verify(h,lease,member))return false;
    auto* r=find(h);if(!r||r->managed||!r->remote_prepared||!r->remote_prepared->bag||!r->participant||
       !r->participant->actor_witness()||!r->participant->controller_resource_witness()||
       !r->participant->resources_intact()||r->participant->active_body_witness()||
       r->participant->ruck_!=r->remote_prepared->bag.get()||
       !observer_action::same(r->remote_prepared->plan.member,member)||!complete_supply_scene(*r))return false;
    const auto inventory=remote_prepared_ruck::inventory_only(r->remote_prepared->plan);
    const auto actual=r->remote_prepared->bag->capture([&](const auto& e){return exact_supply(*r,e);});
    return actual&&*actual==inventory&&r->participant->linked()&&enrolled_native(*r);
}
bool prepare_remote_member(const Handle& h,const Lease& lease,const personal::Binding& member,
    const checkpoint_transfer::NativeRequest& request,const remote_native_owner_startup::Source& custody){
    if(!remote_pending_mode_||!gate_ready()||!verify(h,lease,member)||!custody.current(request)||
       !request.link_lifetime().same(lease.control_lifetime())||!observer_action::same(custody.member(),member)||
       !endpoint_.checkpoint_native_pending_control_current(request,lease,remote_writer_))return false;
    const auto seed=pose_(lease);
    if(!valid_seed(seed)||!endpoint_.checkpoint_native_pending_feedback_current(request,lease,remote_writer_,seed->body,seed->pitch))return false;
    // The pinned stock HostParticipant path creates a real independent
    // detached CActor, installs actual controller resources/installed rig,
    // CFORM and AI-location readback. Never create a parallel dummy actor.
    if(!sync_participant(h)||!gate_ready()||!verify(h,lease,member))return false;
    auto* r=find(h);if(!r||r->managed||r->remote_prepared||!r->participant||!r->participant->actor_||r->participant->ruck_||
       !r->participant->actor_witness()||!r->participant->controller_resource_witness()||
       !r->participant->resources_intact()||!r->row_ticket)return false;
    auto plan=remote_prepared_ruck::plan(member,custody.custody());
    if(!plan)return false; // no unsupported/downgraded returning inventory
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(plan->returning()){
        const auto retained=remote_resume_state(custody);
        if(!retained||!pending_inventory::managed_checkpoint_state(*retained))return false;
        plan->state=*retained; // exact prior actual retired independent Handoff, never starter/reset
    }
#endif
    auto prepared=std::make_unique<RemotePrepared>(*plan);
    auto& p=*r->participant;
    auto bag=std::make_unique<managed_supply::StockRuck>(*p.actor_,*r->actor,*r->client,p.managed_balance());
    // Existing actual stock inventory constructors cover the supported
    // private ordinary gear. No Store write or script action occurs.
    if(!bag->prepare(remote_prepared_ruck::inventory_only(prepared->plan))||!gate_ready()||!verify(h,lease,member))return false;
    r=find(h);if(!r||r->managed||r->remote_prepared||r->participant.get()!=&p||!r->row_ticket||p.ruck_)return false;
    auto put=[&](auto& e,const auto& birth,auto& ticket){return assign_supply(*r,e,birth,ticket);};
    auto remove=[&](auto& e,const auto& ticket){return remove_supply(*r,e,ticket);};
    auto exact=[&](const auto& e){return exact_supply(*r,e);};
    if(!bag->link(put,remove,exact))return false;
    // Publish actual native inverse ownership before any later proof. Both
    // real CActor bag and native CSE children belong to THIS hidden row.
    prepared->bag=std::move(bag);r->remote_prepared=std::move(prepared);p.ruck_=r->remote_prepared->bag.get();
    const auto hp=r->remote_prepared->plan.state.health*.001f;
    p.actor_->SetfHealth(hp);r->actor->set_health(hp);
    if(!remote_stock_ready(h,lease,member))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    r=find(h);
    // Exact prospective stock main-actor/solver-body clearance only. Actual
    // solver registration waits for the genuine native role and durable
    // custody transaction; we do not mint a preparation mark as a role.
    if(!r||!r->participant||!r->participant->managed_admission_preflight(nullptr,0))return false;
#endif
    return remote_stock_ready(h,lease,member);
}
bool retire_remote_prepared(Row& r){
    if(!r.remote_prepared)return true;
    if(r.managed||!r.participant||!r.remote_prepared->bag||r.participant->ruck_!=r.remote_prepared->bag.get())return false;
    auto& bag=*r.remote_prepared->bag;
    auto exact=[&](const auto& e){return exact_supply(r,e);};
    // No pre-admission item, wallet or HP mutation is durable. Restore the
    // actual native child/ID/owner inverse even when the link was retired;
    // the immutable previous group remains unchanged.
    if(!complete_supply_scene(r)||!bag.cancel_pending(exact)||
       !bag.unlink([&](auto& e,const auto& ticket){return remove_supply(r,e,ticket);},exact))return false;
    r.participant->ruck_=nullptr;r.remote_prepared.reset();return true;
}

// A different native transaction domain from the immediate gear-coupled
// shot. This member is inside TargetReceiver (actual stock target friend).
static managed_projectile::MutantCommit apply_flight_condition(MutantImpact& i,const managed_projectile::MutantCondition& expected,
        const personal::Binding& member,const managed_guest_attribution::Source& source,const managed_guest_attribution::Target& target,
        managed_guest_attribution::Attempt& attribution,std::optional<DeathPlan>& terminal){
    using MC=managed_projectile::MutantCommit;
    terminal.reset();
    if(i.attempted_||source.domain!=managed_guest_attribution::SourceDomain::flight||
       !source.transaction.same(i.transaction_)||source.serial!=i.serial_||
       !source.role.same(i.target_.source.role)||!source.child.same(i.target_.source.child))return MC::denied;
    const auto plan=prepare(i);const auto now=current(i);
    if(!plan||!plan->same(expected)||!now||now->body->GetfHealth()!=expected.before_health)return MC::denied;
    const auto actual=target_stamp(i,*now);
    if(!actual||!(*actual==target))return MC::denied;
    auto death=expected.terminal()?death_preflight(*now):std::nullopt;
    if(expected.terminal()&&!death)return MC::denied;
    if(!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(source)||
       !managed_guest_attribution::ledger().enter_native_mutation(attribution,member,source,target,expected.before_health))return MC::denied;
    // Exact current paid-flight attribution reserved before the actual
    // original condition/physics/sound path; no second PM stock mutation.
    i.attempted_=true;
    const auto result=now->body->OXRMP_CommitGuestCondition(i.actual_,expected);
    if(result!=MC::applied){party_rollback::managed_attribution_fault(attribution);return MC::fault;}
    if(death){
        // The actual stock local terminal body is now present. Keep the
        // same paid flight resolving across the common canonical simulator
        // death; neither its source round nor gear journal is touched.
        if(!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(source)||
           !complete_native_death(i,*death)||
           !Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(source)){
            party_rollback::managed_attribution_fault(attribution);return MC::fault;
        }
        terminal=std::move(death);return MC::applied;
    }
    now->entity->set_health(now->body->GetfHealth());
    if(!now->body->g_Alive()||now->body->GetfHealth()!=expected.after_health||
       now->body->conditions().GetPower()!=expected.after_power||now->entity->get_health()!=expected.after_health||now->entity->get_killer_id()!=UINT16_MAX){
        party_rollback::managed_attribution_fault(attribution);return MC::fault;
    }
    return MC::applied;
}

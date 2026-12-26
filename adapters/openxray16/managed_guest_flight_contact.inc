// A later genuine native impact is NOT another input, shot or ammo debit.
// The manager holds the actual already paid flight until this synchronous
// native target transaction either commits or fences recovery.
class FlightTargetReceiver final {
public:
    static bool resolve(GuestFlightContact& contact) noexcept{
        using namespace managed_guest_attribution;
        using MC=managed_projectile::MutantCommit;
        try{
            if(!contact.impact_||!contact.shot_serial_||!contact.flight_.alive()||!contact.lease_.alive())return false;
            auto& impact=*contact.impact_;const auto& t=impact.target_;const auto& source=t.source;
            if(!impact.serial_||impact.serial_<=contact.shot_serial_||!impact.transaction_.same(contact.flight_)||
               contact.lease_.session()!=source.epoch||contact.lease_.world()!=t.world)return false;
            const Source stamp{contact.lease_.body_lifetime(),source.role,source.child,impact.serial_,contact.flight_,SourceDomain::flight};
            if(!stamp.valid()||!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp))return false;
            const auto plan=TargetReceiver::prepare(impact);const auto now=TargetReceiver::current(impact);
            if(!plan||!now)return false;
            const auto actual=TargetReceiver::target_stamp(impact,*now);if(!actual)return false;
            const Target target=*actual;
            auto attribution=party_rollback::managed_attribution_begin_flight(contact.member_,contact.lease_,stamp,target,plan->before_health);
            if(!attribution)return false;
            struct Guard {Attempt& a;~Guard(){party_rollback::managed_attribution_fault(a);}} guard{*attribution};
            std::optional<TargetReceiver::DeathPlan> death;
            const auto result=TargetReceiver::apply_flight_condition(impact,*plan,contact.member_,stamp,target,*attribution,death);
            if(result==MC::denied){(void)party_rollback::managed_attribution_cancel(*attribution);return false;}
            if(result!=MC::applied)return false; // actual native fault is fenced, never retried
            if(plan->terminal()!=death.has_value())return false;
            const auto observed=TargetReceiver::current(impact,death?TargetReceiver::Phase::corpse:TargetReceiver::Phase::living);
            const float final_health=death?-1.f:plan->after_health;
            if(!observed||bool(observed->body->g_Alive())==death.has_value()||observed->body->GetfHealth()!=final_health||
               observed->body->conditions().GetPower()!=plan->after_power||observed->entity->get_health()!=final_health||
               observed->entity->get_killer_id()!=UINT16_MAX||!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp))return false;
            const auto rechecked=TargetReceiver::target_stamp(impact,*observed);
            if(!rechecked||!(*rechecked==target)||!ledger().matches(*attribution,contact.member_,stamp,target,plan->before_health))return false;
            const auto witnessed=death?TargetReceiver::death_receipt(impact,*death,{stamp,target}):std::nullopt;
            if(death&&!witnessed)return false;
            // Last durable target commit while this exact already-paid
            // manager flight is still resolving. No new round or gear debit.
            return party_rollback::managed_attribution_commit_flight(*attribution,stamp,target,
                observed->body->GetfHealth(),observed->body->g_Alive(),witnessed?&*witnessed:nullptr).has_value();
        }catch(...){return false;}
    }
};

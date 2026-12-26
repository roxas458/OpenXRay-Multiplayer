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
            if(!plan||!now||plan->after_health<=0.f||now->entity->m_tSpawnID==UINT16_MAX)return false;
            const Target target{source.epoch,campaign_native::state().level,private_route_native::scene_serial(&Level()),
                managed_scripted_emission::native_load_serial(),t.incarnation,section_id(now->body->cNameSect().c_str()),t.world,t.frame,now->entity->m_tSpawnID,t.kind,t.destroy_revision};
            if(!target.valid())return false;
            auto attribution=party_rollback::managed_attribution_begin_flight(contact.member_,contact.lease_,stamp,target,plan->before_health);
            if(!attribution)return false;
            struct Guard {Attempt& a;~Guard(){party_rollback::managed_attribution_fault(a);}} guard{*attribution};
            const auto result=TargetReceiver::apply_flight_condition(impact,*plan,contact.member_,stamp,target,*attribution);
            if(result==MC::denied){(void)party_rollback::managed_attribution_cancel(*attribution);return false;}
            if(result!=MC::applied)return false; // actual native fault is fenced, never retried
            const auto observed=TargetReceiver::current(impact);
            if(!observed||!observed->body->g_Alive()||observed->body->GetfHealth()!=plan->after_health||
               observed->body->conditions().GetPower()!=plan->after_power||observed->entity->get_health()!=plan->after_health||
               !Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp))return false;
            return party_rollback::managed_attribution_commit_flight(*attribution,stamp,target,observed->body->GetfHealth()).has_value();
        }catch(...){return false;}
    }
};

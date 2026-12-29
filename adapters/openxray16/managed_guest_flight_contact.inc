// A later genuine native impact is NOT another input, shot or ammo debit.
// The manager holds the actual already paid flight until this synchronous
// native target transaction either commits or fences recovery.
class FlightTargetReceiver final {
    // Read-only actual original material impact. No HP/callback/death
    // authority: the existing TargetReceiver still independently decides
    // whether its original condition receiver is supported.
    static void note_paid_contact(const MutantImpact& impact,const GuestFlightContact& contact,
        const managed_guest_attribution::Source& stamp)noexcept{
        try{
            const auto& t=impact.target_;const auto& source=t.source;
            if(!t.valid()||t.kind!=u8(AgentKind::mutant)||!allowed_world()||
               t.world!=native::ground_generation()||t.frame!=Device.dwFrame||t.destroy_revision!=destroy_revision.load(std::memory_order_relaxed)||
               !Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp))return;
            auto* target=dynamic_cast<CBaseMonster*>(Level().Objects.net_Find(t.target));
            const auto owner=campaign_native::HostAgentSource::bind(*g_actor);
            if(!target||!owner||address(static_cast<CGameObject*>(target))!=t.target_object||
               !mutant_species::contact_ready(*target)||target->GetfHealth()!=t.health||target->story_id()!=INVALID_STORY_ID)return;
            const auto* entity=dynamic_cast<const CSE_ALifeMonsterBase*>(owner->host.ID_to_entity(t.target));
            if(!entity||address(static_cast<const CSE_Abstract*>(entity))!=t.target_entity||entity->m_tClassID!=target->GetClassId()||
               entity->m_story_id!=INVALID_STORY_ID||entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
               !entity->m_bALifeControl||!entity->m_bOnline||owner->sim.objects().object(t.target,true)!=entity||
               (mutant_species::scripted(*target)?!owner->owns_checked(*target,false,true):!owner->owns(*target,false)))return;
            const auto& scan=campaign_native::state();const auto row=scan.agents.slots.find(t.target);
            const auto birth=owner->birth(*target,false);
            if(!birth||!scan.agents.same_birth(t.target,birth)||!scan.local_scan_complete||scan.epoch!=source.epoch||
               scan.level!=native::campaign_level()||row==scan.agents.slots.end()||row->second.id!=t.incarnation||
               row->second.life!=AgentLife::alive||row->second.kind!=AgentKind::mutant||row->second.level!=scan.level||
               row->second.story!=target->story_id()||!target->cNameSect().c_str()||row->second.section!=section_id(target->cNameSect().c_str()))return;
            if(!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp))return;
            (void)managed_guest_contact_threat::record(t,contact.member_,contact.lease_,contact.flight_,stamp.serial,scan.level);
        }catch(...){}
    }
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
            note_paid_contact(impact,contact,stamp); // true stock contact, not damage or credit
            const auto plan=TargetReceiver::prepare(impact);const auto now=TargetReceiver::current(impact);
            if(!plan||!now)return false;
            const auto actual=TargetReceiver::target_stamp(impact,*now);if(!actual)return false;
            const Target target=*actual;
            auto attribution=party_rollback::managed_attribution_begin_flight(contact.member_,contact.lease_,stamp,target,plan->before_health);
            if(!attribution)return false;
            struct Guard {Attempt& a;~Guard(){party_rollback::managed_attribution_fault(a);}} guard{*attribution};
            // Stock HitSignal's own bullet-hit sound may record a null hit
            // before its direct HitMemory.add_hit; both use the same actual
            // synchronous native receipt and no guest pointer.
            const auto prior_hit=now->body->HitMemory.OXRMP_ManagedHitRevision();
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
            const auto hit_revision=observed->body->HitMemory.OXRMP_ManagedHitRevision();
            const bool exact_hit=!death&&hit_revision>prior_hit&&hit_revision-prior_hit<=2&&
                observed->body->HitMemory.get_num_hits()==1&&!observed->body->HitMemory.get_last_hit_object()&&
                observed->body->HitMemory.get_last_hit_time()==Device.dwTimeGlobal;
            const auto committed=party_rollback::managed_attribution_commit_flight(*attribution,stamp,target,
                observed->body->GetfHealth(),observed->body->g_Alive(),witnessed?&*witnessed:nullptr);
            if(committed&&exact_hit)(void)managed_guest_contact_threat::confirm_stock_hit(t,contact.member_,contact.lease_,stamp.serial,hit_revision);
            return committed.has_value();
        }catch(...){return false;}
    }
};

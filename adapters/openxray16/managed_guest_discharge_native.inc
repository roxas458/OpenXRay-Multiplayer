// Included exactly once after TargetReceiver in managed_projectile_native.hpp.
// This receiver is local to the same actual owner-frame stock projectile,
// never a packet-to-hit bridge. The canonical ordinary living boar condition
// and the independently held real PM both settle under one stable journal.
class GuestDischargeReceiver final {
    static DischargeOutcome recovery()noexcept{return {DischargeStatus::recovery,0,{}};}
    // Real native protected SBullet working-set admission, separate from a
    // later hit/target attribution. Stage the actual stock object first; pay
    // its source once, then activate the same staged flight. Misses and
    // continuing trajectories need no invented target receipt.
    template<class Current>static DischargeOutcome flight(const managed_projectile::GuestBirth& source,const SBullet& bullet,
            const personal::Binding& member,const observer_control::Lease& lease,const lifetime::Mark& tx,std::uint32_t wear_before,std::uint32_t wear_after,
            std::uint8_t rounds,const Current& source_current,const DischargeSettle& settle){
        if(!source_current())return {};
        auto& manager=Level().BulletManager();
        auto admission=manager.OXRMP_StageProtectedFlight(source,bullet,tx,member,lease);
        if(!admission)return {}; // actual manager refused; no native source mutation
        bool attempted=false,committed=false;
        const auto cancel=[&](){return !committed&&manager.OXRMP_CancelProtectedFlight(*admission);};
        try{
            if(!admission->source_.same(source)||!admission->transaction_.same(tx)||!admission->flight_.alive()||
               admission->flight_.same(tx)||!admission->serial_||admission->frame_!=Device.dwFrame||admission->world_!=lease.world()||
               admission->settled_||!source_current())return cancel()?DischargeOutcome{}:recovery();
            // There is no target ledger effect here. Only this verified live
            // manager stage can issue the sealed source-only cartridge permit.
            auto receipt=std::unique_ptr<managed_projectile::GuestDischargeReceipt>(new managed_projectile::GuestDischargeReceipt(
                admission->source_,tx,admission->serial_,admission->frame_,admission->flight_,wear_before,wear_after,rounds));
            attempted=true;
            if(!settle(std::move(receipt))||!source_current()){
                (void)cancel();return recovery(); // real stock pop may already have occurred
            }
            // Same actual staged native flight becomes active only after
            // independent real CWeaponPM+CSE/profile readback succeeds.
            if(!manager.OXRMP_CommitProtectedFlight(*admission)){
                (void)cancel();return recovery();
            }
            committed=true;
            const FlightSettlement result{admission->source_,admission->transaction_,admission->flight_,admission->serial_,admission->frame_,admission->world_};
            if(!admission->settled_||!result.valid()||!source_current())return recovery();
            return {DischargeStatus::applied,result.serial,{},result}; // actual source spend only, NOT a hit
        }catch(...){
            const bool canceled=cancel();
            return !attempted&&canceled?DischargeOutcome{}:recovery();
        }
    }
public:
    static DischargeOutcome execute(const managed_projectile::GuestBirth& source,const SBullet& bullet,
            const personal::Binding& member,const observer_control::Lease& lease,const lifetime::Mark& tx,
            std::uint32_t wear_before,std::uint32_t wear_after,std::uint8_t rounds,
            bool allow_flight,const DischargeCurrent& current,const DischargeSettle& settle)noexcept{
        if(!current||!settle||!source.valid()||!tx.alive()||!lease.alive()||lease.session()!=source.epoch||
           !rounds||rounds>source.magazine_capacity()||wear_before>0x3f800000u||wear_after>wear_before)return {};
        const auto source_current=[&]{return lease.alive()&&lease.session()==source.epoch&&
            !tx.same(lease.body_lifetime())&&!tx.same(source.role)&&!tx.same(source.child)&&
            guest_transaction_current(source,tx)&&current();};
        try{
            if(!source_current())return {};
            // Choose the new protected flight BEFORE any native ObjectHit
            // material/RNG callback. The geometry probe is read-only and
            // never a target authority. Old peers retain terminal-hit only.
            if(allow_flight){
                const auto candidate=probe_guest_target(source,bullet);
                if(!source_current())return {};
                if(!candidate||candidate->kind!=2)
                    return flight(source,bullet,member,lease,tx,wear_before,wear_after,rounds,source_current,settle);
            }
            // Exactly one actual native stock impact issuer. If this path
            // refuses after its real stock collision test, DO NOT stage the
            // original bullet again or duplicate material RNG/effects.
            auto impact=Level().BulletManager().OXRMP_ManagedDischarge(source,bullet,tx);
            if(!impact||!impact->serial_||!impact->target_.source.same(source)||!impact->transaction_.same(tx)||!source_current())return {};
            const auto plan=TargetReceiver::prepare(*impact);if(!plan)return {}; // unsupported/miss or unproved terminal scope is unchanged
            auto attribution=TargetReceiver::reserve(*impact,member,lease,*plan,tx);if(!attribution)return {};
            // Every exception or uncertain result after reservation freezes
            // that exact ledger, unless we explicitly proved pre-write denial.
            // Once TargetReceiver enters its mutation phase cancellation is
            // impossible. The outer StockPopProof remains armed as well.
            struct Guard {
                managed_guest_attribution::Attempt& attempt;
                ~Guard(){party_rollback::managed_attribution_fault(attempt);}
            } guard{*attribution};
            const auto deny_unused=[&]{return party_rollback::managed_attribution_cancel(*attribution)?DischargeOutcome{}:recovery();};
            if(!source_current())return deny_unused();
            std::optional<TargetReceiver::DeathPlan> death;
            const auto applied=TargetReceiver::apply(*impact,*plan,member,lease,*attribution,tx,&death);
            using MC=managed_projectile::MutantCommit;
            if(applied==MC::denied)return deny_unused();
            if(applied!=MC::applied)return recovery();
            // The actual stock target condition was applied and native CSE
            // mirrored. Only now mint a private one-use cartridge receipt.
            // If allocation, actual gear mutation or final readback fails,
            // the guarded previous shared checkpoint remains authoritative.
            auto receipt=std::unique_ptr<managed_projectile::GuestDischargeReceipt>(new managed_projectile::GuestDischargeReceipt(
                impact->target_,tx,impact->serial_,wear_before,wear_after,rounds));
            if(!settle(std::move(receipt))||!source_current())return recovery();
            // The settle callback used the original extracted native PM
            // stock prepare/pop and complete native bag readback. Its unique
            // gear journal is still held here. Reborrow both live source and
            // actual canonical target AFTER that independent native mutation.
            if(plan->terminal()!=death.has_value())return recovery();
            const auto target=TargetReceiver::current(*impact,death?TargetReceiver::Phase::corpse:TargetReceiver::Phase::living);
            const float final_health=death?-1.f:plan->after_health;
            if(!target||bool(target->body->g_Alive())==death.has_value()||target->body->GetfHealth()!=final_health||
               target->body->conditions().GetPower()!=plan->after_power||target->entity->get_health()!=final_health||
               target->entity->get_killer_id()!=UINT16_MAX)return recovery();
            const auto stamp=TargetReceiver::attribution_stamp(*impact,lease,*target,tx);
            if(!stamp||!managed_guest_attribution::ledger().matches(*attribution,member,stamp->source,stamp->target,plan->before_health))return recovery();
            const auto witnessed=death?TargetReceiver::death_receipt(*impact,*death,*stamp):std::nullopt;
            if(death&&!witnessed)return recovery();
            // LAST durable commit, while the actual independent PM custody
            // journal is still active. Registry releases that exact gear
            // reservation only after this receipt is returned as applied.
            auto committed=party_rollback::managed_attribution_commit(*attribution,stamp->source,stamp->target,target->body->GetfHealth(),!death,witnessed?&*witnessed:nullptr);
            if(!committed)return recovery();
            return {DischargeStatus::applied,impact->serial_,std::move(committed)};
        }catch(...){
            // A live Guard already faulted any admitted target transaction.
            // An unclassifiable exception cannot be reported as a safe miss.
            return recovery();
        }
    }
};

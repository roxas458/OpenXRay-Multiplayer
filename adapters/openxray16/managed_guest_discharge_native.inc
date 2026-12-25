// Included exactly once after TargetReceiver in managed_projectile_native.hpp.
// This receiver is local to the same actual owner-frame stock projectile,
// never a packet-to-hit bridge. The canonical ordinary living boar condition
// and the independently held real PM both settle under one stable journal.
class GuestDischargeReceiver final {
    static DischargeOutcome recovery()noexcept{return {DischargeStatus::recovery,0,{}};}
public:
    static DischargeOutcome execute(const managed_projectile::GuestBirth& source,const SBullet& bullet,
            const personal::Binding& member,const observer_control::Lease& lease,const lifetime::Mark& tx,
            std::uint32_t wear_before,std::uint32_t wear_after,std::uint8_t rounds,
            const DischargeCurrent& current,const DischargeSettle& settle)noexcept{
        if(!current||!settle||!source.valid()||!tx.alive()||!lease.alive()||lease.session()!=source.epoch||
           !rounds||rounds>8||wear_before>0x3f800000u||wear_after>wear_before)return {};
        const auto source_current=[&]{return lease.alive()&&lease.session()==source.epoch&&
            !tx.same(lease.body_lifetime())&&!tx.same(source.role)&&!tx.same(source.child)&&
            guest_transaction_current(source,tx)&&current();};
        try{
            if(!source_current())return {};
            // ONLY this private stock CBulletManager issuer can construct the
            // receipt. A detached aim proof or transport request cannot.
            auto impact=Level().BulletManager().OXRMP_ManagedDischarge(source,bullet,tx);
            if(!impact||!impact->serial_||!impact->target_.source.same(source)||!impact->transaction_.same(tx)||!source_current())return {};
            const auto plan=TargetReceiver::prepare(*impact);if(!plan)return {}; // unsupported/miss/terminal NPC is unchanged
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
            const auto applied=TargetReceiver::apply(*impact,*plan,member,lease,*attribution,tx);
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
            const auto target=TargetReceiver::current(*impact);
            if(!target||!target->body->g_Alive()||target->body->GetfHealth()!=plan->after_health||
               target->body->conditions().GetPower()!=plan->after_power||target->entity->get_health()!=plan->after_health||
               target->entity->get_killer_id()!=UINT16_MAX)return recovery();
            const auto stamp=TargetReceiver::attribution_stamp(*impact,lease,*target,tx);
            if(!stamp||!managed_guest_attribution::ledger().matches(*attribution,member,stamp->source,stamp->target,plan->before_health))return recovery();
            // LAST durable commit, while the actual independent PM custody
            // journal is still active. Registry releases that exact gear
            // reservation only after this receipt is returned as applied.
            auto committed=party_rollback::managed_attribution_commit(*attribution,stamp->source,stamp->target,target->body->GetfHealth(),true);
            if(!committed)return recovery();
            return {DischargeStatus::applied,impact->serial_,std::move(committed)};
        }catch(...){
            // A live Guard already faulted any admitted target transaction.
            // An unclassifiable exception cannot be reported as a safe miss.
            return recovery();
        }
    }
};

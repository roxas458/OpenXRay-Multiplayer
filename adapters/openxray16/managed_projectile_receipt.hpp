#pragma once
#include "managed_projectile_stamp.hpp"

namespace oxrmp::managed_projectile_native {class GuestDischargeReceiver;}
namespace oxrmp::managed_supply {class StockRuck;}
namespace oxrmp::managed_projectile {
// Issued ONLY by the genuine authoritative native receiver after either an
// actual verified stock target effect OR a real manager-staged protected
// flight. A detached target/source diagnostic or wire command cannot mint
// one. The source-only case is not a target hit or attribution receipt.
class GuestDischargeReceipt final {
    friend class oxrmp::managed_projectile_native::GuestDischargeReceiver;
    friend class oxrmp::managed_supply::StockRuck;
    GuestTargetProbe target_{};
    GuestBirth source_{};
    lifetime::Mark transaction_,flight_;
    std::uint64_t receiver_serial_{};
    std::uint32_t frame_{},wear_before_{},wear_after_{};
    std::uint8_t rounds_before_{};
    bool source_only_{},claimed_{};
    GuestDischargeReceipt(GuestTargetProbe target,lifetime::Mark tx,std::uint64_t serial,
                          std::uint32_t before,std::uint32_t after,std::uint8_t rounds) noexcept
        :target_(target),source_(target.source),transaction_(tx),receiver_serial_(serial),frame_(target.frame),wear_before_(before),wear_after_(after),rounds_before_(rounds){}
    GuestDischargeReceipt(GuestBirth source,lifetime::Mark tx,std::uint64_t serial,std::uint32_t frame,lifetime::Mark flight,
                          std::uint32_t before,std::uint32_t after,std::uint8_t rounds) noexcept
        :source_(source),transaction_(tx),flight_(flight),receiver_serial_(serial),frame_(frame),wear_before_(before),wear_after_(after),rounds_before_(rounds),source_only_(true){}
    bool claim(const GuestBirth& source,const lifetime::Mark& tx,std::uint32_t frame,
               std::uint32_t before,std::uint32_t after,std::uint8_t rounds) noexcept {
        if(claimed_||!receiver_serial_||!source_.same(source)||!frame||frame_!=frame||!transaction_.same(tx)||!rounds||rounds>source.magazine_capacity()||rounds_before_!=rounds||
           before>0x3f800000u||after>before||wear_before_!=before||wear_after_!=after)return false;
        if(source_only_){
            // Exactly the manager's actual staged flight birth, distinct
            // from actor/child/custody marks. Never synthesize a target.
            if(target_.valid()||!flight_.alive()||flight_.same(tx)||flight_.same(source.role)||flight_.same(source.child))return false;
        }else if(!target_.valid()||target_.kind!=2||!target_.source.same(source)||target_.frame!=frame||flight_.alive())return false;
        claimed_=true;return true;
    }
public:
    GuestDischargeReceipt(const GuestDischargeReceipt&)=delete;
    GuestDischargeReceipt& operator=(const GuestDischargeReceipt&)=delete;
    GuestDischargeReceipt(GuestDischargeReceipt&&)=delete;
    GuestDischargeReceipt& operator=(GuestDischargeReceipt&&)=delete;
    ~GuestDischargeReceipt()=default;
};
}

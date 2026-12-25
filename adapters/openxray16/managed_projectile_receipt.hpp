#pragma once
#include "managed_projectile_stamp.hpp"

namespace oxrmp::managed_projectile_native {class GuestDischargeReceiver;}
namespace oxrmp::managed_supply {class StockRuck;}
namespace oxrmp::managed_projectile {
// Issued ONLY by a future genuine authoritative stock-projectile receiver
// after its actual validated effect. A detached GuestTargetProbe, a wire
// command or a source inspection cannot construct one. Nothing is serialized.
// First closed receiver domain is a verified ordinary mutant. Broadening it
// requires separate native attribution and persistence proof.
class GuestDischargeReceipt final {
    friend class oxrmp::managed_projectile_native::GuestDischargeReceiver;
    friend class oxrmp::managed_supply::StockRuck;
    GuestTargetProbe target_;
    lifetime::Mark transaction_;
    std::uint64_t receiver_serial_{};
    std::uint32_t wear_before_{},wear_after_{};
    std::uint8_t rounds_before_{};
    bool claimed_{};
    GuestDischargeReceipt(GuestTargetProbe target,lifetime::Mark tx,std::uint64_t serial,
                          std::uint32_t before,std::uint32_t after,std::uint8_t rounds) noexcept
        :target_(target),transaction_(tx),receiver_serial_(serial),wear_before_(before),wear_after_(after),rounds_before_(rounds){}
    bool claim(const GuestBirth& source,const lifetime::Mark& tx,std::uint32_t frame,
               std::uint32_t before,std::uint32_t after,std::uint8_t rounds) noexcept {
        if(claimed_||!receiver_serial_||!target_.valid()||target_.kind!=2||!target_.source.same(source)||
           target_.frame!=frame||!transaction_.same(tx)||!rounds||rounds>8||rounds_before_!=rounds||
           before>0x3f800000u||after>before||wear_before_!=before||wear_after_!=after)return false;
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

#pragma once
#include "managed_projectile_stamp.hpp"
class CBulletManager;
namespace oxrmp::managed_projectile_native {
class GuestDischargeReceiver;
class GuestFlightAdmission final {
    friend class ::CBulletManager;
    friend class GuestDischargeReceiver;
    managed_projectile::GuestBirth source_;
    lifetime::Mark transaction_,flight_;
    std::uint64_t serial_{};
    std::uint32_t frame_{},world_{};
    bool settled_{};
    GuestFlightAdmission(const managed_projectile::GuestBirth& source,const lifetime::Mark& tx,const lifetime::Mark& flight,std::uint64_t serial,std::uint32_t frame,std::uint32_t world)
        :source_(source),transaction_(tx),flight_(flight),serial_(serial),frame_(frame),world_(world){}
    GuestFlightAdmission(const GuestFlightAdmission&)=delete;
    GuestFlightAdmission& operator=(const GuestFlightAdmission&)=delete;
public:
    ~GuestFlightAdmission()=default;
};
}

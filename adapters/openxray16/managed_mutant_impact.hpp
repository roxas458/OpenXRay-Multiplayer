#pragma once
#include "managed_projectile_stamp.hpp"
#include "Hit.h"
class CBulletManager;
namespace oxrmp::managed_projectile_native {
class GuestDischargeReceiver;
class TargetReceiver;
class FlightTargetReceiver;
class MutantImpact final {
    friend class ::CBulletManager;
    friend class TargetReceiver;
    friend class FlightTargetReceiver;
    friend class GuestDischargeReceiver;
    managed_projectile::GuestTargetProbe target_;
    SHit actual_;
    std::uint64_t serial_{};
    lifetime::Mark transaction_;
    bool attempted_{};
    MutantImpact(const managed_projectile::GuestTargetProbe& target,const SHit& actual,std::uint64_t serial,const lifetime::Mark& tx)
        :target_(target),actual_(actual),serial_(serial),transaction_(tx){}
    MutantImpact(const MutantImpact&)=delete;
    MutantImpact& operator=(const MutantImpact&)=delete;
public:
    ~MutantImpact()=default;
};
}

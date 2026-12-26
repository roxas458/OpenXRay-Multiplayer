#pragma once
#include "managed_projectile_stamp.hpp"
#include "managed_mutant_impact.hpp"
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/observer_control.hpp"
#include <memory>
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
// Actual later terminal native collision from the manager's already paid
// projectile. Source admission serial and later impact serial are distinct;
// no raw native owner/target pointer survives this synchronous callback.
class GuestFlightContact final {
    friend class ::CBulletManager;
    friend class FlightTargetReceiver;
    std::unique_ptr<MutantImpact> impact_;
    personal::Binding member_;
    observer_control::Lease lease_;
    lifetime::Mark flight_;
    std::uint64_t shot_serial_{};
    GuestFlightContact(std::unique_ptr<MutantImpact> impact,const personal::Binding& member,const observer_control::Lease& lease,const lifetime::Mark& flight,std::uint64_t shot)
        :impact_(std::move(impact)),member_(member),lease_(lease),flight_(flight),shot_serial_(shot){}
    GuestFlightContact(const GuestFlightContact&)=delete;
    GuestFlightContact& operator=(const GuestFlightContact&)=delete;
public:
    ~GuestFlightContact()=default;
};
}

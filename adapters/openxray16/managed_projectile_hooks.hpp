#pragma once
#include "managed_projectile_stamp.hpp"
#include "managed_projectile_receipt.hpp"
#include "managed_guest_attribution.hpp"
#include "oxrmp/observer_control.hpp"
#include <functional>
#include <memory>
#include "xrCore/_vector3d.h"
#include <type_traits>
#include <optional>
struct SBullet;
namespace collide {struct ray_defs;struct rq_result;}
namespace oxrmp::managed_projectile_native {
// Numeric candidate only; the true native CForm/result is reborrowed for the
// synchronous callback. Nothing lives in the stock deferred-event list.
struct Candidate {std::uint64_t epoch{},birth{},step{};std::uint32_t frame{};std::uint16_t actor{},bone{},material{};float range{};std::uint32_t native_client{};personal::Guid member{};};
struct Impact {float power{},ap{};Fvector direction{};};
std::optional<managed_projectile::GuestTargetProbe> probe_guest_target(const managed_projectile::GuestBirth&,const SBullet&) noexcept;
bool guest_transaction_current(const managed_projectile::GuestBirth&,const lifetime::Mark&) noexcept;
std::uint32_t guest_flight_world(const managed_projectile::GuestBirth&) noexcept;
bool protected_flight_ready(const managed_projectile::GuestBirth&) noexcept;
bool guest_flight_owner_current(const managed_projectile::GuestBirth&,const personal::Binding&,const observer_control::Lease&) noexcept;
class GuestFlightContact;
// Read-only canonical identity of the actual borrowed later native contact.
std::optional<managed_projectile::GuestTargetProbe> probe_guest_flight_contact(const managed_projectile::GuestBirth&,std::uint32_t world,const collide::rq_result&,const Fvector&,const Fvector&,float,float) noexcept;
std::optional<managed_projectile::GuestTargetProbe> recheck_guest_flight_contact(const managed_projectile::GuestTargetProbe&,const collide::rq_result&,const Fvector&,const Fvector&,float,float) noexcept;
// Only the stock manager constructs GuestFlightContact. No client data or
// detached aim probe can authorize the later native target mutation.
bool resolve_guest_flight_contact(GuestFlightContact&) noexcept;
enum class DischargeStatus {denied,applied,recovery};
// Typed source-only result: real protected manager flight activation, not
// an impact/death or fictional target ledger entry. Mark remains live until
// the manager's actual stock flight terminates or is retired.
struct FlightSettlement {
    managed_projectile::GuestBirth source;
    lifetime::Mark transaction,flight;
    std::uint64_t serial{};
    std::uint32_t frame{},world{};
    bool valid()const noexcept{return source.valid()&&transaction.alive()&&flight.alive()&&serial&&frame&&world&&
        !transaction.same(flight)&&!source.role.same(flight)&&!source.child.same(flight);}
};
struct DischargeOutcome {DischargeStatus status=DischargeStatus::denied;std::uint64_t serial{};
    std::optional<managed_guest_attribution::Receipt> receipt{};std::optional<FlightSettlement> flight{};};
// Internal synchronous exact Registry callbacks only. current() verifies
// the same actual owner/child/complete bag, before and after the stock pop.
// settle() may consume only the sealed genuine receiver receipt; the gear
// journal remains held until this function commits the stable history.
using DischargeCurrent=std::function<bool()>;
using DischargeSettle=std::function<bool(std::unique_ptr<managed_projectile::GuestDischargeReceipt>)>;
DischargeOutcome execute_guest_discharge(const managed_projectile::GuestBirth&,const SBullet&,const personal::Binding&,const observer_control::Lease&,const lifetime::Mark& tx,
    std::uint32_t wear_before,std::uint32_t wear_after,std::uint8_t rounds,bool allow_flight,const DischargeCurrent&,const DischargeSettle&) noexcept;
void clear() noexcept;
void stock_destroyed() noexcept;
void refresh_owner_frame() noexcept;
bool block_private_discharge(std::uint16_t sender,std::uint16_t weapon) noexcept;
void born(SBullet&) noexcept;
bool synchronous_owner_frame() noexcept;
std::optional<Candidate> probe(const SBullet&,const collide::ray_defs&,float stock_parent_ignore) noexcept;
using ImpactCallback=std::optional<Impact>(*)(void*,collide::rq_result&,std::uint16_t);
bool hit_impl(const SBullet&,const collide::ray_defs&,const Candidate&,float stock_parent_ignore,void*,ImpactCallback) noexcept;
template<class Fn>bool hit(const SBullet& bullet,const collide::ray_defs& ray,const Candidate& candidate,float stock_parent_ignore,Fn&& callback) noexcept{
    using F=std::remove_reference_t<Fn>;
    return hit_impl(bullet,ray,candidate,stock_parent_ignore,&callback,[](void* context,collide::rq_result& result,std::uint16_t material){
        return (*static_cast<F*>(context))(result,material);
    });
}
}

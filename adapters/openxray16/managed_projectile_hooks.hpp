#pragma once
#include "managed_projectile_stamp.hpp"
#include "xrCore/_vector3d.h"
#include <type_traits>
#include <optional>
struct SBullet;
namespace collide {struct ray_defs;struct rq_result;}
namespace oxrmp::managed_projectile_native {
// Numeric candidate only; the true native CForm/result is reborrowed for the
// synchronous callback. Nothing lives in the stock deferred-event list.
struct Candidate {std::uint64_t epoch{},birth{},step{};std::uint32_t frame{};std::uint16_t actor{},bone{},material{};float range{};};
struct Impact {float power{},ap{};Fvector direction{};};
std::optional<managed_projectile::GuestTargetProbe> probe_guest_target(const managed_projectile::GuestBirth&,const SBullet&) noexcept;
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

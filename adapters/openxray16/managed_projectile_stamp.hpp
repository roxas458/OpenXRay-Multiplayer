#pragma once
#include <cstdint>
#include "oxrmp/local_lifetime.hpp"
namespace oxrmp::managed_projectile {
// Non-serialized, comparison-only native birth evidence. No game pointer is
// retained or dereferenced after a stock projectile has entered its flight.
struct Birth {
    std::uint64_t epoch{},destroy_revision{},incarnation{};
    std::uintptr_t scene{},source{},weapon{},source_entity{},weapon_entity{};
    bool valid()const noexcept{return epoch&&destroy_revision&&incarnation&&scene&&source&&weapon&&source_entity&&weapon_entity;}
    bool operator==(const Birth& b)const noexcept{return valid()&&b.valid()&&epoch==b.epoch&&destroy_revision==b.destroy_revision&&incarnation==b.incarnation&&
        scene==b.scene&&source==b.source&&weapon==b.weapon&&source_entity==b.source_entity&&weapon_entity==b.weapon_entity;}
};
// A different, local-only source domain for a protected guest's actual
// native PM. Ordinary AddBullet still cannot publish this actor/weapon.
// Addresses are comparison-only: actual owner frame must reborrow both CSEs
// and the private inventory child each time. No mark extends lifetime.
struct GuestBirth {
    std::uint64_t epoch{},step{},actor_birth{};std::uint32_t native_client{};
    std::uint16_t actor_id{},weapon_id{};
    std::uintptr_t scene{},actor{},weapon{},actor_entity{},weapon_entity{};
    lifetime::Mark role,child;
    bool valid()const noexcept{
        return epoch&&step&&actor_birth&&native_client&&actor_id&&weapon_id&&actor_id!=UINT16_MAX&&weapon_id!=UINT16_MAX&&actor_id!=weapon_id&&
            scene&&actor&&weapon&&actor_entity&&weapon_entity&&actor!=weapon&&actor_entity!=weapon_entity&&role.alive()&&child.alive()&&!role.same(child);
    }
    bool same(const GuestBirth& x)const noexcept{
        return valid()&&x.valid()&&epoch==x.epoch&&step==x.step&&actor_birth==x.actor_birth&&native_client==x.native_client&&
            actor_id==x.actor_id&&weapon_id==x.weapon_id&&scene==x.scene&&actor==x.actor&&weapon==x.weapon&&actor_entity==x.actor_entity&&
            weapon_entity==x.weapon_entity&&role.same(x.role)&&child.same(x.child);
    }
};

}

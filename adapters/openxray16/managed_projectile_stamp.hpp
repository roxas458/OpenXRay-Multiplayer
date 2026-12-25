#pragma once
#include <cstdint>
#include <array>
#include <cmath>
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

// Exact same-frame geometric candidate from a detached stock projectile;
// never an actual damage receipt or a persistent raw target pointer.
struct GuestTargetProbe {
    GuestBirth source;
    std::uint64_t incarnation{},destroy_revision{};
    std::uint32_t world{},frame{};
    std::uint16_t target{},bone{},material{};
    std::uint8_t kind{};
    std::uintptr_t target_object{},target_entity{};
    float health{},range{},time{},speed{};
    std::array<float,3> point{},direction{};
    bool valid()const noexcept{
        if(!source.valid()||!incarnation||!destroy_revision||!world||!frame||!target||target==UINT16_MAX||target==source.actor_id||target==source.weapon_id||bone==UINT16_MAX||material==UINT16_MAX||!target_object||!target_entity||target_object==source.actor||target_entity==source.actor_entity||(kind!=1&&kind!=2)||!std::isfinite(health)||health<=0.f||!std::isfinite(range)||range<=0.f||!std::isfinite(time)||time<=0.f||!std::isfinite(speed)||speed<=0.f)return false;
        float m=0.f;for(unsigned n=0;n<3;++n){if(!std::isfinite(point[n])||!std::isfinite(direction[n]))return false;m+=direction[n]*direction[n];}
        return std::abs(m-1.f)<=.002f;
    }
    bool same(const GuestTargetProbe& x)const noexcept{
        return valid()&&x.valid()&&source.same(x.source)&&incarnation==x.incarnation&&destroy_revision==x.destroy_revision&&world==x.world&&frame==x.frame&&target==x.target&&bone==x.bone&&material==x.material&&kind==x.kind&&target_object==x.target_object&&target_entity==x.target_entity&&health==x.health&&range==x.range&&time==x.time&&speed==x.speed&&point==x.point&&direction==x.direction;
    }
};
}

#pragma once
#include "oxrmp/native_weapon_catalog.hpp"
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
    std::optional<native_weapon::Record> weapon_record{};
    unsigned magazine_capacity()const noexcept{return weapon_record?weapon_record->capacity:8u;}
    const char* stock_section()const noexcept{
        if(!weapon_record)return "wpn_pm";
        const auto* stock=native_weapon::find(weapon_record->section);return stock?stock->name:nullptr;
    }
    bool valid()const noexcept{
        return epoch&&step&&actor_birth&&native_client&&actor_id&&weapon_id&&actor_id!=UINT16_MAX&&weapon_id!=UINT16_MAX&&actor_id!=weapon_id&&
            scene&&actor&&weapon&&actor_entity&&weapon_entity&&actor!=weapon&&actor_entity!=weapon_entity&&role.alive()&&child.alive()&&!role.same(child)&&
            (!weapon_record||native_weapon::private_supported(*weapon_record));
    }
    bool same(const GuestBirth& x)const noexcept{
        return valid()&&x.valid()&&epoch==x.epoch&&step==x.step&&actor_birth==x.actor_birth&&native_client==x.native_client&&
            actor_id==x.actor_id&&weapon_id==x.weapon_id&&scene==x.scene&&actor==x.actor&&weapon==x.weapon&&actor_entity==x.actor_entity&&
            weapon_entity==x.weapon_entity&&role.same(x.role)&&child.same(x.child)&&weapon_record==x.weapon_record;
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
// Pure stock condition plan, never an impact/shot permit.
enum class MutantCommit : unsigned char {denied,applied,fault};
struct MutantCondition {
    float before_health{},before_power{},after_health{},after_power{},scaled_power{},armor_piercing{},hit_scale{},wound_scale{},health_loss{},power_loss{},impulse{};
    bool valid()const noexcept{
        return std::isfinite(before_health)&&std::isfinite(before_power)&&std::isfinite(after_health)&&std::isfinite(after_power)&&std::isfinite(scaled_power)&&std::isfinite(armor_piercing)&&std::isfinite(hit_scale)&&std::isfinite(wound_scale)&&std::isfinite(health_loss)&&std::isfinite(power_loss)&&before_health>0.f&&before_health>after_health&&after_health>=-.01f&&before_power>=after_power&&after_power>=0.f&&scaled_power>0.f&&armor_piercing>=0.f&&hit_scale>0.f&&wound_scale>=0.f&&health_loss>0.f&&power_loss>=0.f&&std::isfinite(impulse)&&impulse>=0.f;
    }
    bool terminal()const noexcept{return valid()&&after_health<=0.f;}
    bool same(const MutantCondition& x)const noexcept{return valid()&&x.valid()&&before_health==x.before_health&&before_power==x.before_power&&after_health==x.after_health&&after_power==x.after_power&&scaled_power==x.scaled_power&&armor_piercing==x.armor_piercing&&hit_scale==x.hit_scale&&wound_scale==x.wound_scale&&health_loss==x.health_loss&&power_loss==x.power_loss&&impulse==x.impulse;}
};
}

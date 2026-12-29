#pragma once
#include <array>
#include <cstdint>
#include "managed_zone_geometry.hpp"
class CCustomZone;
class CPseudoGigant;
namespace oxrmp::managed_zone_native {
// Actual phase recipe from one stock primary AffectObjects or completed
// secondary UpdateSecondaryHit invocation (their shared affect-frame gate).
// Local numeric values only, never a peer-reported alert/damage amount.
struct StockPulse {
    std::uint32_t previous{},current{},explosion{};
    std::uint16_t type{};
    bool ignore_small{};
    std::array<float,4> config{};
    bool secondary{};
    std::uint8_t state{};
    std::array<float,2> gravity{}; // actual stock living pull strength and actor threshold
    bool operator==(const StockPulse& b)const noexcept{return previous==b.previous&&current==b.current&&explosion==b.explosion&&
        type==b.type&&ignore_small==b.ignore_small&&config==b.config&&secondary==b.secondary&&state==b.state&&gravity==b.gravity;}
};
// Numeric owner-local receipt, never a borrowed zone or CSE pointer. It is
// constructed only from the actual native stock callback's current source.
struct StockSource {
    std::uint16_t id{};std::uintptr_t object{},entity{};std::uint64_t revision{};std::uint32_t spawned{};StockPulse phase;
    managed_zone_geometry::Geometry shape{};
    bool same_lifetime(const StockSource& b)const noexcept{return id==b.id&&object==b.object&&entity==b.entity&&spawned==b.spawned&&shape==b.shape;}
    bool same(const StockSource& b)const noexcept{return same_lifetime(b)&&revision==b.revision&&phase==b.phase;}
};
bool stock_revision_current(std::uint64_t revision)noexcept;
// Called only from the actual stock zone touch census before its usual
// CheckForAwaking/AccumulateState. A true result contributes one genuine
// living eligible contact, not a zone state transition or synthesized hit.
bool active_contact(CCustomZone&) noexcept;
// The actual stock scheduler and fast/slow border may consider a closer
// verified same-level guest. No independent clock or phase is advanced.
float schedule_scale(const CCustomZone&,float stock) noexcept;
bool fast_near(CCustomZone&,float stock_limit) noexcept;
// Independent stock contact clock observation even while an ordinary actor
// already keeps the radiation zone active.
bool radioactive_contact(CCustomZone&) noexcept;
// Separate exact stock CHairsZone idle wake decision (requires motion).
bool hairs_awaking_contact(CCustomZone&) noexcept;
// Original actual global stand_kick_0 marker, not a zone pulse or RPC.
void gigant_stomp(CPseudoGigant&) noexcept;
void pulse(CCustomZone&) noexcept;
void secondary_pulse(CCustomZone&) noexcept;
void stock_destroyed() noexcept;
void clear() noexcept;
void begin_owner_frame() noexcept;
void refresh_owner_frame() noexcept;
bool checkpoint_clear() noexcept;
}

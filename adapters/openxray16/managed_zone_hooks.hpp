#pragma once
#include <array>
#include <cstdint>
class CCustomZone;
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
    bool operator==(const StockPulse& b)const noexcept{return previous==b.previous&&current==b.current&&explosion==b.explosion&&
        type==b.type&&ignore_small==b.ignore_small&&config==b.config&&secondary==b.secondary&&state==b.state;}
};
// Called only from the actual stock zone touch census before its usual
// CheckForAwaking/AccumulateState. A true result contributes one genuine
// living eligible contact, not a zone state transition or synthesized hit.
bool active_contact(CCustomZone&) noexcept;
// Independent stock contact clock observation even while an ordinary actor
// already keeps the radiation zone active.
bool radioactive_contact(CCustomZone&) noexcept;
// Separate exact stock CHairsZone idle wake decision (requires motion).
bool hairs_awaking_contact(CCustomZone&) noexcept;
void pulse(CCustomZone&) noexcept;
void secondary_pulse(CCustomZone&) noexcept;
void stock_destroyed() noexcept;
void clear() noexcept;
void begin_owner_frame() noexcept;
void refresh_owner_frame() noexcept;
bool checkpoint_clear() noexcept;
}

#pragma once
#include "xrCore/_vector3d.h"
#include <cstdint>
class CAI_Stalker;
class CInventoryItem;
class CWeaponMagazined;
namespace oxrmp::managed_ai_attention_native {
// No new target/squad/Ready or persistent stock memory. A successful result
// is a point on the actual current acknowledged body for one native free-idle
// head sight pass. Nothing holds a guest or NPC pointer across engine frames.
bool look(CAI_Stalker&,Fvector&) noexcept;
// Native stock weapon goal only, no target pointer stored in the planner.
enum class WeaponGoal {none,ready,fire};
struct ShotPermit {
    std::uint64_t epoch{},birth{},incarnation{};
    std::uint32_t issued{};
    std::uint16_t guest{},npc{},weapon{};
    bool active()const noexcept{return epoch&&birth&&incarnation;}
};
WeaponGoal weapon_goal(CAI_Stalker&,CInventoryItem*) noexcept;
bool permit_trigger(CAI_Stalker&,CInventoryItem*) noexcept;
bool permit_stock_shot(CWeaponMagazined&,const ShotPermit&,const Fvector&,const Fvector&) noexcept;
void refresh_owner_frame() noexcept;
void clear() noexcept;
}

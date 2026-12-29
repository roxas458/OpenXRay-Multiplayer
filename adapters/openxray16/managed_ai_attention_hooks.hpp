#pragma once
#include "xrCore/_vector3d.h"
#include <cstdint>
#include "oxrmp/managed_melee.hpp"
class CCustomMonster;
class CAI_Stalker;
class CBaseMonster;
class CPseudoGigant;
class CAI_Bloodsucker;
class CInventoryItem;
class CWeaponMagazined;
struct SAAParam;
namespace oxrmp::managed_ai_attention_native {
// Only supplies the original scheduler's distance scale; never drives an
// AI update, adds scheduler entries, or changes the global frame budget.
float schedule_scale(const CCustomMonster&,float stock) noexcept;
// No new target/squad/Ready or persistent stock memory. A successful result
// is a point on the actual current acknowledged body for one native free-idle
// head sight pass. Nothing holds a guest or NPC pointer across engine frames.
bool look(CAI_Stalker&,Fvector&) noexcept;
// Native free-idle head sight only. Real neutral/friendly relations can
// glance at a nearby body, never authorize a weapon goal or enemy selection.
bool sight_look(CAI_Stalker&,Fvector&) noexcept;
// Exact original SmartTerrain task walking head look, never weapon control.
bool patrol_sight_look(CAI_Stalker&,Fvector&) noexcept;
// Native stock weapon goal only, no target pointer stored in the planner.
enum class WeaponGoal {none,ready,fire};
struct ShotPermit {
    std::uint64_t epoch{},birth{},incarnation{};
    std::uint32_t issued{},native_client{};
    std::uint16_t guest{},npc{},weapon{};
    bool spent{};
    bool active()const noexcept{return epoch&&birth&&incarnation&&native_client;}
    bool same_source(const ShotPermit& b)const noexcept{
        return active()&&b.active()&&epoch==b.epoch&&birth==b.birth&&incarnation==b.incarnation&&
            guest==b.guest&&npc==b.npc&&weapon==b.weapon&&native_client==b.native_client;
    }
};
WeaponGoal weapon_goal(CAI_Stalker&,CInventoryItem*) noexcept;
bool permit_trigger(CAI_Stalker&,CInventoryItem*) noexcept;
bool permit_stock_shot(CWeaponMagazined&,const ShotPermit&,const Fvector&,const Fvector&) noexcept;
// Position/node only from an exact, currently visible hostile private actor.
// This native AI lane never inserts the managed actor in stock EnemyMan.
struct MonsterThreat {Fvector foot{};std::uint32_t vertex{};bool retreat{},close{};MeleeKey melee;float distance{};MeleeSpecies species{MeleeSpecies::boar};std::uint64_t epoch{},birth{},stock_hit_revision{};};
bool stock_melee_marker(CBaseMonster&,const MeleeIntent&,const SAAParam&) noexcept;
// Exact numeric selected guest of the original stock Threaten control.
// A continuing marker reborrows the SAME source/role, never a new guest.
struct StompTarget {MeleeKey key{};Fvector foot{};};
bool gigant_stomp_target(CPseudoGigant&,const MeleeKey* expected,StompTarget&) noexcept;
// Exact native hostile guest distance for the original visibility branch.
// Observation only: never inserts an enemy, writes a visual, or sets damage.
bool bloodsucker_visibility_distance(CAI_Bloodsucker&,float&) noexcept;
bool monster_threat(CBaseMonster&,MonsterThreat&) noexcept;
// Native rest/look action only, for other exact ordinary host monster
// classes (or an unsupported attack decision). A numeric point is consumed
// immediately by the original direction controller, never enemy memory.
bool monster_notice(CBaseMonster&,Fvector&) noexcept;
void refresh_owner_frame() noexcept;
void clear() noexcept;
}

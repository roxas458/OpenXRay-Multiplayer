#pragma once
#include "oxrmp/local_lifetime.hpp"
#include "managed_world_drop.hpp"
#include <optional>
#include <string>
#include <cstdint>
#include <vector>
class CActor;
class CInventoryBox;
class CAI_Stalker;
class IGameObject;
class CGameObject;
namespace oxrmp::stock_quest_pickup {
enum class Result { pending,delivered,fault };
struct BoxChild {
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t spawn{};
    bool operator==(const BoxChild& o)const noexcept{return object==o.object&&entity==o.entity&&id==o.id&&spawn==o.spawn;}
};
struct BoxSource{
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t spawn{};std::vector<BoxChild> remaining;
    bool operator==(const BoxSource& o)const noexcept{return object==o.object&&entity==o.entity&&id==o.id&&spawn==o.spawn&&remaining==o.remaining;}
};
struct Offer{
    const void* actor{};const void* item{};const void* actor_entity{};const void* entity{};
    const void* task{};const void* marker{};
    std::uint16_t id{};std::uint32_t spawn{};std::string section,task_id;std::uint64_t received{};bool quest_flag{};std::optional<BoxSource> box;
    std::optional<managed_supply::world_pickup::HostRuck> corpse;
    std::optional<unsigned> x8_count;
    bool same(const Offer& o)const noexcept{return actor==o.actor&&item==o.item&&actor_entity==o.actor_entity&&entity==o.entity&&
        task==o.task&&marker==o.marker&&id==o.id&&spawn==o.spawn&&section==o.section&&task_id==o.task_id&&received==o.received&&quest_flag==o.quest_flag&&x8_count==o.x8_count&&box==o.box&&bool(corpse)==bool(o.corpse)&&
        (!corpse||managed_supply::world_pickup::same_host_ruck(*corpse,*o.corpse));}
};
std::optional<Offer> offer(CActor&) noexcept;
bool begin(CActor&,const lifetime::Mark&,const Offer&) noexcept;
bool owns(const lifetime::Mark&) noexcept;
Result observe(const lifetime::Mark&) noexcept;
void fault(const lifetime::Mark&) noexcept;
void destroying(CGameObject&) noexcept;
bool box_locked(const CInventoryBox*) noexcept;
bool corpse_locked(const CAI_Stalker*) noexcept;
void corpse_parent_changing(CGameObject&,IGameObject*,bool) noexcept;
void box_taken(CInventoryBox&,CGameObject*) noexcept;
bool checkpoint_blocked() noexcept;
}

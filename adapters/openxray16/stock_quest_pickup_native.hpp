#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <optional>
#include <string>
#include <cstdint>
class CActor;
class CGameObject;
namespace oxrmp::stock_quest_pickup {
enum class Result { pending,delivered,fault };
struct Offer{
    const void* actor{};const void* item{};const void* actor_entity{};const void* entity{};
    const void* task{};const void* marker{};
    std::uint16_t id{};std::uint32_t spawn{};std::string section,task_id;std::uint64_t received{};bool quest_flag{};
    bool same(const Offer& o)const noexcept{return actor==o.actor&&item==o.item&&actor_entity==o.actor_entity&&entity==o.entity&&
        task==o.task&&marker==o.marker&&id==o.id&&spawn==o.spawn&&section==o.section&&task_id==o.task_id&&received==o.received&&quest_flag==o.quest_flag;}
};
std::optional<Offer> offer(CActor&) noexcept;
bool begin(CActor&,const lifetime::Mark&,const Offer&) noexcept;
bool owns(const lifetime::Mark&) noexcept;
Result observe(const lifetime::Mark&) noexcept;
void fault(const lifetime::Mark&) noexcept;
void destroying(CGameObject&) noexcept;
bool checkpoint_blocked() noexcept;
}

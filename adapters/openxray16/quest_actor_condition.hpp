#pragma once
#include <optional>
// Inspection only. Even two empty helpers prove nothing about subsequent
// reply nodes, the quest manager's singleton actor or arbitrary Lua globals.
namespace oxrmp::quest_actor_condition {
enum class Stock { unknown,no_declared_callbacks,global_actor,opaque_script,global_and_script };
enum class Item { unbound,missing,one,multiple };
struct Report {
    Stock stock;Item item;
    constexpr bool can_run_stock_turn_in()const noexcept{return false;}
};
inline Report result(std::optional<unsigned> flags,std::optional<unsigned> verified_count)noexcept{
    const auto item=!verified_count?Item::unbound:!*verified_count?Item::missing:*verified_count==1?Item::one:Item::multiple;
    if(!flags||(*flags&~127u))return {Stock::unknown,item};
    const bool global=(*flags&(4|8|16|32))!=0,script=(*flags&(1|2|64))!=0;
    return {global?(script?Stock::global_and_script:Stock::global_actor):
        (script?Stock::opaque_script:Stock::no_declared_callbacks),item};
}
}

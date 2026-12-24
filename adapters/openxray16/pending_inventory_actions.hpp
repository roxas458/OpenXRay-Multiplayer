#pragma once
#include "pending_inventory_activation.hpp"
#include "oxrmp/observer_action.hpp"
namespace oxrmp::pending_inventory {
// This helper is invoked only by the owner-frame verified action path with a
// private Member handle and trusted reach callback. No target IDs or passed
// positions. The native Book revalidates reach, membership and exact custody.
template<class Kit,class Catalog,class Reach>
observer_action::Outcome action(resident_inventory::Book<Kit,Catalog>& book,const typename resident_inventory::Book<Kit,Catalog>::Member& member,
                                 observer_action::Kind kind,Reach reach){
    using observer_action::Kind;using observer_action::Result;using observer_action::Outcome;
    if(kind!=Kind::inspect&&kind!=Kind::drop_medkit&&kind!=Kind::pickup_medkit)return Result::denied;
    const auto verified=book.count(member);
    if(!verified||*verified>1)return Result::denied;
    const auto count=static_cast<std::uint8_t>(*verified);
    auto carried=book.inspect(member);if(carried.size()!=count)return Result::denied;
    if(kind==Kind::inspect)return {Result::inspected,count,true};
    if(kind==Kind::drop_medkit){
        if(!count)return {Result::no_target,0,true};
        if(book.drop(member,carried.front()))return {Result::dropped,0,true};
        const auto still=book.count(member);
        return still&&*still<=1?Outcome{Result::denied,static_cast<std::uint8_t>(*still),true}:Outcome{Result::denied};
    }
    if(count)return {Result::denied,count,true};
    for(const auto& candidate:book.visible(member))
        if(reach(candidate.position())&&book.pickup(member,candidate))return {Result::picked_up,1,true};
    const auto still=book.count(member);
    return still&&!*still?Outcome{Result::no_target,0,true}:Outcome{Result::denied};
}
}

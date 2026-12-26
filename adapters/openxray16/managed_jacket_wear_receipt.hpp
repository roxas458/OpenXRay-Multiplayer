#pragma once
#include "managed_jacket_recipe.hpp"
#include "oxrmp/local_lifetime.hpp"

namespace oxrmp::managed_supply {
class StockRuck;class Handoff;
namespace armor_wear {
// Local, single-owned native receipt. It cannot be constructed from a wire,
// a guessed condition percentage or a profile. Its source transaction and
// actual native child must still live when the custody handoff consumes it.
class Receipt final {
    friend class oxrmp::managed_supply::StockRuck;
    friend class oxrmp::managed_supply::Handoff;
    lifetime::Mark owner_,bag_,child_,transaction_;
    std::uint16_t native_{};
    personal::Item before_,after_;
    bool called_{},consumed_{};
    Receipt(lifetime::Mark owner,lifetime::Mark bag,lifetime::Mark child,lifetime::Mark tx,
            std::uint16_t native,personal::Item before,personal::Item after,bool called)
        :owner_(owner),bag_(bag),child_(child),transaction_(tx),native_(native),before_(before),after_(after),called_(called){}
    bool valid()const noexcept{
        const auto old=personal::condition_float(before_),next=personal::condition_float(after_);
        return !consumed_&&owner_.alive()&&bag_.alive()&&child_.alive()&&transaction_.alive()&&
            !owner_.same(bag_)&&!owner_.same(child_)&&!owner_.same(transaction_)&&!bag_.same(child_)&&!bag_.same(transaction_)&&!child_.same(transaction_)&&
            native_&&native_!=UINT16_MAX&&jacket_recipe::owned_item(before_)&&jacket_recipe::owned_item(after_)&&
            before_.id==after_.id&&old&&next&&*next<=*old&&(called_?after_.condition_bits.has_value():after_==before_);
    }
public:
    Receipt(const Receipt&)=delete;Receipt& operator=(const Receipt&)=delete;
    Receipt(Receipt&& other)noexcept:owner_(other.owner_),bag_(other.bag_),child_(other.child_),transaction_(other.transaction_),
        native_(other.native_),before_(other.before_),after_(other.after_),called_(other.called_),consumed_(other.consumed_){other.consumed_=true;}
    Receipt& operator=(Receipt&&)=delete;
};
}
}

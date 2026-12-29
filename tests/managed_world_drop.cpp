#include "managed_world_drop.hpp"
#include <iostream>
using namespace oxrmp;
namespace w=managed_supply::world_drop;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed world drop "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    w::Journal j;int registry{},entity{},other_registry{},other_entity{};
    lifetime::Owner item,bag,stale;
    const auto now=w::Clock::now();
    const w::Key key{&registry,&entity,73,item.mark(),bag.mark()};
    const w::Key foreign{&other_registry,&other_entity,73,item.mark(),bag.mark()};
    CHECK(j.retirement_activity(bag.mark(),now)==false);
    CHECK(!j.blocked()&&j.begin(key,now)&&j.blocked()&&!j.begin(foreign,now));
    CHECK(j.retirement_activity(bag.mark(),now)==true&&!j.retirement_activity(stale.mark(),now));
    CHECK(!j.retirement_activity(bag.mark(),now+std::chrono::seconds(9))&&j.blocked());
    CHECK(!j.visible(key,now)&&j.pending(key,now)==w::Status::denied);
    // Exact rollback of the initial registry insert must not be confused
    // with destruction of an already adopted ordinary world entity.
    j.removing(&registry,73);CHECK(j.cancel(key)&&!j.blocked());
    CHECK(j.begin(key,now)&&j.adopted(key)&&j.owns_awaiting(key));
    CHECK(j.pending(foreign,now)==w::Status::denied&&!j.visible(foreign,now)&&j.blocked());
    CHECK(j.pending(key,now)==w::Status::pending&&j.visible(key,now)&&!j.blocked()&&!j.visible(key,now));
    // One ordinary CSE/registry incarnation must still be alive when the
    // actual stock online visual path produces its completion receipt.
    CHECK(j.begin(key,now)&&j.adopted(key));
    j.removing(&other_registry,73);CHECK(j.pending(key,now)==w::Status::pending);
    j.removing(&registry,73);CHECK(j.pending(key,now)==w::Status::recovery&&j.blocked()&&!j.visible(key,now));
    CHECK(!j.retirement_activity(bag.mark(),now));
    CHECK(!j.cancel(key)&&!j.begin(key,now));
    j.reset_world();CHECK(!j.blocked());
    CHECK(j.begin(key,now)&&j.adopted(key));
    CHECK(j.pending(key,now+std::chrono::seconds(9))==w::Status::recovery&&j.blocked()&&!j.visible(key,now));
    j.reset_world();CHECK(j.begin(key,now)&&j.adopted(key));
    auto reused=key;reused.birth=stale.mark();
    CHECK(j.pending(reused,now)==w::Status::recovery&&!j.visible(key,now)&&j.blocked());
    j.reset_world();CHECK(j.begin(key,now)&&j.adopted(key));
    j.stock_transition(&registry,73,&other_entity);CHECK(j.pending(key,now)==w::Status::pending);
    j.stock_transition(&registry,73,&entity);CHECK(j.pending(key,now)==w::Status::recovery&&!j.visible(key,now));
    j.reset_world();CHECK(j.begin(key,now)&&j.adopted(key));
    j.registry_gone(&registry);CHECK(j.pending(key,now)==w::Status::recovery&&!j.visible(key,now));
    j.reset_world();CHECK(j.begin(key,now)&&j.adopted(key));
    // A bandage is a different closed native recipe receipt, never a medkit
    // alias, even with the same server ID and pointer.
    auto bandage=key;bandage.kind=personal::Kind::bandage;
    CHECK(w::valid(bandage)&&!w::same(key,bandage)&&!j.visible(bandage,now));
    j.reset_world();CHECK(j.begin(bandage,now)&&j.adopted(bandage)&&!j.visible(key,now)&&j.visible(bandage,now));
    auto antirad=key;antirad.kind=personal::Kind::antirad;
    CHECK(w::valid(antirad)&&w::reviewed_handoff(antirad.kind)&&!w::same(antirad,key)&&!w::same(antirad,bandage));
    CHECK(j.begin(antirad,now)&&j.adopted(antirad)&&!j.visible(bandage,now)&&j.visible(antirad,now));
    for(const auto kind:{personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto food=key;food.kind=kind;
        CHECK(w::food(kind)&&w::valid(food)&&w::reviewed_handoff(kind)&&!w::same(food,key)&&!w::same(food,antirad));
        CHECK(j.begin(food,now)&&j.adopted(food)&&!j.visible(antirad,now)&&j.visible(food,now));
    }
    // Distinct factory public birth cannot be taken by either stock host
    // or NPC while the original private unit is still in escrow. The lock
    // is exact CSE+ID only, and remains across the debit/owner retirement.
    lifetime::Owner private_source,foreign_source;
    auto escrow=key;escrow.birth=private_source.mark();
    CHECK(j.begin(escrow,now)&&j.adopted(escrow));
    CHECK(j.locked_public_take(73,&entity)&&!j.locked_public_take(73,&other_entity)&&!j.locked_public_take(74,&entity));
    CHECK(j.begin_escrow_retirement(escrow,now)&&j.locked_public_take(73,&entity)&&j.blocked());
    CHECK(!j.finish_escrow_retirement(escrow,now)&&!j.visible(escrow,now));
    private_source.retire();
    auto wrong_escrow=escrow;wrong_escrow.birth=foreign_source.mark();foreign_source.retire();
    CHECK(!j.finish_escrow_retirement(wrong_escrow,now)&&j.locked_public_take(73,&entity));
    CHECK(j.finish_escrow_retirement(escrow,now)&&!j.blocked()&&!j.locked_public_take(73,&entity));
    CHECK(!j.finish_escrow_retirement(escrow,now));
    lifetime::Owner broken_source;auto broken=key;broken.birth=broken_source.mark();
    CHECK(j.begin(broken,now)&&j.adopted(broken)&&j.begin_escrow_retirement(broken,now));
    j.stock_transition(&registry,73,&entity);broken_source.retire();
    CHECK(!j.finish_escrow_retirement(broken,now)&&j.locked_public_take(73,&entity)&&j.blocked());
    j.reset_world();CHECK(!j.locked_public_take(73,&entity));
    auto unsafe=key;unsafe.kind=personal::Kind::pm;CHECK(!w::valid(unsafe)&&!w::reviewed_handoff(unsafe.kind)&&!j.begin(unsafe,now));
    CHECK(j.begin(key,now)&&j.adopted(key));
    bag.retire();CHECK(j.pending(key,now)==w::Status::recovery&&!j.visible(key,now)&&j.blocked());
    j.reset_world();CHECK(!j.blocked());
    std::cout<<"MANAGED_WORLD_DROP_JOURNAL_OK pending/fault fences and exact public completion\n";
}

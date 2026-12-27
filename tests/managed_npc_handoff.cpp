#include "managed_world_drop.hpp"
#include <iostream>
using namespace oxrmp;
namespace h=managed_supply::npc_handoff;
namespace w=managed_supply::world_drop;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed NPC handoff "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    h::Journal journal;int scene{},server{},registry{},receiver_go{},receiver_parent{},receiver_cse{},item_cse{},item_go{},other{};
    lifetime::Owner item,bag,other_bag;const auto now=h::Clock::now();
    const h::Receiver npc{&scene,&server,&registry,&receiver_go,&receiver_parent,&receiver_cse,34,8};
    const h::Ticket source{npc,&item_cse,73,item.mark(),bag.mark()};
    const w::Key promoted{&registry,&item_cse,73,item.mark(),bag.mark()};
    const w::Key wrong{&registry,&other,73,item.mark(),bag.mark()};
    CHECK(journal.retirement_activity(bag.mark(),now)==false);
    auto t=journal.begin(source,now);CHECK(t&&journal.blocked()&&!journal.begin(source,now));
    CHECK(journal.retirement_activity(bag.mark(),now)==true&&!journal.retirement_activity(other_bag.mark(),now));
    CHECK(!journal.retirement_activity(bag.mark(),now+std::chrono::seconds(13))&&journal.blocked());
    const auto receipt=h::receipt(*t,promoted);CHECK(!journal.committed(*t,receipt,now));
    CHECK(!journal.taking(*t,wrong,&item_go,now)&&journal.taking(*t,promoted,&item_go,now));
    CHECK(!journal.delivered(*t,&item_go,now)&&!journal.committed(*t,receipt,now));
    CHECK(journal.pending_client(&scene,73)&&!journal.pending_client(&scene,74)&&!journal.pending_client(&other,73));
    CHECK(journal.client_take(*t,&item_go,true,true,now)==h::TakeDecision::allow);
    journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(!journal.delivered(*t,&other,now)&&journal.delivered(*t,&item_go,now)&&journal.blocked());
    auto forged=receipt;forged.npc_entity=&other;CHECK(!journal.committed(*t,forged,now)&&journal.blocked());
    CHECK(journal.committed(*t,receipt,now)&&!journal.blocked()&&!journal.committed(*t,receipt,now));
    auto next=journal.begin(source,now);CHECK(next&&!h::same(*next,*t)&&journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.client_take(*next,&item_go,true,true,now)==h::TakeDecision::allow);
    journal.changing(&scene,73,&item_go,&other);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault&&!journal.delivered(*next,&item_go,now));
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.client_take(*next,&item_go,true,true,now)==h::TakeDecision::allow);
    journal.changing(&scene,73,&item_go,&receiver_parent);journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(journal.phase(*next,now)==h::Journal::Phase::fault&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.client_take(*next,&item_go,true,true,now)==h::TakeDecision::allow);
    journal.changing(&scene,73,&item_go,&receiver_parent);CHECK(journal.delivered(*next,&item_go,now));
    journal.destroying(&scene,npc.id);CHECK(!journal.committed(*next,h::receipt(*next,promoted),now)&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next);journal.removing(&registry,73);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault);
    journal.reset_world();next=journal.begin(source,now);CHECK(next);CHECK(journal.phase(*next,now+std::chrono::seconds(12))==h::Journal::Phase::fault&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next);journal.registry_gone(&registry);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault);
    journal.reset_world();auto bandage=promoted;bandage.kind=personal::Kind::bandage;
    auto bandage_source=source;bandage_source.kind=personal::Kind::bandage;
    next=journal.begin(bandage_source,now);CHECK(next&&!journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.taking(*next,bandage,&item_go,now));CHECK(journal.client_take(*next,&item_go,true,true,now)==h::TakeDecision::allow);journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(journal.delivered(*next,&item_go,now)&&!journal.committed(*next,h::receipt(*next,promoted),now));
    CHECK(journal.committed(*next,h::receipt(*next,bandage),now));
    // A real native take edge is mandatory, not merely a parent pointer.
    next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    journal.changing(&scene,73,&item_go,&receiver_parent);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault);
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.client_take(*next,&other,false,false,now)==h::TakeDecision::fault&&!journal.expected_reject(&scene,73,&receiver_go));
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    // Exact server-attached but locally unlinked item whose original NPC now
    // has a bound callback / cannot take. Only this one native reject can be
    // reconciled as a nonexistent local DropItem; it is NOT quest success.
    CHECK(journal.client_take(*next,&item_go,true,false,now)==h::TakeDecision::reject&&journal.blocked());
    CHECK(!journal.expected_reject(&scene,73,&other)&&!journal.expected_reject(&scene,74,&receiver_go)&&journal.expected_reject(&scene,73,&receiver_go));
    CHECK(!journal.detached_reject(*next,&item_go,false)&&!journal.detached_reject(*next,&other,true));
    CHECK(journal.detached_reject(*next,&item_go,true)&&!journal.detached_reject(*next,&item_go,true));
    CHECK(!journal.expected_reject(&scene,73,&receiver_go)&&!journal.committed(*next,h::receipt(*next,promoted),now)&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));journal.fail();CHECK(!journal.retirement_activity(bag.mark(),now));
    CHECK(journal.client_take(*next,&item_go,true,true,now)==h::TakeDecision::reject&&journal.expected_reject(&scene,73,&receiver_go));
    CHECK(journal.detached_reject(*next,&item_go,true)&&journal.blocked());
    journal.reset_world();
    for(const auto kind:{personal::Kind::antirad,personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto selected=source;selected.kind=kind;
        auto native_key=promoted;native_key.kind=kind;
        auto entry=journal.begin(selected,now);
        CHECK(entry&&!journal.taking(*entry,promoted,&item_go,now));
        CHECK(journal.taking(*entry,native_key,&item_go,now));
        CHECK(!journal.delivered(*entry,&item_go,now));
        CHECK(journal.client_take(*entry,&item_go,true,true,now)==h::TakeDecision::allow);
        journal.changing(&scene,73,&item_go,&receiver_parent);
        CHECK(journal.delivered(*entry,&item_go,now));
        CHECK(!journal.committed(*entry,h::receipt(*entry,promoted),now));
        CHECK(journal.committed(*entry,h::receipt(*entry,native_key),now));
        CHECK(!journal.committed(*entry,h::receipt(*entry,native_key),now));
    }
    for(const auto kind:{personal::Kind::pm,personal::Kind::ammo9x18,personal::Kind::jacket,personal::Kind::echo}){
        auto unsupported=source;unsupported.kind=kind;CHECK(!journal.begin(unsupported,now));
    }
    journal.reset_world();item.retire();CHECK(!journal.begin(source,now));
    std::cout<<"MANAGED_NPC_HANDOFF_OK exact receipt/parent edge/commit fence and refusal/replay\n";
}

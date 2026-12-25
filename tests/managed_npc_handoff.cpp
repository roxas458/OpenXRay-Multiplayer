#include "managed_world_drop.hpp"
#include <iostream>
using namespace oxrmp;
namespace h=managed_supply::npc_handoff;
namespace w=managed_supply::world_drop;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed NPC handoff "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    h::Journal journal;int scene{},server{},registry{},receiver_go{},receiver_parent{},receiver_cse{},item_cse{},item_go{},other{};
    lifetime::Owner item,bag;const auto now=h::Clock::now();
    const h::Receiver npc{&scene,&server,&registry,&receiver_go,&receiver_parent,&receiver_cse,34,8};
    const h::Ticket source{npc,&item_cse,73,item.mark(),bag.mark()};
    const w::Key promoted{&registry,&item_cse,73,item.mark(),bag.mark()};
    const w::Key wrong{&registry,&other,73,item.mark(),bag.mark()};
    auto t=journal.begin(source,now);CHECK(t&&journal.blocked()&&!journal.begin(source,now));
    const auto receipt=h::receipt(*t,promoted);CHECK(!journal.committed(*t,receipt,now));
    CHECK(!journal.taking(*t,wrong,&item_go,now)&&journal.taking(*t,promoted,&item_go,now));
    CHECK(!journal.delivered(*t,&item_go,now)&&!journal.committed(*t,receipt,now));
    journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(!journal.delivered(*t,&other,now)&&journal.delivered(*t,&item_go,now)&&journal.blocked());
    auto forged=receipt;forged.npc_entity=&other;CHECK(!journal.committed(*t,forged,now)&&journal.blocked());
    CHECK(journal.committed(*t,receipt,now)&&!journal.blocked()&&!journal.committed(*t,receipt,now));
    auto next=journal.begin(source,now);CHECK(next&&!h::same(*next,*t)&&journal.taking(*next,promoted,&item_go,now));
    journal.changing(&scene,73,&item_go,&other);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault&&!journal.delivered(*next,&item_go,now));
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    journal.changing(&scene,73,&item_go,&receiver_parent);journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(journal.phase(*next,now)==h::Journal::Phase::fault&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next&&journal.taking(*next,promoted,&item_go,now));
    journal.changing(&scene,73,&item_go,&receiver_parent);CHECK(journal.delivered(*next,&item_go,now));
    journal.destroying(&scene,npc.id);CHECK(!journal.committed(*next,h::receipt(*next,promoted),now)&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next);journal.removing(&registry,73);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault);
    journal.reset_world();next=journal.begin(source,now);CHECK(next);CHECK(journal.phase(*next,now+std::chrono::seconds(12))==h::Journal::Phase::fault&&journal.blocked());
    journal.reset_world();next=journal.begin(source,now);CHECK(next);journal.registry_gone(&registry);CHECK(journal.phase(*next,now)==h::Journal::Phase::fault);
    journal.reset_world();auto bandage=promoted;bandage.kind=personal::Kind::bandage;
    auto bandage_source=source;bandage_source.kind=personal::Kind::bandage;
    next=journal.begin(bandage_source,now);CHECK(next&&!journal.taking(*next,promoted,&item_go,now));
    CHECK(journal.taking(*next,bandage,&item_go,now));journal.changing(&scene,73,&item_go,&receiver_parent);
    CHECK(journal.delivered(*next,&item_go,now)&&!journal.committed(*next,h::receipt(*next,promoted),now));
    CHECK(journal.committed(*next,h::receipt(*next,bandage),now));
    auto other_source=source;other_source.kind=personal::Kind::bread;CHECK(!journal.begin(other_source,now));
    journal.reset_world();item.retire();CHECK(!journal.begin(source,now));
    std::cout<<"MANAGED_NPC_HANDOFF_OK exact receipt/parent edge/commit fence and refusal/replay\n";
}

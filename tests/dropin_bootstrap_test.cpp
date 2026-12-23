#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <iostream>
using namespace oxrmp;
using namespace oxrmp::bootstrap;
#define CHECK(b) do{if(!(b)){std::cerr<<"bootstrap check line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const party_profile::Guid campaign{700,414};
    const party_profile::World world{{11,22},{33,44}};
    Profile z{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"cop-local"),wire_version};
    auto j=z;j.adapter="openxray16:jupiter";
    auto other=z;other.manifest=party_profile::manifest({{11,22},{33,45}},"cop-local");
    auto freeplay=z;freeplay.manifest="cop-local";
    BaselineId base{3,campaign_level_id(z.adapter),213,45012,9};
    Snapshot s;
    s.sky.level=base.level;s.sky.revision=1;s.sky.cycle="rain";s.sky.frame_key={7,8};
    AgentState a;a.id=2;a.section=21;a.level=base.level;a.revision=1;a.health=1000;a.name="Gonta";
    s.agents.push_back(a);
    QuestState q;q.id=81;q.task=4000;q.revision=2;q.phase=QuestPhase::completed;s.quests.push_back(q);
    Host h(1903); Guest g(1903,2);
    CHECK(!h.publish(freeplay,base,s,campaign,Basis::checkpoint_bound)); CHECK(h.publish(z,base,s,campaign,Basis::checkpoint_bound));
    CHECK(!h.offer(2,other,0)&&!h.offer(2,freeplay,0)&&!h.offer(1,z,0));
    // Negotiation can locate the host from a different installed map in the SAME world.
    auto offer=h.offer(2,j,0);CHECK(offer&&!h.ready(2)&&!g.ready());
    // Metadata only: these are lengths of the native [3 x u32 + nonempty RTC] file,
    // never a request to allocate the claimed size. Test both producer and decoder.
    for(const std::uint64_t size:std::array<std::uint64_t,7>{1,12,13,134217740,134217741,UINT64_MAX,0}){
        auto id=base;id.byte_count=size;Host check(1904);const bool valid=size==13||size==134217740;
        CHECK(check.publish(z,id,s,campaign,Basis::checkpoint_bound)==valid);
        Offer changed=*offer;changed.base=id;CHECK(!wire::pack(changed).empty()==valid);
        auto bytes=wire::pack(*offer);CHECK(bytes.size()>60);
        for(unsigned j=0;j<8;++j)bytes[52+j]=static_cast<std::uint8_t>(size>>(j*8));
        CHECK(wire::unpack(bytes.data(),bytes.size()).has_value()==valid);
    }
    CHECK(!g.begin(*offer,other)&&!g.begin(*offer,freeplay)&&g.begin(*offer,j));
    auto apply=[](const Snapshot& book){return book.agents.size()==1&&book.quests.size()==1&&book.sky.cycle=="rain";};
    CHECK(!g.install(z,base,apply));
    auto e=h.next(2),n=h.next(2),t=h.next(2);CHECK(e&&n&&t&&!h.next(2));
    CHECK(!g.receive(*t)&&g.receive(*e)&&!g.receive(*e)); // ordered reliable, late duplicate harmless
    auto mixed=*n;mixed.token.epoch++;CHECK(!g.receive(mixed));CHECK(g.receive(*n));CHECK(!g.install(z,base,apply));
    CHECK(g.receive(*t)&&!g.install(j,base,apply));
    auto wrong=base;++wrong.generation;CHECK(!g.install(z,wrong,apply));CHECK(!g.install(z,base,[](const Snapshot&){return false;}));
    int installs=0;auto ack=g.install(z,base,[&](const Snapshot& book){++installs;return apply(book);});CHECK(ack&&installs==1&&!g.ready());
    auto replay=g.install(z,base,[&](const Snapshot&){++installs;return true;});CHECK(replay&&installs==1);
    auto bad=*ack;bad.checksum^=1;CHECK(!h.accept(2,bad,10)&&!h.accept(3,*ack,10)&&!h.ready(2));
    auto admitted=h.accept(2,*ack,10);CHECK(admitted&&h.ready(2)&&g.confirm(*admitted)&&g.ready());
    CHECK(h.accept(2,*ack,11)&&g.confirm(*admitted)); // reliable retry doesn't apply twice
    h.fence();g.fence();CHECK(!h.ready(2)&&!g.ready()&&!h.offer(2,z,12)&&!g.begin(*offer,z)&&!g.confirm(*admitted));
    // A previously unseen retry ticket from the invalidated baseline is
    // equally stale, even if its serial is newer than the last seen offer.
    auto in_flight=*offer;++in_flight.token.serial;CHECK(!g.begin(in_flight,z));
    CHECK(!h.publish(z,base,s,campaign,Basis::checkpoint_bound));++base.generation;CHECK(h.publish(z,base,s,campaign,Basis::checkpoint_bound));
    auto next=h.offer(2,z,13);CHECK(next&&g.begin(*next,z)&&!g.receive(*e)&&!h.accept(2,*ack,14));
    CHECK(!h.accept(2,Ack{*next,next->checksum},14)); // no host rows sent yet
    // A changed but plausible typed payload cannot be installed or acknowledged.
    e=h.next(2);n=h.next(2);t=h.next(2);CHECK(e&&n&&t);std::get<AgentState>(n->row).name="Another";
    CHECK(g.receive(*e)&&g.receive(*n)&&g.receive(*t)&&!g.install(z,base,apply)&&!g.ready());
    h.leave(2);auto retry=h.offer(2,z,15);CHECK(retry&&g.begin(*retry,z)&&!g.begin(*next,z));
    CHECK(!h.accept(2,*ack,16));h.expire(15+pending_ms);CHECK(!h.next(2)&&!h.ready(2));
    for(std::uint64_t id=2;id<=8;++id)CHECK(h.offer(id,z,150000));
    CHECK(!h.offer(9,z,150000));h.leave(7);CHECK(h.offer(9,z,150000));
    Host malformed(911);auto broken=s;auto alias=a;alias.id+=max_campaign_agents;broken.agents.push_back(alias);
    CHECK(!malformed.publish(z,base,broken,campaign,Basis::checkpoint_bound));broken=s;broken.sky.level++;CHECK(!malformed.publish(z,base,broken,campaign,Basis::checkpoint_bound));
    broken=s;broken.quests.push_back(q);CHECK(!malformed.publish(z,base,broken,campaign,Basis::checkpoint_bound));
    broken=s;broken.agents.resize(max_campaign_agents+1);CHECK(!malformed.publish(z,base,broken,campaign,Basis::checkpoint_bound));
    // Same checkpoint generation numbers are legal in a genuinely new host epoch, never the reverse.
    h.fence();auto newer=base;++newer.epoch;newer.generation=1;CHECK(h.publish(z,newer,s,campaign,Basis::checkpoint_bound));h.fence();CHECK(!h.publish(z,base,s,campaign,Basis::checkpoint_bound));
    // A verified save receipt plus independently sampled newer poses/quest
    // state is never a checkpoint-consistent apply, even through the core.
    Host live(333);Guest observer(333,2);
    CHECK(live.publish(z,base,s,campaign,Basis::live_after_save));auto o=live.offer(2,z,0);
    CHECK(o&&observer.begin(*o,z));while(auto p=live.next(2))CHECK(observer.receive(*p));
    CHECK(observer.complete()&&!observer.install(z,base,apply)&&!live.accept(2,Ack{*o,o->checksum},1));
    // A new connection cannot re-use the old host confirmations or guest identity.
    Guest different_session(999,2),different_peer(1903,3);
    CHECK(!different_session.begin(*offer,z)&&!different_peer.begin(*offer,z));
    std::cout<<"bounded late admission: immutable typed snapshot, host commit, world/level/checkpoint fencing, stale/tampered/partial/reconnect/expiry/Free Play checks OK\n";
}

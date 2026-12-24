#include "oxrmp/endpoint.hpp"
#include "oxrmp/entity_probe_wire.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <limits>
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"entity "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    using namespace entity_probe;
    party_profile::World world{{11,22},{33,44}};party_profile::Guid campaign{700,414};
    Profile z{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"lab"),wire_version};
    const auto level=campaign_level_id(z.adapter);bootstrap::BaselineId base{7,level,821,45000,1};
    Endpoint host,first,late,legacy;std::uint16_t port=38370;
    while(port<38470&&!host.listen_dropin(port,z,0x7654))++port;
    CHECK(port<38470&&host.ready());
    auto wait=[&](auto f,int ms=2200){auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);
        do{host.poll();for(auto* g:{&first,&late,&legacy})g->poll();
            if(f())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }while(std::chrono::steady_clock::now()<until);return false;};
    CHECK(first.connect_dropin(port,z));
    CHECK(!first.subscribe_entity()&&!host.subscribe_entity());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_environment(sky)&&host.publish_agent_scan(true,{}));
    JournalBook b;CHECK(host.observe_journal(b)&&host.publish_dropin(z,campaign,base));
    Source scope{world,campaign,base};Stalker s;s.ordinal=35;s.entity=19;s.spawn=72;s.class_id=123;
    s.graph=9;s.node=254;s.section="stalker_guide";s.level=3;s.values={10,24,71,.125f,.25f,-.2f,.15f,.7f};
    CHECK(host.observe_entity(scope,s)&&!first.observe_entity(scope,s));
    CHECK(wait([&]{return first.dropin_snapshot_complete();})&&!first.entity_view());
    CHECK(legacy.connect_dropin(port,z)&&wait([&]{return legacy.dropin_snapshot_complete();}));
    CHECK(first.subscribe_entity()&&wait([&]{return bool(first.entity_view());}));
    auto shown=*first.entity_view();CHECK(shown.row.ordinal==35&&shown.row.values==s.values&&shown.token==first.dropin_offer()->token);
    CHECK(!legacy.entity_view()&&!first.id()&&!first.is_ready()&&host.sync_members().empty());
    s.values[0]=29.5f;s.values[7]=.3f;
    auto wrong=scope;++wrong.world.graph[0];CHECK(!host.observe_entity(wrong,s));
    wrong=scope;++wrong.base.receipt;CHECK(!host.observe_entity(wrong,s));
    auto other=s;other.ordinal++;CHECK(!host.observe_entity(scope,other));other=s;other.class_id++;CHECK(!host.observe_entity(scope,other));
    other=s;other.values[2]=std::numeric_limits<float>::quiet_NaN();CHECK(!host.observe_entity(scope,other));
    CHECK(host.observe_entity(scope,s)&&wait([&]{return first.entity_view()&&first.entity_view()->row.values==s.values;}));
    CHECK(late.connect_dropin(port,z)&&wait([&]{return late.dropin_snapshot_complete();}));
    CHECK(late.subscribe_entity()&&wait([&]{return late.entity_view()&&late.entity_view()->row.values==s.values;}));
    CHECK(!(late.entity_view()->token==first.entity_view()->token));
    // No OE bytes are handles without the current anchored OB ticket. Replayed
    // births after death and update-before-birth must not create a replacement.
    const auto token=first.entity_view()->token;
    Mirror mirror;Frame create{Op::create,token,2,s},update{Op::update,token,3,s},gone{Op::despawn,token,4,{}};
    gone.row.entity=s.entity;gone.row.ordinal=s.ordinal;
    CHECK(!mirror.apply(token,update)&&mirror.apply(token,create)&&!mirror.apply(token,create));
    CHECK(!mirror.apply(late.entity_view()->token,update));
    auto wrong_id=update;wrong_id.row.ordinal++;CHECK(!mirror.apply(token,wrong_id));CHECK(mirror.apply(token,update));
    CHECK(mirror.apply(token,gone)&&!mirror.view());create.sequence=5;CHECK(!mirror.apply(token,create));
    for(auto frame:{create,update,gone}){
        auto bytes=wire::encode(frame);auto result=wire::decode(bytes.data(),bytes.size());
        CHECK(result&&result->op==frame.op&&result->sequence==frame.sequence&&result->row.ordinal==s.ordinal);
        for(std::size_t n=0;n<bytes.size();++n)CHECK(!wire::decode(bytes.data(),n));
        bytes.push_back(1);CHECK(!wire::decode(bytes.data(),bytes.size()));
    }
    CHECK(!host.retire_entity(scope,s.entity,s.ordinal+1));
    CHECK(host.retire_entity(scope,s.entity,s.ordinal)&&wait([&]{return !first.entity_view()&&!late.entity_view();}));
    CHECK(!host.observe_entity(scope,s)); // one bounded stock lifetime per exact save
    host.fence_dropin();CHECK(wait([&]{return !first.dropin_offer();}));
    ++base.generation;++base.receipt;(void)host.observe_journal(b);CHECK(host.publish_dropin(z,campaign,base));scope.base=base;
    CHECK(host.observe_entity(scope,s)&&wait([&]{return first.dropin_snapshot_complete();}));
    CHECK(!first.entity_view()&&first.subscribe_entity()&&wait([&]{return bool(first.entity_view());}));
    CHECK(!(first.entity_view()->token==token)&&!legacy.entity_view());
    host.dialogue_barrier(true);CHECK(wait([&]{return !first.entity_view()&&!first.dropin_offer();}));
    host.close();CHECK(wait([&]{return !first.active()&&!late.active();}));
    std::cout<<"ONE_NATIVE_ENTITY_ENET_OK: two distinct tickets, legacy observer, latest row, tombstone, epoch fence; no gameplay admission\n";
}

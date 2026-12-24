#include "oxrmp/endpoint.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"preflight "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,22},{33,44}};const party_profile::Guid campaign{700,414};
    Profile z{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"lab"),wire_version};
    auto j=z;j.adapter="openxray16:jupiter";auto other=z;other.manifest=party_profile::manifest({{9,9},{33,44}},"lab");
    Endpoint host,first,late,wrong,ordinary;std::uint16_t port=38150;
    CHECK(!host.listen_dropin(port,z,0)&&!host.listen_dropin(port,z,0x7654,"192.168.1.1")&&!first.connect_dropin(port,z,"10.0.0.9"));
    while(port<38250&&!host.listen_dropin(port,z,0x7654))++port;
    CHECK(port<38250&&host.ready());
    auto wait=[&](auto f,int ms=2200){auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms);
        do{host.poll();for(auto* g:{&first,&late,&wrong,&ordinary})g->poll();
            if(f())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }while(std::chrono::steady_clock::now()<until);return false;};
    const auto level=campaign_level_id(z.adapter);bootstrap::BaselineId id{7,level,821,45000,1};
    CHECK(first.connect_dropin(port,j)&&!first.ready()&&!first.dropin_offer()&&!first.dropin_snapshot_complete());
    CHECK(!host.publish_dropin(z,campaign,id)); // not an empty world: evidence missing
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));
    AgentState a;a.id=2;a.section=21;a.level=level;a.health=1000;a.name="Gonta";CHECK(host.observe_agent(a));
    CHECK(host.publish_agent_scan(true,{{2,AgentLife::alive}}));
    JournalBook b;JournalRow root{{81,90,0},0,QuestPhase::active,true,"Task","Return"};b.rows.push_back(root);
    b.omitted=1;CHECK(host.observe_journal(b)&&!host.publish_dropin(z,campaign,id));b.omitted=0;CHECK(host.observe_journal(b));
    const auto display=host.journal();CHECK(display&&host.campaign_quest_baseline(z,host.ground_generation()));
    host.invalidate_journal_observation();
    CHECK(host.journal()==display&&!host.campaign_quest_baseline(z,host.ground_generation())&&!host.publish_dropin(z,campaign,id));
    CHECK(!host.observe_journal(b)&&host.journal()==display&&host.campaign_quest_baseline(z,host.ground_generation())); // fresh unchanged edition
    CHECK(!host.publish_dropin(other,campaign,id)&&!host.publish_dropin(z,{},id)&&host.publish_dropin(z,campaign,id));
    CHECK(wait([&]{return bool(first.dropin_offer());})&&!first.dropin_snapshot_complete()); // awaiting live host recheck
    CHECK(wait([&]{return first.dropin_snapshot_complete();}));auto old=first.dropin_offer();
    CHECK(old&&old->campaign==campaign&&old->base==id&&old->target.adapter==z.adapter&&old->agents==1&&old->quests==1);
    CHECK(old->basis==bootstrap::Basis::live_after_save);
    CHECK(!first.is_ready()&&!first.id()&&!first.ready()&&host.sync_members().empty()); // private probe isn't an actor
    CHECK(late.connect_dropin(port,z)&&wait([&]{return late.dropin_snapshot_complete();}));
    CHECK(late.dropin_offer()->token.peer!=old->token.peer&&host.sync_members().empty());
    CHECK(wrong.connect_dropin(port,other)&&wait([&]{return !wrong.active();})&&!wrong.is_ready());
    // An ordinary client can't fall back to the old ready handshake against this explicitly selected host.
    CHECK(ordinary.connect(port,z)&&wait([&]{return !ordinary.active();})&&!ordinary.id());
    // A suspended guest cannot make queued keepalives fresh by draining them
    // hours later. Only the server and the other guest are pumped here.
    const auto pause=std::chrono::steady_clock::now()+std::chrono::milliseconds(2750);
    while(std::chrono::steady_clock::now()<pause){host.poll();late.poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    CHECK(!first.dropin_offer());first.poll();CHECK(!first.active()&&!first.dropin_offer());
    CHECK(first.connect_dropin(port,j)&&wait([&]{return first.dropin_snapshot_complete();}));
    CHECK(first.dropin_offer()->token.peer!=old->token.peer);
    CHECK(host.freeze_travel({}));CHECK(wait([&]{return !first.dropin_offer()&&!late.dropin_offer();}));
    CHECK(!host.publish_dropin(z,campaign,id));host.thaw_travel();CHECK(!host.publish_dropin(z,campaign,id)); // ticket cannot reopen old save
    ++id.generation;++id.receipt;
    ++sky.revision;CHECK(host.observe_environment(sky)&&host.publish_agent_scan(true,{{2,AgentLife::alive}}));
    CHECK(!host.publish_dropin(z,campaign,id)); // same-generation display from > probe TTL ago cannot seed a new offer
    CHECK(!host.observe_journal(b)); // observation refreshes without new revision
    CHECK(host.publish_dropin(z,campaign,id)&&wait([&]{return first.dropin_snapshot_complete();}));
    CHECK(first.dropin_offer()->token.serial>old->token.serial&&first.dropin_offer()->base==id);
    host.dialogue_barrier(true);CHECK(wait([&]{return !first.dropin_offer()&&!first.dropin_snapshot_complete();}));
    host.dialogue_barrier(false);CHECK(!first.ready()&&!host.publish_dropin(z,campaign,id)&&host.sync_members().empty());
    host.close();CHECK(wait([&]{return !first.active()&&!late.active();}));
    CHECK(host.listen(port,z)&&host.ready()&&wrong.connect_dropin(port,z)&&wait([&]{return !wrong.active();}));
    CHECK(ordinary.connect(port,z)&&wait([&]{return ordinary.id()!=0;})&&ordinary.ready()&&wait([&]{return host.sync_members().size()==1;}));
    std::cout<<"Drop-in preflight on REAL gameplay endpoints: live target/campaign/epoch, late offers/fences, no simulation or ordinary-handshake downgrade; original campaign unchanged\n";
}

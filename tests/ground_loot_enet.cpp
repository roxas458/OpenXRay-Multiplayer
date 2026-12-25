#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"ground ENet failure line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    using namespace ground_loot;
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"ground"),wire_version};
    Endpoint host,fox,raven;
    std::uint16_t port=38210;while(port<38250&&!host.listen(port,p))++port;
    CHECK(port<38250 && host.ready() && fox.connect(port,p));
    Pose sample{1,{0,0,0},{0,0,1000}};std::uint32_t seq=0;
    auto pump=[&]{
        sample.sequence=++seq;
        host.poll();host.publish(sample);
        for(auto* ep:{&fox,&raven}){
            if(!ep->active())continue;
            for(const auto& m:ep->poll())if(m.kind==Kind::welcome)ep->ready();
            if(ep->is_ready())ep->publish(sample);
        }
    };
    auto wait=[&](auto f,int ms=3200){
        auto end=steady_clock::now()+milliseconds(ms);
        do{pump();if(f())return true;std::this_thread::sleep_for(milliseconds(3));}while(steady_clock::now()<end);
        return false;
    };
    auto view=[&](Endpoint& ep,std::uint64_t owner,const Drop& d){
        auto rows=ep.ground_peers();for(const auto& r:rows)if(r.owner==owner&&r.item==d)return true;return false;
    };
    const Drop a{1,section_id("medkit"),{50,20,30}},b{1,section_id("bandage"),{100,10,140}};
    CHECK(wait([&]{return fox.ground_generation()==1;}));
    CHECK(wait([&]{host.ground_publish({a});fox.ground_publish({b});return view(fox,1,a)&&view(host,fox.id(),b);}));
    CHECK(host.ground_peers().size()==1&&fox.ground_peers().size()==1);
    // Joining after both drops requires no new event from either reporting actor.
    CHECK(raven.connect(port,p));
    CHECK(wait([&]{return view(raven,1,a)&&view(raven,fox.id(),b)&&raven.ground_peers().size()==2;}));
    // Sealing a save pauses dialogue/quest writes, not the existing world.
    // The host and guest keep reading the SAME drop generation throughout.
    AgentState npc{};npc.id=30;npc.section=7;npc.story=9;npc.health=1000;npc.level=campaign_level_id(p.adapter);
    DialogueOffer offer{0,npc.level,30,40,{{51,"Accept"}},"Guide"};
    CHECK(host.observe_agent(npc)&&host.set_dialogue_offer(offer));
    host.dialogue_barrier(true,true);fox.dialogue_barrier(true,true);
    CHECK(!host.set_dialogue_offer(offer)&&!host.dialogue_offer().npc);
    CHECK(host.ground_generation()==1&&fox.ground_generation()==1&&view(fox,1,a)&&view(host,fox.id(),b));
    host.dialogue_barrier(false);fox.dialogue_barrier(false);
    CHECK(host.ground_generation()==1&&view(raven,1,a)&&view(raven,fox.id(),b));
    // Stock take/destroy on owner's instance becomes a full snapshot without that token.
    CHECK(wait([&]{fox.ground_publish({});return !view(host,fox.id(),b)&&!view(raven,fox.id(),b);}));
    CHECK(view(raven,1,a));
    // During a long native frame (e.g. the host leaves a graphics/menu stall),
    // two legitimate 200ms-spaced reliable reports can arrive in one host poll.
    // The final full snapshot withdraws BOTH drops; never keep ghosts solely
    // because a previous report arrived less than 100ms earlier at the server.
    const Drop queued1{2,section_id("bandage"),{30,0,20}},queued2{3,section_id("antirad"),{15,0,15}};
    CHECK(wait([&]{fox.ground_publish({queued1});return view(host,fox.id(),queued1)&&view(raven,fox.id(),queued1);}));
    auto stall_host=[&]{
        const auto end=steady_clock::now()+milliseconds(240);
        while(steady_clock::now()<end){fox.poll();std::this_thread::sleep_for(milliseconds(3));}
    };
    stall_host();CHECK(fox.ground_publish({queued1,queued2}));fox.poll();
    stall_host();CHECK(fox.ground_publish({}));fox.poll();
    // No resubmission or TTL expiry can help this assertion. The actual
    // last report already reached ENet on the guest; resume host polling.
    CHECK(wait([&]{return host.ground_peers().empty()&&raven.ground_peers().size()==1&&view(raven,1,a);},800));
    // Coalescing PUBLICATION may not coalesce away token retirement. Even when
    // the sender follows a withdrawal in the backlog with a replay of the
    // old ID, the host must see the intervening absence and keep it retired.
    const Drop retired{4,section_id("bandage"),{30,0,20}};
    CHECK(wait([&]{fox.ground_publish({retired});return view(host,fox.id(),retired)&&view(raven,fox.id(),retired);}));
    stall_host();CHECK(fox.ground_publish({}));fox.poll();
    stall_host();CHECK(fox.ground_publish({retired}));fox.poll();
    CHECK(wait([&]{return host.ground_peers().empty()&&raven.ground_peers().size()==1&&view(raven,1,a);},800));
    // Queue a valid old generation report, then raise and lower host rollback fence BEFORE servicing the packet.
    const Drop stale{2,section_id("antirad"),{10,0,15}};
    CHECK(wait([&]{return fox.ground_publish({stale});}));
    host.dialogue_barrier(true,true); // an in-progress seal now becomes a death/recovery fence
    CHECK(host.ground_generation()==1);
    host.dialogue_barrier(true);
    CHECK(!host.ground_generation()&&host.ground_peers().empty()&&!host.ground_publish({a}));
    host.dialogue_barrier(false);
    // Host has rotated but NO peer has yet polled. Guest-local recovery may
    // finish before that reliable gate arrives: never expose the old odd epoch.
    fox.dialogue_barrier(true);fox.dialogue_barrier(false);
    CHECK(!fox.ground_generation()&&fox.ground_peers().empty()&&!fox.ground_publish({b}));
    // Another guest remains locally blocked while the fresh host gate AND
    // a new baseline arrive. A later ordered identity update proves receipt.
    raven.dialogue_barrier(true);
    CHECK(wait([&]{return fox.ground_generation()==3;}));
    CHECK(!raven.ground_generation()&&host.ground_peers().empty()&&fox.ground_peers().empty());
    const Drop fresh{1,section_id("conserva"),{30000,30,30}};
    CHECK(wait([&]{host.ground_publish({fresh});return view(fox,1,fresh);}));
    CHECK(host.set_identity({"GateProbe",0}));
    CHECK(wait([&]{auto ids=raven.identities();return ids.count(1)&&ids.at(1).nickname=="GateProbe";}));
    CHECK(!raven.ground_generation()&&raven.ground_peers().empty());
    raven.dialogue_barrier(false);
    CHECK(raven.ground_generation()==3&&view(raven,1,fresh)&&!view(raven,1,a));
    CHECK(wait([&]{host.ground_publish({});return raven.ground_peers().empty()&&fox.ground_peers().empty();}));
    // New native generation can reuse token 1. Views belonging to disconnected peers disappear on every recipient.
    CHECK(wait([&]{fox.ground_publish({b});return view(host,fox.id(),b)&&view(raven,fox.id(),b);}));
    auto old=fox.id();fox.close();CHECK(wait([&]{return !host.identities().count(old)&&!raven.identities().count(old)&&
        host.ground_peers().empty()&&raven.ground_peers().empty();}));
    CHECK(fox.connect(port,p));CHECK(wait([&]{return fox.ground_generation()==3&&fox.id()!=old;}));
    CHECK(fox.ground_peers().empty());
    // After an owner stops sampling, host withdraws visible props without changing any inventory.
    CHECK(wait([&]{fox.ground_publish({b});return view(host,fox.id(),b)&&view(raven,fox.id(),b);}));
    CHECK(wait([&]{return host.ground_peers().empty()&&raven.ground_peers().empty();},7200));
    CHECK(wait([&]{fox.ground_publish({b});return view(host,fox.id(),b)&&view(raven,fox.id(),b);}));
    // A native host can die/lose its local actor while still servicing ENet.
    // Stop only its samples: remote viewers must retire that host drop too.
    const Drop later_host{2,section_id("bread"),{20,0,20}};
    CHECK(wait([&]{host.ground_publish({later_host});fox.ground_publish({b});return view(raven,1,later_host)&&view(raven,fox.id(),b);}));
    CHECK(wait([&]{fox.ground_publish({b});return !view(raven,1,later_host)&&view(raven,fox.id(),b);},7200));
    // Free play remains unmodified.
    host.close();fox.close();raven.close();
    p.manifest="solo";CHECK(host.listen(port,p)&&host.ready());
    CHECK(!host.ground_generation()&&!host.ground_publish({a})&&host.ground_peers().empty());
    std::cout<<"two-way real ENet, late join, withdrawal, old rollback epoch, reconnect, TTL and free play passed\n";
}

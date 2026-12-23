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
    // Stock take/destroy on owner's instance becomes a full snapshot without that token.
    CHECK(wait([&]{fox.ground_publish({});return !view(host,fox.id(),b)&&!view(raven,fox.id(),b);}));
    CHECK(view(raven,1,a));
    // Queue a valid old generation report, then raise and lower host rollback fence BEFORE servicing the packet.
    const Drop stale{2,section_id("antirad"),{10,0,15}};
    CHECK(wait([&]{return fox.ground_publish({stale});}));
    host.dialogue_barrier(true);
    CHECK(!host.ground_generation()&&host.ground_peers().empty()&&!host.ground_publish({a}));
    host.dialogue_barrier(false);
    CHECK(wait([&]{return fox.ground_generation()==3&&raven.ground_generation()==3;}));
    CHECK(host.ground_peers().empty()&&fox.ground_peers().empty()&&raven.ground_peers().empty());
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
    CHECK(wait([&]{host.ground_publish({a});fox.ground_publish({b});return view(raven,1,a)&&view(raven,fox.id(),b);}));
    CHECK(wait([&]{fox.ground_publish({b});return !view(raven,1,a)&&view(raven,fox.id(),b);},7200));
    // Free play remains unmodified.
    host.close();fox.close();raven.close();
    p.manifest="solo";CHECK(host.listen(port,p)&&host.ready());
    CHECK(!host.ground_generation()&&!host.ground_publish({a})&&host.ground_peers().empty());
    std::cout<<"two-way real ENet, late join, withdrawal, old rollback epoch, reconnect, TTL and free play passed\n";
}

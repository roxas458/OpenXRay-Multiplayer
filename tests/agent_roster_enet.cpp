#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"agent roster ENet failure line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"roster"),wire_version};
    const auto level=campaign_level_id(p.adapter);
    Endpoint host,fox,late;
    std::uint16_t port=38370;while(port<38390&&!host.listen(port,p))++port;
    CHECK(port<38390&&host.ready()&&fox.connect(port,p));
    auto wait=[&](auto cond,int timeout=5000){
        const auto until=steady_clock::now()+milliseconds(timeout);
        do{host.poll();for(auto* g:{&fox,&late})if(g->active())for(const auto& m:g->poll())if(m.kind==Kind::welcome)g->ready();
            if(cond())return true;
            std::this_thread::sleep_for(milliseconds(2));
        }while(steady_clock::now()<until);return false;
    };
    agent_roster::List rows;for(unsigned i=1;i<=max_campaign_agents;++i){AgentState a{};a.id=i;a.section=21;a.level=level;a.health=1000;a.story=i;
        CHECK(host.observe_agent(a));rows.emplace_back(i,AgentLife::alive);}
    CHECK(host.publish_agent_scan(true,rows)&&host.agent_scan_verified());
    bool partial=false,leak=false;
    CHECK(wait([&]{const auto n=fox.agent_snapshots().size();if(n>0&&n<max_campaign_agents){partial=true;leak|=fox.agent_scan_verified();}
        return fox.agent_scan_verified();}));
    CHECK(partial&&!leak);CHECK(!fox.publish_agent_scan(true,rows));
    CHECK(late.connect(port,p));CHECK(wait([&]{host.publish_agent_scan(true,rows);return late.agent_scan_verified();}));
    // Receipt is explicitly withdrawn for an over-cap/partial engine scan. No delta is interpreted as retirement.
    CHECK(host.publish_agent_scan(false,{}));CHECK(!host.agent_scan_verified());
    CHECK(wait([&]{return !fox.agent_scan_verified()&&!late.agent_scan_verified();}));
    CHECK(fox.agent_snapshots().size()==max_campaign_agents);
    // Mismatched status vs local metadata remains incomplete even if caller says complete.
    rows[0].second=AgentLife::dead;CHECK(host.publish_agent_scan(true,rows));CHECK(!host.agent_scan_verified());
    AgentState dead{};dead.level=level;dead.id=1;dead.section=21;dead.story=1;dead.life=AgentLife::dead;
    CHECK(host.observe_agent(dead));CHECK(host.publish_agent_scan(true,rows));
    CHECK(wait([&]{return fox.agent_scan_verified()&&late.agent_scan_verified();}));
    host.dialogue_barrier(true,true);CHECK(host.agent_scan_verified());host.dialogue_barrier(true);
    fox.dialogue_barrier(true);fox.dialogue_barrier(false);CHECK(!fox.agent_scan_verified());host.dialogue_barrier(false);
    CHECK(wait([&]{return late.ground_generation()==3&&fox.ground_generation()==3;}));
    CHECK(!late.agent_scan_verified()&&!fox.agent_scan_verified()&&!host.agent_scan_verified());
    CHECK(host.publish_agent_scan(true,rows));CHECK(wait([&]{return late.agent_scan_verified()&&fox.agent_scan_verified();}));
    CHECK(wait([&]{return !late.agent_scan_verified()&&!host.agent_scan_verified()&&!fox.agent_scan_verified();},4200));
    CHECK(host.publish_agent_scan(true,rows));CHECK(wait([&]{return late.agent_scan_verified()&&fox.agent_scan_verified();}));
    fox.close();CHECK(!fox.agent_scan_verified());CHECK(fox.connect(port,p));CHECK(wait([&]{host.publish_agent_scan(true,rows);return fox.agent_scan_verified();}));
    host.close();fox.close();late.close();p.manifest="solo";CHECK(host.listen(port,p)&&host.ready());
    CHECK(!host.publish_agent_scan(true,{})&&!host.agent_scan_verified());
    std::cout<<"512 online identities, refused partial replay, two guests, rollback epochs, scan expiry and Free Play passed\n";
}

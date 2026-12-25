#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::string("campaign reconnect line ")+std::to_string(__LINE__)+": " #x); }while(false)

int main() try {
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",
        party_profile::manifest({{19,23},{29,31}},"incarnation-reconnect"),wire_version};
    Endpoint host, resident, returning, dropin;
    std::uint16_t port=42700;
    while(port<42775&&!host.listen(port,profile))++port;
    CHECK(port<42775&&host.ready()&&host.ground_generation());
    const auto connect=[&](Endpoint& e){return e.connect(port,profile,"127.0.0.1");};
    CHECK(connect(resident)&&connect(returning));
    AgentState row; row.id=10;row.section=7;row.story=42;row.level=campaign_level_id(profile.adapter);
    row.position={300,120,-100};row.yaw=17500;row.health=900;row.name="Former guide";
    JournalBook book;book.rows.push_back({{7,2000,0},0,QuestPhase::active,true,"Meet the guide","At the door"});
    CHECK(host.observe_agent(row)&&host.observe_journal(book));
    bool collect=true;std::uint64_t left=0;
    Clock::time_point next{};
    auto tick=[&]{
        const auto now=Clock::now();
        if(collect&&now>=next){CHECK(!host.observe_agent(row));next=now+100ms;}
        CHECK(!host.observe_journal(book));
        for(const auto& e:host.poll())if(e.kind==Kind::left)left=e.id;
        for(auto* ep:{&resident,&returning,&dropin}) {
            if(!ep->active())continue;
            for(const auto& e:ep->poll()){
                CHECK(e.kind!=Kind::reject);
                if(e.kind==Kind::welcome)CHECK(ep->ready());
            }
        }
        std::this_thread::sleep_for(2ms);
    };
    auto wait=[&](auto condition){auto end=Clock::now()+4s;do{tick();if(condition())return true;}while(Clock::now()<end);return false;};
    auto exact=[&](const std::vector<AgentState>& rows){
        return rows.size()==1&&rows[0].id==row.id&&rows[0].name==row.name&&rows[0].health==row.health&&
            rows[0].kind==row.kind&&rows[0].section==row.section&&rows[0].story==row.story&&rows[0].level==row.level&&
            rows[0].revision==1&&rows[0].life==AgentLife::alive&&rows[0].position==row.position&&rows[0].yaw==row.yaw;
    };
    auto journal=[&](const Endpoint& e){auto j=e.journal();return j&&j->rows==book.rows;};
    CHECK(wait([&]{return exact(resident.agent_presentations())&&exact(returning.agent_presentations())&&journal(returning);}));
    const auto previous=returning.id();CHECK(previous);
    returning.close();
    CHECK(!returning.journal()&&returning.agent_snapshots().empty()&&returning.agent_presentations().empty());
    CHECK(wait([&]{return left==previous;}));
    // Only host callbacks change this world while one player is absent. Same
    // slot and revision as the previous identity; not the same incarnation.
    auto retired=row;retired.life=AgentLife::retired;retired.health=0;
    CHECK(host.observe_agent(retired));
    row.id+=max_campaign_agents;row.story=51;row.name="New scout";row.position={-400,30,200};
    row.yaw=-13500;row.section=8;row.health=700;
    CHECK(host.observe_agent(row));collect=false;
    book.rows[0].phase=QuestPhase::completed;book.rows[0].selected=false;
    book.rows.push_back({{8,2100,0},0,QuestPhase::active,true,"Return to camp","Meet the scout"});
    CHECK(host.observe_journal(book));
    CHECK(wait([&]{return exact(resident.agent_presentations())&&journal(resident);}));
    // flush_movement never treats a host observation older than 500 ms as a
    // new motion sample for Ready peers. A retained reliable snapshot is fine.
    const auto quiet=Clock::now()+650ms;while(Clock::now()<quiet)tick();
    CHECK(connect(returning)&&connect(dropin));
    CHECK(wait([&]{
        for(auto* e:{&returning,&dropin}){
            const auto snapshots=e->agent_snapshots();
            CHECK(snapshots.empty()||exact(snapshots));
            CHECK(e->agent_presentations().empty());
        }
        return exact(returning.agent_snapshots())&&exact(dropin.agent_snapshots())&&journal(returning)&&journal(dropin);
    }));
    CHECK(returning.id()!=previous&&returning.id()!=dropin.id());
    const auto stable=Clock::now()+300ms;while(Clock::now()<stable) {
        tick();CHECK(returning.agent_presentations().empty()&&dropin.agent_presentations().empty());
    }
    collect=true;
    CHECK(wait([&]{return exact(returning.agent_presentations())&&exact(dropin.agent_presentations())&&exact(resident.agent_presentations());}));
    for(auto* e:{&resident,&returning,&dropin})CHECK(journal(*e)&&e->ground_generation()==host.ground_generation());
    std::cout<<"campaign reconnect + late join: retired NPC and old journal stay gone; current host task chain and fresh scout converge on all three peers\n";
    return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

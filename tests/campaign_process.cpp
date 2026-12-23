#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace oxrmp;
namespace fs=std::filesystem;
int main(int argc,char** argv) {
    if(argc!=4) return 1;
    const std::string role=argv[1]; const bool host=role=="host", late=role=="late", returning=role=="first";
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const fs::path dir=argv[3];
    auto seen=[&](std::string s) {return fs::exists(dir/s);};
    auto mark=[&](std::string s) {std::ofstream f(dir/s);if(!f) throw std::runtime_error(s);};
    auto all=[&](const std::string& stage) {return seen("first."+stage)&&seen("second."+stage)&&seen("late."+stage);};
    Profile p{Game::call_of_pripyat,"openxray16:zaton","campaign-process",wire_version};
    AgentState a;a.id=1000;a.section=7;a.level=campaign_level_id(p.adapter);a.health=900;a.story=42;
    QuestState q; q.id=800;q.task=81;q.objectives={QuestPhase::active,QuestPhase::active};
    Endpoint ep; bool opening=true,v2=false,departed=false,rejoined=false,next=false;
    std::uint64_t initial=0; unsigned frames=0;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
    while(std::chrono::steady_clock::now()<deadline) {
        if(++frames>10000) return 2;
        if(!next && seen("reload")) {
            ep.close(); if(!ep.agent_snapshots().empty() || !ep.quest_snapshots().empty()) return 3;
            next=true; opening=true; p.adapter="openxray16:jupiter"; a.level=campaign_level_id(p.adapter);
        }
        // No client attempts a connect to a stale host while it changes maps.
        if(opening && (!late || seen("updated")) && (!departed || seen("client-left")) && (!next || host || seen("new-host"))) {
            if(host) {
                if(!ep.listen(port,p) || !ep.ready()) return 4;
                if(next) {
                    a.id=77; a.section=99; a.health=1000; a.story=UINT32_MAX;
                    if(!ep.observe_agent(a))return 5;
                    mark("new-host");
                } else {
                    for(unsigned i=0;i<80;i++) {
                        auto s=a;s.id+=i;s.kind=i%2?AgentKind::mutant:AgentKind::stalker;
                        s.position={static_cast<int>(i),200,-300}; if(!ep.observe_agent(s))return 6;
                    }
                    for(unsigned i=0;i<20;i++) {auto t=q;t.id+=i;if(!ep.observe_quest(t))return 7;}
                    if(!ep.register_world_object(666,ObjectKind::door,a.position,false,false,false))return 8;
                }
            } else if(!ep.connect(port,p)) return 9;
            opening=false;
        }
        if(!opening) {
            for(const auto& m:ep.poll()) {
                if(!host && m.kind==Kind::welcome) {if(!ep.ready())return 10;}
                if(host && departed==false && m.kind==Kind::left && seen("first.leaving")) mark("client-left");
            }
        }
        if(!host && !initial && ep.is_ready()) initial=ep.id();
        if(host && !next && !v2 && seen("first.seed") && seen("second.seed")) {
            // Same two records update frequently. The final state, not the
            // operation count, is what a late joiner and a slow peer must see.
            for(int i=1;i<=38;i++){auto s=a;s.position={1000+i,0,0};if(!ep.observe_agent(s))return 11;}
            auto dead=a;dead.id++;dead.kind=AgentKind::mutant;dead.life=AgentLife::dead;dead.health=0;
            if(!ep.observe_agent(dead)) return 12;
            auto retired=a;retired.id+=2;retired.life=AgentLife::retired;retired.health=0;
            if(!ep.observe_agent(retired))return 13;
            // Simulate turnover faster than one transport flush: the same
            // stream slot cycles repeatedly before its next reliable batch.
            auto churn=a; churn.id+=79;churn.kind=AgentKind::mutant;
            for(unsigned generation=0;generation<8;++generation){
                churn.life=AgentLife::retired;churn.health=0;
                if(!ep.observe_agent(churn))return 23;
                churn.id+=max_campaign_agents;churn.life=AgentLife::alive;
                churn.health=800;churn.position={int(generation+1)*100,0,500};
                if(!ep.observe_agent(churn))return 24;
            }
            auto advanced=q;advanced.objectives[0]=QuestPhase::completed;if(!ep.observe_quest(advanced))return 14;
            auto finished=q;finished.id++;finished.phase=QuestPhase::failed;if(!ep.observe_quest(finished))return 15;
            if(!ep.observe_world_object(666,true,false))return 16;
            v2=true;mark("updated");
        }
        if(!host && ep.is_ready() && !next) {
            auto agents=ep.agent_snapshots();auto quests=ep.quest_snapshots();
            // The public bridge cannot make a guest the source of world truth.
            if(ep.observe_agent(a)||ep.observe_quest(q))return 17;
            if(agents.size()==80 && quests.size()==20 && ep.world_object(666)) {
                if(agents[0].id!=1000 || quests[0].id!=800 || quests[0].task!=q.task) return 18;
                if(!late && !seen(role+".seed")) {
                    if(agents[0].revision!=1 || quests[0].revision!=1) return 19;
                    mark(role+".seed");
                }
                if(agents[0].revision==39 && agents[0].position[0]==1038 && agents[1].life==AgentLife::dead &&
                   agents[2].life==AgentLife::retired && agents.back().id==a.id+79+8*max_campaign_agents &&
                   agents.back().life==AgentLife::alive && agents.back().position[0]==800 && quests[0].objectives[0]==QuestPhase::completed &&
                   quests[1].phase==QuestPhase::failed && ep.world_object(666)->open) {
                    if(!seen(role+".updated")) mark(role+".updated");
                    if(returning && departed && ep.id()!=initial && !rejoined) {
                        rejoined=true;mark("first.rejoined");
                    }
                }
            }
        }
        if(returning && !next && !departed && all("updated")) {
            mark("first.leaving");ep.close();if(!ep.agent_snapshots().empty()||!ep.quest_snapshots().empty())return 20;
            departed=true;opening=true;
        }
        if(host && !next && seen("first.rejoined")) mark("reload");
        if(!host && next && ep.is_ready()) {
            auto agents=ep.agent_snapshots();if(!ep.quest_snapshots().empty() || ep.world_object(666))return 21;
            if(agents.size()==1 && agents[0].id==77 && agents[0].revision==1 && agents[0].level==a.level && !seen(role+".done"))
                mark(role+".done");
        }
        if(next && all("done")) {
            ep.close();std::cout<<"campaign OK: "<<role<<'\n';return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    std::cerr<<role<<" timed out; next="<<next<<" departed="<<departed<<" ready="<<ep.is_ready()<<"\n";return 22;
}

#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main(int argc,char** argv) try {
    if(argc!=5)return 1;
    const int count=std::stoi(argv[4]);if(count!=4 && count!=8)return 1;
    const int role=std::stoi(argv[1]);const bool host=role==0;auto port=std::uint16_t(std::stoul(argv[2]));
    const fs::path d=argv[3];auto mark=[&](std::string name){std::ofstream f(d/name);REQUIRE(bool(f));};
    auto has=[&](std::string name){return fs::exists(d/name);};
    auto everyone=[&](const std::string& kind,int first){for(int i=first;i<count;++i)if(!has(kind+std::to_string(i)))return false;return true;};
    Endpoint ep;Profile p{Game::call_of_pripyat,"openxray16:zaton","motion-test",wire_version};
    const auto level=campaign_level_id(p.adapter);
    REQUIRE(host?ep.listen(port,p):ep.connect(port,p));if(host) REQUIRE(ep.ready());
    Replicas reps;std::uint32_t seq=0;auto last=Clock::time_point{},until=Clock::now()+std::chrono::seconds(20);
    int steps=0,seen_live=0;unsigned actions=0;bool started=false,done=false;
    while(Clock::now()<until){const auto now=Clock::now();const auto time=std::chrono::duration<double>(now.time_since_epoch()).count();
        for(const auto& m:ep.poll()){if(m.kind==Kind::welcome)REQUIRE(ep.ready());
            if(m.id!=ep.id())reps.apply(m,time);
            if(!host&&m.kind==Kind::action&&m.id==1&&m.action.motion==Motion::jump)++actions;
        }
        if(ep.is_ready()&&now-last>=std::chrono::milliseconds(52)){
            Pose pos;pos.look={0,0,1000};pos.sequence=++seq;pos.position={std::min(steps,50)*13,0,role*125};
            REQUIRE(ep.publish(pos));last=Clock::now();
            if(started&&steps<=50){++steps;
                if(host){
                    for(int i=0;i<24;++i){AgentState a;a.id=i+10;a.section=7;a.story=i;a.level=level;a.health=1000;
                        a.kind=i%2?AgentKind::mutant:AgentKind::stalker;a.position={steps*13+i*5,0,0};a.yaw=std::int16_t(steps*99);
                        a.name=i%2?"Fang":(i==0&&steps>=35?"Guide Two":"Guide");ep.observe_agent(a);}
                    if(steps==12)REQUIRE(ep.publish_action({1,Motion::jump}));
                    if(steps==30){QuestState q;q.id=7;q.task=8;REQUIRE(ep.observe_quest(q));}
                    if(steps==40)mark("withhold-final-motion");
                    if(steps==51) mark("end_motion");
                }
            }
        }
        if(ep.is_ready()&&reps.visible(time).size()==static_cast<std::size_t>(count-1)&&!has("ready"+std::to_string(role)))mark("ready"+std::to_string(role));
        if(!started && everyone("ready",0))started=true;
        if(!host && started){
            auto view=ep.agent_presentations();if(view.size()==24 && view[0].position[0]>25 && view[0].position[0]<610)++seen_live;
            if(has("end_motion") && seen_live>=10&&actions==1 && ep.quest_snapshots().size()==1) {
                auto a=ep.agent_snapshots();bool ok=a.size()==24;
                for(auto& row:a)ok=ok&&row.revision==51&&row.position[0]==51*13+int(row.id-10)*5&&row.name==((row.id-10)%2?"Fang":(row.id==10?"Guide Two":"Guide"));
                if(ok&&!done){mark("done"+std::to_string(role));done=true;}
            }
        }
        if(everyone("done",1)){std::cout<<"MOTION_PROCESS_OK "<<role<<" presentation_frames="<<seen_live<<"\n";return 0;}
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    std::cerr<<"role="<<role<<" steps="<<steps<<" live="<<seen_live<<" actions="<<actions<<" rows="<<ep.agent_snapshots().size()<<"\n";return 2;
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}

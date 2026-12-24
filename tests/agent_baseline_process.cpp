#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("agent baseline process line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main(int argc,char** argv)try{
    CHECK(argc==5);const bool host=std::string(argv[1])=="host",stale=std::string(argv[4])=="stale";
    const auto port=std::uint16_t(std::stoul(argv[2]));const fs::path dir=argv[3];
    const auto mark=[&](const char* n){std::ofstream f(dir/n);CHECK(bool(f));};
    const auto has=[&](const char* n){return fs::exists(dir/n);};
    Endpoint ep;Profile p{Game::call_of_pripyat,"openxray16:zaton","baseline-order",wire_version};
    CHECK(host?ep.listen(port,p):ep.connect(port,p));if(host)CHECK(ep.ready());
    bool started=false,exact=false,seen=false;unsigned count=0;
    auto began=Clock::time_point{},next=Clock::time_point{},ended=Clock::time_point{};
    const auto until=Clock::now()+std::chrono::seconds(11);
    while(Clock::now()<until){
        const auto now=Clock::now();
        for(const auto& e:ep.poll()){
            CHECK(e.kind!=Kind::reject);
            if(!host&&e.kind==Kind::welcome)CHECK(ep.ready());
            if(host&&e.kind==Kind::ready&&e.id!=1)started=true;
        }
        if(host&&started&&count<7&&(next==Clock::time_point{}||now>=next)){
            if(!count)began=now;
            ++count;AgentState a;a.id=10;a.section=7;a.story=42;a.level=campaign_level_id(p.adapter);a.health=1000;
            a.position={int(count)*20,0,0};a.yaw=std::int16_t(count*100);a.name="Guide";
            CHECK(ep.observe_agent(a));next=now+std::chrono::milliseconds(65);
            if(count==7){mark("capture-ended");ended=now;}
        }
        if(!host){
            if(has("capture-ended")&&ended==Clock::time_point{})ended=now;
            const auto cache=ep.agent_snapshots(),view=ep.agent_presentations();
            // Receiving motion ahead of reliable semantics cannot create ANY
            // cached or visible actor. Only an exact alive authoritative row
            // can expose a genuinely received, still-fresh native sample.
            if(cache.empty())CHECK(view.empty());
            if(!view.empty()){
                CHECK(view.size()==1&&view[0].id==10&&view[0].name=="Guide"&&view[0].life==AgentLife::alive);
                CHECK(!stale);seen=true;
                if(view[0].revision==7&&view[0].position[0]==140&&view[0].yaw==700)exact=true;
            }
            // The receiver's original motion arrival time, never baseline
            // release time, owns visibility expiry. The test proxy delivers
            // no motion after it releases the reliable baseline; its last
            // genuine motion was <=250ms after capture ended.
            if(ended!=Clock::time_point{}&&now-ended>=std::chrono::milliseconds(stale?3200:2350)&&
               cache.size()==1&&cache[0].revision==7){
                CHECK(view.empty());CHECK(stale?(!seen&&!exact):(seen&&exact));
                mark("guest-done");std::cout<<"AGENT_BASELINE_GUEST_OK "<<(stale?"stale":"fresh")<<"\n";return 0;
            }
        }else if(has("guest-done")){CHECK(count==7&&began!=Clock::time_point{});std::cout<<"AGENT_BASELINE_HOST_OK\n";return 0;}
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    std::cerr<<"timeout host="<<host<<" capture="<<count<<" cached="<<ep.agent_snapshots().size()<<" visible="<<ep.agent_presentations().size()<<" seen="<<seen<<" exact="<<exact<<"\n";
    return 2;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}

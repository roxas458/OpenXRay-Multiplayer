#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <string>
using namespace oxrmp;
int main(int argc,char** argv) {
    if(argc!=3) return 1;
    const std::string role=argv[1];
    if(role!="host" && role!="client") return 2;
    unsigned long port=0;
    try { port=std::stoul(argv[2]); } catch(...) {return 2;}
    if(port==0 || port>65535) return 2;
    bool host=role=="host";
    Profile p{Game::call_of_pripyat,"openxray16:smoke","test",wire_version};
    Endpoint ep;
    if(!(host?ep.listen(static_cast<std::uint16_t>(port),p):ep.connect(static_cast<std::uint16_t>(port),p))) return 3;
    if(host) { if(!ep.ready()) return 4; std::cout<<"LISTENING"<<std::endl; }
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    auto last=start-std::chrono::seconds(1);
    Replicas peers;
    std::uint32_t seq=0;
    bool saw=false, sent=false;
    auto saw_time=start;
    while(Clock::now()-start<std::chrono::seconds(10)) {
        const auto now=Clock::now();
        const double seconds=std::chrono::duration<double>(now-start).count();
        for(const auto& m:ep.poll()) {
            if(m.kind==Kind::welcome) { if(!ep.ready()) return 5; }
            if(m.kind==Kind::reject) return 6;
            if(m.id!=ep.id()) peers.apply(m,seconds);
        }
        if(!ep.active()) return saw && sent?0:7;
        if(ep.id() && now-last>=std::chrono::milliseconds(80)) {
            Pose p{seq+1,{host?100:200,0,static_cast<std::int32_t>(seq)},{0,0,1000},1,static_cast<std::int16_t>(host?9000:-9000),host?Motion::run:Motion::crouch_walk,Direction::left};
            if(ep.publish(p)) { ++seq; last=now; sent=true; }
        }
        for(const auto& [id,s]:peers.visible(seconds)) {
            if((host && id>1 && s.position[0]>1.9f && s.position[0]<2.1f && s.motion==Motion::crouch_walk && s.direction==Direction::left && s.body_yaw<-1.5f) ||
               (!host && id==1 && s.position[0]>0.9f && s.position[0]<1.1f && s.motion==Motion::run && s.direction==Direction::left && s.body_yaw>1.5f)) {
                if(!saw) { saw=true; saw_time=now; std::cout<<"REMOTE_POSE_OK"<<std::endl; }
            }
        }
        if(saw && sent && now-saw_time>=std::chrono::milliseconds(600)) {
            std::cout<<"SMOKE_OK"<<std::endl; return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return 8;
}

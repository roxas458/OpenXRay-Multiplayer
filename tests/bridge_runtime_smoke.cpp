#include "bridge.hpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <string>
using namespace oxrmp;
int main(int argc,char** argv) {
    if(argc!=2) return 1;
    const bool host=std::string(argv[1])=="host";
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    const float p[]={host?1.f:2.f,0.f,3.f}, look[]={0.f,0.f,1.f};
    bool received=false, recovered=false, paused=false;
    std::uint64_t initial_epoch=0;
    auto log=[](const char* s){ std::cout<<s<<std::endl; };
    while(Clock::now()-start<std::chrono::seconds(10)) {
        const auto elapsed=Clock::now()-start;
        const bool missing=host && elapsed>=std::chrono::seconds(1) && elapsed<std::chrono::seconds(2);
        native::tick(log,"smoke",missing?nullptr:p,missing?nullptr:look,0.f,1.f,Motion::idle,Direction::forward,false,"actors\\test",Equipment{},1.f);
        if(!initial_epoch && native::session_ready()) initial_epoch=native::connection_epoch();
        if(initial_epoch && initial_epoch!=native::connection_epoch()) { native::stop(); return 2; }
        if(missing && native::session_ready()) paused=true;
        for(const auto& v:native::visible()) {
            const bool correct=host?(v.id>1 && v.position[0]>1.9f && v.position[0]<2.1f):(v.id==1 && v.position[0]>0.9f && v.position[0]<1.1f);
            if(correct) {
                received=true;
                if(elapsed>=std::chrono::seconds(3)) recovered=true;
            }
        }
        if(received && recovered && (!host || paused) && elapsed>=std::chrono::seconds(host?5:4)) {
            std::cout<<"BRIDGE_RUNTIME_OK"<<std::endl;
            native::stop(); return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    native::stop(); return 3;
}

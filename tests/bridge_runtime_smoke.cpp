#include "bridge.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;

// Marker files coordinate independent processes; no assumptions about startup
// order, sleeps for packet delivery, ephemeral player ID or frame cadence.
int main(int argc,char** argv) {
    if(argc!=3) return 1;
    const std::string role=argv[1];
    const bool host=role=="host", rejoining=role=="guest2";
    if(!host && !rejoining && role!="guest1") return 1;
    const int self=host?1:(rejoining?3:2);
    const fs::path dir=argv[2];
    auto marked=[&](const std::string& flag) { return fs::exists(dir/flag); };
    auto mark=[&](const std::string& flag) {
        std::ofstream out(dir/flag); if(!out) throw std::runtime_error("cannot write smoke marker");
    };
    auto all=[&](const std::string& phase) {
        return marked("host."+phase) && marked("guest1."+phase) && marked("guest2."+phase);
    };
    const float p[]={float(self),0.f,3.f}, look[]={0.f,0.f,1.f};
    using Clock=std::chrono::steady_clock;
    const auto deadline=Clock::now()+std::chrono::seconds(19);
    std::uint64_t initial_epoch=0, previous_guest=0;
    bool initial=false, signalled_hidden=false, resumed=false, dropped=false, cleared=false, done=false;
    auto log=[](const char* s){ std::cout<<s<<'\n'; };
    while(Clock::now()<deadline) {
        if(host && !marked("pause") && all("initial")) mark("pause");
        if(host && !marked("resume") && marked("guest1.hidden") && marked("guest2.hidden")) mark("resume");
        bool paused=host && marked("pause") && !marked("resume");
        if(rejoining && !dropped && all("resumed")) {
            native::stop(); dropped=true; mark("guest2.left");
        }
        // Observe removal on both remaining machines before reusing this game process.
        if(!dropped || (marked("host.clear") && marked("guest1.clear")))
            native::tick(log,"smoke",paused?nullptr:p,paused?nullptr:look,0.f,1.f,Motion::idle,
                         Direction::forward,false,"actors\\test",Equipment{},1.f);
        // Keep servicing other processes after reaching the final barrier. A
        // host which already observed all .done flags may now close normally.
        if(done) {
            if(all("done")) {
                std::cout<<"BRIDGE_RUNTIME_OK "<<role<<std::endl; native::stop(); return 0;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
            continue;
        }
        if(!initial_epoch && native::session_ready()) initial_epoch=native::connection_epoch();
        if(initial_epoch && !dropped && initial_epoch!=native::connection_epoch()) return 2;
        auto visible=native::visible();
        std::array<std::uint64_t,4> remote{};
        for(const auto& v:visible) {
            const int slot=int(std::lround(v.position[0]));
            if(slot<1 || slot>3 || slot==self || remote[slot] || std::abs(v.position[0]-slot)>0.01f ||
               std::abs(v.position[2]-3.f)>0.01f || (slot==1)!=(v.id==1)) return 3;
            remote[slot]=v.id;
        }
        if(!initial && visible.size()==2 && native::session_ready()) {
            previous_guest=remote[3]; initial=true; mark(role+".initial");
        }
        // Beyond the normal 2 s pose expiry, a missing host actor disappears,
        // but the guests must continue relaying poses through this exact session.
        if(!host && initial && !signalled_hidden && marked("pause") && !marked("resume") &&
           !remote[1] && remote[5-self] && native::session_ready()) {
            signalled_hidden=true; mark(role+".hidden");
        }
        if(!resumed && marked("resume") && visible.size()==2 && native::session_ready()) {
            resumed=true; mark(role+".resumed");
        }
        if(!rejoining && !cleared && marked("guest2.left") && !remote[3] && visible.size()==1) {
            cleared=true; mark(role+".clear");
        }
        if(!done && visible.size()==2 && native::session_ready() &&
           (rejoining ? dropped && native::connection_epoch()!=initial_epoch : cleared && remote[3]!=previous_guest)) {
            done=true; mark(role+".done");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    std::cerr<<role<<" barrier timeout: initial="<<initial<<" hidden="<<signalled_hidden
             <<" resumed="<<resumed<<" dropped="<<dropped<<" cleared="<<cleared<<" done="<<done<<'\n';
    native::stop(); return 4;
}

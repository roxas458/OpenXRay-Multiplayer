#include "oxrmp/endpoint.hpp"
#include "companion_stock_fixture.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define REQUIRE(c) do{if(!(c))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#c);}while(false)
struct Signals{
    fs::path d;
    bool has(const std::string& n)const{return fs::exists(d/n);}
    void mark(const std::string& n,std::uint64_t v=1)const{
        const auto tmp=d/(n+".tmp");{std::ofstream f(tmp);f<<v;REQUIRE(f.good());}fs::rename(tmp,d/n);
    }
    std::uint64_t value(const std::string& n)const{std::uint64_t id{};std::ifstream(d/n)>>id;return id;}
};
template<class F> void wait(F fn,const char* label){auto end=Clock::now()+std::chrono::seconds(6);
    do{if(fn())return;std::this_thread::sleep_for(std::chrono::milliseconds(2));}while(Clock::now()<end);
    throw std::runtime_error(std::string("wait: ")+label);}
constexpr companion_input::Move fox_motion{85,0,12000,60},raven_motion{-50,50,-4000,-500};
int main(int argc,char** argv)try{
    REQUIRE(argc==4);
    const int role=std::stoi(argv[1]);const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const Signals files{argv[3]};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"input"),wire_version};
    Endpoint ep;
    if(role!=0){
        REQUIRE(role==1||role==2);
        const auto name=role==1?"fox":"raven";const auto axes=role==1?fox_motion:raven_motion;
        bool rebound=false;
        for(;;){
            REQUIRE(ep.connect(port,profile));
            wait([&]{for(auto& m:ep.poll())if(m.kind==Kind::welcome)REQUIRE(ep.ready());return bool(ep.ground_generation());},"ready");
            REQUIRE(!ep.enable_control_host(55)&&!ep.has_control()&&!ep.submit_control(axes)&&!ep.submit_use());
            REQUIRE(ep.request_control());files.mark(std::string(name)+(rebound?"-reconnected":"-joined"),ep.id());
            bool used=false;auto sent=Clock::time_point{};auto until=Clock::now()+std::chrono::seconds(15);
            while(Clock::now()<until&&!files.has("done")){
                ep.poll();
                if(role==1&&!rebound&&files.has("reconnect")){ep.close();rebound=true;break;}
                if(ep.has_control()&&(role==2||!files.has("silence")||rebound)&&Clock::now()-sent>=std::chrono::milliseconds(45)){
                    REQUIRE(ep.submit_control(axes));sent=Clock::now();
                    if(!rebound&&!used&&files.has("request-use")){REQUIRE(ep.submit_use());used=true;}
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            if(files.has("done"))break;
            REQUIRE(rebound&&!ep.active());
        }
    }else{
        REQUIRE(ep.listen(port,profile)&&ep.ready()&&ep.enable_control_host(100034));
        REQUIRE(!ep.request_control()&&!ep.enable_control_host(100034)&&!ep.has_control());files.mark("listening");
        wait([&]{ep.poll();return files.has("fox-joined")&&files.has("raven-joined")&&ep.sync_members().size()==2;},"peers");
        personal::Guid campaign{1,9},story{3,5};
        auto fox=*personal::bind_guest(profile,campaign,{4,7}),raven=*personal::bind_guest(profile,campaign,{8,9});
        REQUIRE(ep.companion_configure(campaign,story));native::bound=&ep;World world;
        auto first=world.make(20),second=world.make(21);
        const auto fid=files.value("fox-joined"),rid=files.value("raven-joined");REQUIRE(fid!=rid);
        auto a=companion_native::Inspect::observe(world.server,20),b=companion_native::Inspect::observe(world.server,21);REQUIRE(a&&b);
        auto fa=ep.companion_enroll(fid,fox,*a),rb=ep.companion_enroll(rid,raven,*b);REQUIRE(fa&&rb);
        REQUIRE(!ep.arm_control(*fa,*a,raven)&&!ep.arm_control(*rb,*a,fox));
        wait([&]{ep.poll();return ep.arm_control(*fa,*a,fox);},"fox remote opt-in");
        wait([&]{ep.poll();return ep.arm_control(*rb,*b,raven);},"raven remote opt-in");
        unsigned fpress=0,rpress=0;bool fm=false,rm=false;
        auto capture=[&]{
            ep.poll();REQUIRE(!ep.read_control(*fa,*a,raven)&&!ep.read_control(*fa,*b,fox)&&!ep.read_control(*rb,*a,raven));
            if(auto i=ep.read_control(*fa,*a,fox)){if(i->move){REQUIRE(*i->move==fox_motion);fm=true;}fpress+=i->use;}
            if(auto i=ep.read_control(*rb,*b,raven)){if(i->move){REQUIRE(*i->move==raven_motion);rm=true;}rpress+=i->use;}
            REQUIRE(fpress<=1&&rpress<=1);
        };
        // Do not make a retransmitted, expired action look fresh. Exercise
        // disposable movement loss before the distinct, one-shot use scenario.
        wait([&]{capture();return fm&&rm;},"separate axes after movement loss");
        REQUIRE(!fpress&&!rpress);files.mark("request-use");
        wait([&]{capture();return fpress==1&&rpress==1;},"one-shot use after both actors moved");
        files.mark("silence");auto until=Clock::now()+std::chrono::milliseconds(550);
        while(Clock::now()<until){capture();std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        REQUIRE(!ep.read_control(*fa,*a,fox)&&ep.read_control(*rb,*b,raven));
        first->alive=false;REQUIRE(!ep.read_control(*fa,*a,fox));first->alive=true;
        REQUIRE(!ep.arm_control(*fa,*a,fox)&&!ep.companion_matches(*fa,fid,*a,fox));
        files.mark("reconnect");
        wait([&]{ep.poll();return files.has("fox-reconnected")&&ep.sync_members().size()==2;},"new physical link");
        const auto fresh=files.value("fox-reconnected");REQUIRE(fresh!=fid);
        REQUIRE(!ep.companion_enroll(fresh,fox,*a));first.reset();world.server.rows.erase(20);
        auto replacement=world.make(20);auto c=companion_native::Inspect::observe(world.server,20);REQUIRE(c);
        auto restored=ep.companion_enroll(fresh,fox,*c);REQUIRE(restored);
        wait([&]{ep.poll();return ep.arm_control(*restored,*c,fox);},"new actor+member+ticket");
        wait([&]{ep.poll();REQUIRE(!ep.read_control(*fa,*c,fox));auto i=ep.read_control(*restored,*c,fox);
            return i&&i->move&&*i->move==fox_motion;},"new incarnation inputs");
        REQUIRE(ep.retire_control(*restored)&&!ep.arm_control(*restored,*c,fox)&&!ep.read_control(*restored,*c,fox));
        ep.dialogue_barrier(true);REQUIRE(!ep.read_control(*rb,*b,raven));
        ep.dialogue_barrier(false);REQUIRE(!ep.arm_control(*rb,*b,raven)&&!ep.read_control(*rb,*b,raven));
        Endpoint probe;auto p=static_cast<std::uint16_t>(38600);while(p<38699&&!probe.listen_dropin(p,profile,1298))++p;
        REQUIRE(p<38699&&probe.ready()&&!probe.enable_control_host(888)&&!probe.request_control()&&!probe.arm_control(*rb,*b,raven));
        files.mark("done");std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    std::cout<<"CONTROL_PROCESS_OK "<<role<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}

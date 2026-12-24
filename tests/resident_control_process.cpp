#include "oxrmp/endpoint.hpp"
#include "resident_book.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace oxrmp;
using namespace std::chrono;
using namespace oxrmp::companion_input;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct Signals{
    fs::path d;
    bool has(const std::string& n)const{return fs::exists(d/n);}
    void mark(const std::string& n,std::uint64_t id=1)const{
        const auto tmp=d/(n+".tmp");{std::ofstream f(tmp);f<<id;REQUIRE(f.good());}fs::rename(tmp,d/n);
    }
    std::uint64_t value(const std::string& n)const{std::uint64_t id{};std::ifstream(d/n)>>id;return id;}
};
template<class F> void wait(const char* label,F func){auto until=steady_clock::now()+seconds(6);do{if(func())return;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<until);throw std::runtime_error(std::string("wait: ")+label);}
const Move fox{80,0,1000,0},raven{-80,0,-2000,0};
// Closed host-owned test body, no guest-supplied pose. Actual stock native
// collision/mutation is tested by the separate native body integration.
struct Body {BodyPose p{{0,0,0},0,1000};bool step(const Move& m){p.position[0]=m.forward;p.yaw=m.yaw;return true;}};
int main(int argc,char** argv)try{
    REQUIRE(argc==4);const int role=std::stoi(argv[1]);const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));const Signals f{argv[3]};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"resident-control"),wire_version};
    Endpoint ep;
    if(role!=0){
        REQUIRE(role==1||role==2);const std::string name=role==1?"fox":"raven";const auto expected=role==1?fox:raven;
        REQUIRE(ep.connect(port,profile));wait("ready",[&]{for(const auto& m:ep.poll())if(m.kind==Kind::welcome)REQUIRE(ep.ready());return bool(ep.ground_generation());});
        REQUIRE(!ep.has_control()&&!ep.resident_control_view()&&!ep.submit_control(expected));
        REQUIRE(ep.request_control());f.mark(name+"-asked",ep.id());
        std::uint32_t seq=0;bool old_view=false,new_view=false,reconnected=false,reconnected_view=false;auto sent=steady_clock::time_point{};
        const auto until=steady_clock::now()+seconds(15);
        while(steady_clock::now()<until&&!f.has("done")){
            ep.poll();
            if(role==1&&!reconnected&&f.has("reconnect")){
                ep.close();REQUIRE(!ep.has_control()&&!ep.resident_control_view());
                REQUIRE(ep.connect(port,profile));wait("ready after reconnect",[&]{for(const auto& m:ep.poll())if(m.kind==Kind::welcome)REQUIRE(ep.ready());return bool(ep.ground_generation());});
                REQUIRE(ep.request_control()&&!ep.has_control());f.mark("fox-rejoined",ep.id());
                reconnected=true;seq=0;sent={};
            }
            if(!f.has("created"))REQUIRE(!ep.has_control()&&!ep.resident_control_view());
            if(ep.has_control()&&steady_clock::now()-sent>=milliseconds(45)){
                if(!f.has("silence")||role==2||f.has("renew"))REQUIRE(ep.submit_control(expected));
                Pose unrelated;unrelated.sequence=++seq;unrelated.position={500000,600000,700000};unrelated.look={0,0,1000};
                REQUIRE(ep.publish(unrelated));sent=steady_clock::now();
            }
            if(auto p=ep.resident_control_view()){
                REQUIRE(p->position[0]==expected.forward&&p->yaw==expected.yaw&&p->health==1000);
                const int old_y=role*1000,new_y=role*1000+100;
                if(reconnected){REQUIRE(p->position[1]==1200);if(!reconnected_view)f.mark("fox-rejoined-view");reconnected_view=true;}
                else{
                    REQUIRE(p->position[1]==old_y||p->position[1]==new_y);
                    if(p->position[1]==old_y){REQUIRE(!new_view);if(!old_view)f.mark(name+"-old");old_view=true;}
                    else if(!new_view){f.mark(name+"-new");new_view=true;}
                }
            }
            if(f.has("retired")&&!f.has("renew")&&!ep.has_control()&&!ep.resident_control_view()&&!f.has(name+"-retired"))f.mark(name+"-retired");
            std::this_thread::sleep_for(milliseconds(2));
        }
        REQUIRE(f.has("done")&&old_view&&new_view&&(role==2||reconnected_view));
    }else{
        REQUIRE(ep.listen(port,profile)&&ep.ready());f.mark("listening");
        wait("both early control opt-ins, no host enable",[&]{ep.poll();return f.has("fox-asked")&&f.has("raven-asked")&&ep.sync_members().size()==2;});
        auto pause=steady_clock::now()+milliseconds(300);while(steady_clock::now()<pause){ep.poll();std::this_thread::sleep_for(milliseconds(2));}
        REQUIRE(ep.enable_control_host(707));
        resident::Book<Body> book;int server,scene,story;const auto links=ep.resident_links();
        resident::Domain d{&server,&scene,&story,1,links.world};
        auto make=[](){return std::make_unique<Body>();};
        REQUIRE(book.sync(d,links,make)==2);auto a=book.control_lease(f.value("fox-asked")),b=book.control_lease(f.value("raven-asked"));REQUIRE(a&&b);
        f.mark("created");REQUIRE(ep.arm_resident_control(*a)&&ep.arm_resident_control(*b));
        resident::Book<Body> other;REQUIRE(other.sync(d,links,make)==2);auto wrong=other.control_lease(a->peer());REQUIRE(wrong);
        REQUIRE(!ep.arm_resident_control(*wrong)&&!ep.read_resident_control(*wrong)&&!ep.publish_resident_feedback(*wrong,{{1,2,3},0,1000}));
        auto capture=[&](const resident::ControlLease& lease,const Move& wanted,int y){
            if(auto move=ep.read_resident_control(lease)){REQUIRE(*move==wanted);
                REQUIRE(book.observe(lease.peer(),[&](Body& body){body.p.position[1]=y;REQUIRE(body.step(*move));(void)ep.publish_resident_feedback(lease,body.p);return true;}));return true;}return false;
        };
        wait("only each native body's feedback",[&]{ep.poll();capture(*a,fox,1000);capture(*b,raven,2000);return f.has("fox-old")&&f.has("raven-old");});
        f.mark("silence");pause=steady_clock::now()+milliseconds(650);
        while(steady_clock::now()<pause){ep.poll();capture(*a,fox,1000);capture(*b,raven,2000);std::this_thread::sleep_for(milliseconds(2));}
        REQUIRE(!ep.read_resident_control(*a));
        book.clear();REQUIRE(!ep.read_resident_control(*a)&&!ep.resident_control_active(*b)&&!ep.publish_resident_feedback(*a,{{9,9,9},0,1000}));
        f.mark("retired");wait("stop fences old owner feedback",[&]{ep.poll();return f.has("fox-retired")&&f.has("raven-retired");});
        REQUIRE(book.sync(d,ep.resident_links(),make)==2);auto anew=book.control_lease(a->peer()),bnew=book.control_lease(b->peer());REQUIRE(anew&&bnew);
        f.mark("renew");REQUIRE(ep.arm_resident_control(*anew)&&ep.arm_resident_control(*bnew));
        wait("new incarnation feedback",[&]{ep.poll();REQUIRE(!ep.read_resident_control(*a)&&!ep.publish_resident_feedback(*b,{{9,9,9},0,1000}));capture(*anew,fox,1100);capture(*bnew,raven,2100);return f.has("fox-new")&&f.has("raven-new");});
        f.mark("reconnect");wait("new physical socket",[&]{ep.poll();capture(*bnew,raven,2100);return f.has("fox-rejoined")&&ep.sync_members().size()==2&&!anew->alive();});
        const auto newcomer=f.value("fox-rejoined");REQUIRE(newcomer!=anew->peer()&&!ep.arm_resident_control(*anew));
        REQUIRE(book.sync(d,ep.resident_links(),make)==2);auto rejoined=book.control_lease(newcomer);REQUIRE(rejoined&&book.control_lease(bnew->peer())->same_lifetime(*bnew));
        wait("new socket opt-in",[&]{ep.poll();return ep.arm_resident_control(*rejoined);});
        wait("only new socket feedback",[&]{ep.poll();REQUIRE(!ep.read_resident_control(*anew));capture(*rejoined,fox,1200);capture(*bnew,raven,2100);return f.has("fox-rejoined-view");});
        ep.dialogue_barrier(true);REQUIRE(!ep.resident_control_active(*rejoined)&&!ep.read_resident_control(*bnew)&&!ep.publish_resident_feedback(*rejoined,{{9,9,9},0,1000}));
        ep.dialogue_barrier(false);REQUIRE(!ep.arm_resident_control(*rejoined));
        f.mark("done");std::this_thread::sleep_for(milliseconds(30));
    }
    std::cout<<"CONTROL_PROCESS_OK "<<role<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}

#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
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
const Move fox{80,0,1000,123},raven{-80,0,-2000,-321};
// Closed host-owned dummy body, testing the exact pending Book and transport.
// Real native CSE/CDB drive is validated by a separate engine fixture.
struct Body {BodyPose p{{0,0,0},0,1000};bool step(const Move& m){p.position[0]=m.forward;p.yaw=m.yaw;return true;}};
int main(int argc,char** argv)try{
    REQUIRE(argc==4);const int role=std::stoi(argv[1]);const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));const Signals f{argv[3]};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"observer-control"),wire_version};
    const auto level=campaign_level_id(profile.adapter);const party_profile::Guid campaign{700,414};constexpr std::uint64_t epoch=UINT64_C(0x100000001);
    Endpoint ep;
    if(role!=0){
        REQUIRE(role==1||role==2);const std::string name=role==1?"fox":"raven";const auto expected=role==1?fox:raven;
        REQUIRE(!ep.connect_dropin(port,profile,"127.0.0.1",false,true));
        auto connect=[&]{REQUIRE(ep.connect_dropin(port,profile,"127.0.0.1",true,true)&&!ep.ready()&&!ep.id());
            wait("live Offer",[&]{ep.poll();return ep.dropin_snapshot_complete();});return *ep.dropin_offer();};
        auto current=connect();const auto first=current;
        auto wrong=first;wrong.checksum++;
        REQUIRE(!ep.request_observer_control(wrong)&&!ep.request_control()&&!ep.submit_control(expected)&&!ep.has_observer_control(first));
        REQUIRE(ep.request_observer_control(first));f.mark(name+"-asked",first.token.peer);
        bool old_view=false,new_view=false,reconnected=false,reconnected_view=false,paused=false;auto sent=steady_clock::time_point{};
        const auto until=steady_clock::now()+seconds(15);
        while(steady_clock::now()<until&&!f.has("done")){
            ep.poll();REQUIRE(!ep.is_ready()&&!ep.id()&&!ep.ready()&&!ep.npc_camera_view(current));
            if(!f.has("created"))REQUIRE(!ep.has_observer_control(current)&&!ep.observer_control_view(current));
            if(role==1&&!reconnected&&f.has("reconnect")){
                ep.close();REQUIRE(!ep.has_observer_control(current)&&!ep.observer_control_view(current));
                current=connect();REQUIRE(current.token.peer!=first.token.peer&&!ep.has_observer_control(current));
                REQUIRE(ep.request_observer_control(current));reconnected=true;f.mark("fox-rejoined",current.token.peer);sent={};
            }
            if(role==1&&!paused&&f.has("pause-fox")){
                paused=true;std::this_thread::sleep_for(milliseconds(2850));
                // A suspended guest cannot make queued responses fresh simply
                // by draining an old socket's buffers after the offer expires.
                REQUIRE(!ep.has_observer_control(current)&&!ep.observer_control_view(current));ep.poll();
                REQUIRE(!ep.active());f.mark("fox-paused");
            }
            if(auto live=ep.dropin_offer();live&&ep.dropin_snapshot_complete()&&!bootstrap::same(*live,current)){
                REQUIRE(!ep.has_observer_control(current)&&!ep.observer_control_view(current)&&!ep.submit_observer_control(current,expected));
                current=*live;REQUIRE(current.base.generation>first.base.generation&&ep.request_observer_control(current));f.mark(name+"-newasked");
            }
            if(ep.has_observer_control(current)&&steady_clock::now()-sent>=milliseconds(45)){
                if(!f.has("silence")||role==2||current.base.generation>first.base.generation)REQUIRE(ep.submit_observer_control(current,expected));
                sent=steady_clock::now();
            }
            if(auto p=ep.observer_control_view(current)){
                REQUIRE(p->body.position[0]==expected.forward&&p->body.yaw==expected.yaw&&p->body.health==1000&&p->pitch==expected.pitch);
                const int old_y=role*1000,new_y=role*1000+100;
                if(reconnected){REQUIRE(p->body.position[1]==1200);if(!reconnected_view)f.mark("fox-rejoined-view");reconnected_view=true;}
                else if(p->body.position[1]==old_y){REQUIRE(!new_view);if(!old_view)f.mark(name+"-old");old_view=true;}
                else{REQUIRE(p->body.position[1]==new_y);if(!new_view)f.mark(name+"-new");new_view=true;}
            }
            std::this_thread::sleep_for(milliseconds(2));
        }
        REQUIRE(f.has("done")&&old_view&&new_view&&(role==2||reconnected_view));
    }else{
        REQUIRE(ep.listen_dropin(port,profile,825)&&ep.ready());
        EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};REQUIRE(ep.observe_environment(sky));
        AgentState a;a.id=2;a.section=21;a.level=level;a.health=1000;REQUIRE(ep.observe_agent(a)&&ep.publish_agent_scan(true,{{2,AgentLife::alive}})&&ep.observe_journal({}));
        bootstrap::BaselineId base{epoch,level,821,45000,1};REQUIRE(ep.publish_dropin(profile,campaign,base));
        Endpoint old;REQUIRE(old.connect_dropin(port,profile,"127.0.0.1",true));f.mark("listening");
        auto camera=npc_scene::capture_camera({-5.f,20.f,30.f},{0.f,.5f,.8660254f});REQUIRE(camera);
        auto pump=[&]{ep.poll();old.poll();REQUIRE(ep.sync_members().empty()&&!old.is_ready()&&!old.id());(void)ep.observe_npc_camera(camera);};
        wait("both early observer requests + legacy camera",[&]{pump();return f.has("fox-asked")&&f.has("raven-asked")&&old.dropin_snapshot_complete()&&bool(old.npc_camera_view(*old.dropin_offer()));});
        REQUIRE(!old.request_observer_control(*old.dropin_offer())&&ep.observer_control_links().size==0);
        REQUIRE(ep.enable_observer_control_host());
        wait("only explicit observer control requests",[&]{pump();return ep.observer_control_links().size==2;});
        observer_control::Book<Body> book;int server,scene,story;const auto links=ep.observer_control_links();
        observer_control::Scope scope{&server,&scene,&story,epoch,links.world,level};auto make=[](const observer_control::Link&){return std::make_unique<Body>();};
        REQUIRE(book.sync(scope,links,make)==2);
        auto lease_for=[&](std::uint64_t peer){for(const auto& l:ep.observer_control_links().members)if(l.offer.token.peer==peer)return book.lease(l.offer.token);return std::optional<observer_control::Lease>{};};
        auto a1=lease_for(f.value("fox-asked")),b1=lease_for(f.value("raven-asked"));REQUIRE(a1&&b1);
        f.mark("created");REQUIRE(ep.arm_observer_control(*a1)&&ep.arm_observer_control(*b1));
        observer_control::Book<Body> other;REQUIRE(other.sync(scope,links,make)==2);auto wrong=other.lease(a1->offer().token);REQUIRE(wrong);
        REQUIRE(!ep.arm_observer_control(*wrong)&&!ep.read_observer_control(*wrong)&&!ep.publish_observer_feedback(*wrong,{{1,2,3},0,1000},0));
        auto capture=[&](const observer_control::Lease& lease,const Move& wanted,int y){
            if(auto move=ep.read_observer_control(lease)){REQUIRE(*move==wanted);
                REQUIRE(book.observe(lease,[&](Body& body){body.p.position[1]=y;REQUIRE(body.step(*move));(void)ep.publish_observer_feedback(lease,body.p,move->pitch);return true;}));return true;}return false;
        };
        wait("each private pending body feedback",[&]{pump();capture(*a1,fox,1000);capture(*b1,raven,2000);return f.has("fox-old")&&f.has("raven-old");});
        f.mark("silence");auto pause=steady_clock::now()+milliseconds(650);
        while(steady_clock::now()<pause){pump();capture(*a1,fox,1000);capture(*b1,raven,2000);std::this_thread::sleep_for(milliseconds(2));}
        REQUIRE(!ep.read_observer_control(*a1));
        // Revoke the OFFER itself, not just the input timer. Native body leases
        // immediately expire even before the guest polls the revoke packet.
        ep.fence_dropin();REQUIRE(!a1->alive()&&!b1->alive()&&!ep.observer_control_active(*a1)&&!ep.publish_observer_feedback(*b1,{{1,2,3},0,1000},0));
        ++base.generation;++base.receipt;++sky.revision;(void)ep.observe_journal({});REQUIRE(ep.observe_environment(sky)&&ep.publish_agent_scan(true,{{2,AgentLife::alive}})&&ep.publish_dropin(profile,campaign,base));
        wait("new verified offers + explicit request",[&]{pump();return f.has("fox-newasked")&&f.has("raven-newasked")&&ep.observer_control_links().size==2;});
        REQUIRE(book.sync(scope,ep.observer_control_links(),make)==2);
        auto a2=lease_for(a1->peer()),b2=lease_for(b1->peer());REQUIRE(a2&&b2&&a2->offer().token.serial>a1->offer().token.serial);
        REQUIRE(ep.arm_observer_control(*a2)&&ep.arm_observer_control(*b2));
        wait("new epoch-bound body feedback",[&]{pump();REQUIRE(!ep.read_observer_control(*a1));capture(*a2,fox,1100);capture(*b2,raven,2100);return f.has("fox-new")&&f.has("raven-new");});
        f.mark("reconnect");wait("new observer socket",[&]{pump();capture(*b2,raven,2100);return f.has("fox-rejoined")&&ep.observer_control_links().size==2&&!a2->alive();});
        const auto newcomer=f.value("fox-rejoined");REQUIRE(newcomer!=a2->peer()&&!ep.arm_observer_control(*a2));
        REQUIRE(book.sync(scope,ep.observer_control_links(),make)==2);auto again=lease_for(newcomer);REQUIRE(again&&lease_for(b2->peer())->same_lifetime(*b2));
        REQUIRE(ep.arm_observer_control(*again));
        wait("only reconnected pending body's feedback",[&]{pump();REQUIRE(!ep.read_observer_control(*a2));capture(*again,fox,1200);capture(*b2,raven,2100);return f.has("fox-rejoined-view");});
        // A stopped guest's query expires independently of the other viewer.
        f.mark("pause-fox");wait("stale live challenge expires the body",[&]{pump();capture(*b2,raven,2100);
            return f.has("fox-paused")&&!again->alive()&&ep.observer_control_links().size==1;});
        REQUIRE(ep.observer_control_active(*b2)&&!ep.publish_observer_feedback(*again,{{9,9,9},0,1000},0));
        REQUIRE(ep.freeze_travel({}));REQUIRE(!again->alive()&&!ep.observer_control_active(*b2)&&!ep.publish_observer_feedback(*again,{{9,9,9},0,1000},0));
        ep.thaw_travel();REQUIRE(!ep.arm_observer_control(*again)&&ep.sync_members().empty());f.mark("done");std::this_thread::sleep_for(milliseconds(30));
    }
    std::cout<<"CONTROL_PROCESS_OK "<<role<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}

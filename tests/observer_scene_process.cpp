#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
namespace fs=std::filesystem;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #b);}while(false)
struct Signals{fs::path d;bool has(const std::string& n)const{return fs::exists(d/n);}
    void mark(const std::string& n,std::uint64_t id=1)const{
        auto tmp=d/(n+".tmp");{std::ofstream f(tmp);f<<id;CHECK(f.good());}fs::rename(tmp,d/n);
    }
    std::uint64_t read(const std::string& n)const{std::uint64_t id{};std::ifstream(d/n)>>id;return id;}
};
template<class F>void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(6);
    do{if(f())return;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);
    throw std::runtime_error(label);
}
struct Body{companion_input::BodyPose pose{{0,0,0},0,1000};};
int main(int argc,char** argv)try{
    CHECK(argc==4);const int role=std::stoi(argv[1]);const auto port=std::uint16_t(std::stoul(argv[2]));const Signals f{argv[3]};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"observer-scene"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=UINT64_C(0x100000001);
    const auto model=model_id("actors/test_default");Endpoint ep;
    if(role){
        CHECK((role==1||role==2)&&ep.connect_dropin(port,profile,"127.0.0.1",true,true));
        wait("live offer",[&]{ep.poll();return ep.dropin_snapshot_complete();});
        const auto verified=*ep.dropin_offer();auto wrong=verified;++wrong.token.serial;
        CHECK(!ep.observer_scene_view(verified)&&ep.request_observer_control(verified));
        const auto name=role==1?"fox":"raven";f.mark(std::string(name)+"-asked",verified.token.peer);
        std::uint64_t other_id=0;
        wait("actual private other visual",[&]{
            ep.poll();CHECK(!ep.id()&&!ep.is_ready()&&!ep.npc_camera_view(verified)&&!ep.observer_scene_view(wrong));
            auto self=ep.observer_control_view(verified);auto view=ep.observer_scene_view(verified);
            if(!self||!view||view->rows.empty())return false;
            CHECK(view->rows.size()==1&&view->grant==self->grant_serial);
            const auto& row=view->rows[0];CHECK(row.visual!=view->grant&&row.model==model&&
                row.cm[0]==(role==1?2200:1100)&&row.yaw==(role==1?-3000:1000));
            // The read-only projection validates its exact recipient grant,
            // bounded complete row, and duplicate/self rejection independently.
            const auto bytes=observer_scene::wire::encode(*view);CHECK(!bytes.empty()&&observer_scene::wire::decode(bytes.data(),bytes.size()));
            CHECK(!observer_scene::wire::decode(bytes.data(),bytes.size()-1));
            auto wrong_body=*view;wrong_body.rows[0].visual=view->grant;
            CHECK(observer_scene::wire::encode(wrong_body).empty());
            auto duplicate=*view;duplicate.rows.push_back(row);CHECK(observer_scene::wire::encode(duplicate).empty());
            observer_scene::Mirror mirror;CHECK(mirror.apply(verified.token,view->grant,*view)&&!mirror.apply(verified.token,view->grant,*view));
            CHECK(!mirror.apply(wrong.token,view->grant,*view)&&!mirror.apply(verified.token,view->grant+1,*view));
            other_id=row.visual;return true;
        });f.mark(std::string(name)+"-seen",other_id);
        if(role==1){
            wait("leave authorization",[&]{ep.poll();return f.has("leave");});
            ep.close();CHECK(!ep.observer_scene_view(verified));f.mark("left");
        }else{
            wait("withdraw other body",[&]{ep.poll();if(!f.has("left"))return false;
                const auto v=ep.observer_scene_view(verified);return v&&v->rows.empty()&&ep.has_observer_control(verified);
            });f.mark("withdrawn");
            wait("fenced",[&]{ep.poll();return !ep.dropin_offer()&&!ep.observer_scene_view(verified);});
            f.mark("fenced");
        }
    }else{
        CHECK(ep.listen_dropin(port,profile,825)&&ep.ready()&&ep.enable_observer_control_host());
        EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(ep.observe_environment(sky));
        CHECK(ep.publish_agent_scan(true,{})&&ep.observe_journal({}));
        CHECK(ep.publish_dropin(profile,{700,414},{epoch,level,821,45000,1}));f.mark("listening");
        Endpoint old;CHECK(old.connect_dropin(port,profile,"127.0.0.1",true,false));
        auto pump=[&]{ep.poll();old.poll();CHECK(ep.sync_members().empty());};
        wait("two exact tracked links",[&]{pump();return f.has("fox-asked")&&f.has("raven-asked")&&ep.observer_control_links().size==2&&old.dropin_snapshot_complete();});
        CHECK(!old.observer_scene_view(*old.dropin_offer())&&!old.request_observer_control(*old.dropin_offer()));
        observer_control::Book<Body> book;int server,scene,story;const auto links=ep.observer_control_links();
        observer_control::Scope scope{&server,&scene,&story,epoch,links.world,level};
        CHECK(book.sync(scope,links,[](const auto&){return std::make_unique<Body>();})==2);
        auto fox=book.lease(links.members[0].offer.token);auto raven=book.lease(links.members[1].offer.token);
        CHECK(fox&&raven);
        if(fox->peer()!=f.read("fox-asked"))std::swap(fox,raven);
        CHECK(fox->peer()==f.read("fox-asked")&&raven->peer()==f.read("raven-asked"));
        CHECK(ep.arm_observer_control(*fox)&&ep.arm_observer_control(*raven));
        auto update=[&](bool publish){
            std::vector<observer_scene::Observation> rows;
            for(const auto& lease:{*fox,*raven})if(ep.observer_control_active(lease)){
                CHECK(book.observe(lease,[&](Body& b){
                    b.pose={{lease.peer()==fox->peer()?1100:2200,0,0},static_cast<std::int16_t>(lease.peer()==fox->peer()?1000:-3000),1000};
                    (void)ep.publish_observer_feedback(lease,b.pose,0);
                    rows.push_back({lease,b.pose,model,true,Direction::forward});return true;
                }));
            }
            if(publish)CHECK(ep.publish_observer_scene(rows));
        };
        wait("other observations from independent processes",[&]{pump();update(true);return f.has("fox-seen")&&f.has("raven-seen");});
        CHECK(f.read("fox-seen")!=f.read("raven-seen"));f.mark("leave");
        // Do not republish native snapshots: send-time lease revocation must
        // remove an old row even if it is still in the host's source cache.
        wait("other leaves before next source publish",[&]{pump();update(false);return f.has("withdrawn");});
        CHECK(!fox->alive()&&ep.observer_control_active(*raven));
        CHECK(!ep.publish_observer_scene({{*fox,{{1,2,3},0,1000},model,true,Direction::forward}}));
        ep.fence_dropin();wait("other client fenced",[&]{pump();return f.has("fenced");});
        CHECK(!raven->alive());CHECK(ep.sync_members().empty());
    }
    std::cout<<"OBSERVER_SCENE_PROCESS_OK "<<role<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

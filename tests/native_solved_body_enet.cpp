#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace ns=native_solved_body;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("solved body line ")+std::to_string(__LINE__)+": " #x);}while(false)
namespace oxrmp::native_guest {
// Transport-only owner double. Real native Registry/HostController checks
// actual body/shape/collision/step in the separate matched native fixture.
class Registry{
    lifetime::Owner registry_,actor_,client_,role_,body_;
public:
    ng::Observation row;
    explicit Registry(const observer_control::Lease& lease,const personal::Binding& member):row{17,101,{{1,2,3},9000,1000},-500,1,lease.offer().token,member.player(),lease.world()}{ }
    ng::Evidence actor(const observer_control::Lease& lease,const personal::Binding& member,std::function<std::optional<ng::GameClock>()> clock){
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[this]{return std::optional<ng::Observation>(row);},std::move(clock));
    }
    ns::HostEvidence body(const observer_control::Lease& lease,const personal::Binding& member,ns::NativeSample sample){
        return ns::HostEvidence(ns::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),body_.mark()),lease,member,row,sample.solved.role,[sample]{return std::optional<ns::NativeSample>(sample);});
    }
    void withdraw(){body_.retire();}
};
}
struct Body{};
template<class F> void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}throw std::runtime_error(std::string("wait: ")+label);}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"solved-body"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,legacy;std::uint16_t port=46910;while(port<46940&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<46940&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    bootstrap::BaselineId base{epoch,level,821,45000,1};
    wait("environment sample",[&]{host.poll();return host.observe_environment(sky);});(void)host.observe_journal({});CHECK(host.publish_agent_scan(true,{})&&host.publish_dropin(profile,campaign,base));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)&&legacy.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    observer_control::Book<Body> book;int server,scene,story;
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(legacy.active())legacy.poll();host.enable_observer_actions_host(member);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);}
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    const auto o=open(guest);const auto lo=open(legacy);CHECK(guest.request_observer_pairing(o,member));
    wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());
    const auto lease=book.lease(o.token);CHECK(lease);const auto grant=guest.observer_control_view(o)->grant_serial;
    ng::GameClock clock{86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false};
    native_guest::Registry fixture(*lease,member),wrong_fixture(*lease,member);
    auto publish_actor=[&]{pump();host.publish_guest_actor(fixture.actor(*lease,member,[&]()->std::optional<ng::GameClock>{return clock;}));};
    wait("OV1",[&]{publish_actor();return bool(guest.native_guest_actor_view(o,member,grant));});CHECK(guest.request_native_guest_game(o,member,grant));
    wait("OV2",[&]{publish_actor();return bool(guest.native_guest_game_view(o,member,grant));});
    lifetime::Owner native_scene,native_actor,native_game;nr::LocalSource local{native_scene.mark(),native_actor.mark(),native_game.mark(),guest.dropin_link_lifetime()};
    CHECK(!guest.request_native_solved_body(o,member,grant,local));CHECK(guest.request_native_guest_role(o,member,grant,local));
    CHECK(!guest.request_native_solved_body(o,wrong,grant,local)&&!guest.request_native_solved_body(o,member,grant+1,local));
    CHECK(guest.request_native_solved_body(o,member,grant,local));
    wait("role request",[&]{publish_actor();return bool(host.native_guest_role_request(*lease));});
    CHECK(!guest.native_guest_role_view(o,member,grant,local)&&!guest.native_solved_body_view(o,member,grant,local));
    ns::NativeSample actual{{77,1},{fixture.row.body,fixture.row.pitch,{.7f,1.6f,.7f},.35f,{0,0,0},1,.02f,.02,ns::Stance::standing,false,false,true,false,true}};
    CHECK(!host.publish_native_solved_body(wrong_fixture.body(*lease,member,actual)));
    auto drive=[&]{publish_actor();++actual.solved.step;++actual.sample.body_step;actual.sample.elapsed_seconds+=.02;actual.sample.body=fixture.row.body;actual.sample.pitch=fixture.row.pitch;
        host.publish_native_solved_body(fixture.body(*lease,member,actual));};
    wait("standing actual OV8",[&]{drive();auto v=guest.native_solved_body_view(o,member,grant,local);return v&&v->sample&&v->sample->stance==ns::Stance::standing;});
    CHECK(!host.native_guest_role_current(*lease)&&!guest.native_guest_role_view(o,member,grant,local)&&!guest.ready()&&!guest.id());
    // New OV1 must not reuse older stance/foot even if that receipt is fresh.
    ++fixture.row.body.position[1];wait("actor changed without solved receipt",[&]{publish_actor();auto v=guest.native_guest_actor_view(o,member,grant);return v&&v->body==fixture.row.body;});
    CHECK(!guest.native_solved_body_view(o,member,grant,local));
    actual.sample.stance=ns::Stance::crouch;actual.sample.dimensions[1]=1.f;actual.sample.grounded=false;actual.sample.support_contact=false;actual.sample.jumping=true;actual.sample.velocity[1]=2.f;
    wait("exact airborne crouch observation",[&]{drive();auto v=guest.native_solved_body_view(o,member,grant,local);return v&&v->sample&&v->sample->body==fixture.row.body&&v->sample->stance==ns::Stance::crouch&&!v->sample->support_contact&&v->sample->jumping;});
    CHECK(!legacy.native_solved_body_view(lo,member,legacy.observer_control_view(lo)->grant_serial,local));
    fixture.withdraw();wait("native source withdrawn",[&]{drive();return guest.native_solved_body_withdrawn(local)&&!guest.native_solved_body_view(o,member,grant,local);});
    CHECK(!host.native_guest_role_current(*lease)&&!guest.ready());
    std::cout<<"NATIVE_SOLVED_BODY_ENET_OK exact sent OV1/body stance, actual native source fixture, stale mismatched pose refusal, no role grant\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

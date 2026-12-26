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
    nr::HostEvidence grant(const observer_control::Lease& lease,const personal::Binding& member,Endpoint& source,nr::Scope request){
        return nr::HostEvidence(nr::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),body_.mark()),
            lease,member,request,[&source,lease]()->std::optional<nr::Solved>{const auto sent=source.native_solved_body_published(lease);return sent?std::optional<nr::Solved>(sent->solved):std::nullopt;});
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
    actual.sample.path_distance=10.;
    CHECK(!host.native_solved_body_published(*lease));
    CHECK(!host.publish_native_solved_body(wrong_fixture.body(*lease,member,actual)));
    auto drive=[&]{publish_actor();++actual.solved.step;++actual.sample.body_step;actual.sample.elapsed_seconds+=.02;actual.sample.body=fixture.row.body;actual.sample.pitch=fixture.row.pitch;
        host.publish_native_solved_body(fixture.body(*lease,member,actual));};
    // Freeze the publisher on an actual sent path-bearing frame. Driving it
    // while waiting for delivery can legitimately send the next OV8 before
    // the guest poll sees it (independent 20 Hz actor and UDP clocks).
    std::optional<ns::Frame> sent;
    wait("host sent standing OV8",[&]{drive();sent=host.native_solved_body_published(*lease);return sent&&sent->sample&&sent->sample->path_distance==actual.sample.path_distance;});
    wait("guest received exact standing OV8",[&]{pump();auto v=guest.native_solved_body_view(o,member,grant,local);
        return v&&v->sample&&v->sample->stance==ns::Stance::standing&&v->sample->path_distance==actual.sample.path_distance&&v->sequence==sent->sequence&&v->solved==sent->solved;});
    CHECK(!host.native_guest_role_current(*lease)&&!guest.native_guest_role_view(o,member,grant,local)&&!guest.ready()&&!guest.id());
    CHECK(!host.native_solved_body_published(*book.lease(lo.token)));
    // New OV1 must not reuse older stance/foot even if that receipt is fresh.
    ++fixture.row.body.position[1];*actual.sample.path_distance+=.01;wait("actor changed without solved receipt",[&]{publish_actor();auto v=guest.native_guest_actor_view(o,member,grant);return v&&v->body==fixture.row.body;});
    CHECK(!guest.native_solved_body_view(o,member,grant,local));
    actual.sample.stance=ns::Stance::crouch;actual.sample.dimensions[1]=1.f;actual.sample.grounded=false;actual.sample.support_contact=false;actual.sample.jumping=true;actual.sample.velocity[1]=2.f;
    wait("exact airborne crouch observation",[&]{drive();auto v=guest.native_solved_body_view(o,member,grant,local);return v&&v->sample&&v->sample->body==fixture.row.body&&v->sample->stance==ns::Stance::crouch&&!v->sample->support_contact&&v->sample->jumping;});
    CHECK(!legacy.native_solved_body_view(lo,member,legacy.observer_control_view(lo)->grant_serial,local));
    // Integrated live ENet path: OV1 and OV8 physical receipts -> OV4
    // grant citing a published step -> local ACK -> disposable wish. Never
    // grant from an invented pose or a newer unacknowledged wire sequence.
    const auto motion=fixture.grant(*lease,member,host,*host.native_guest_role_request(*lease));
    const native_guest_motion::Wish walk{{90,0,1800,220},native_guest_motion::Pace::walk,false,false,false};
    auto frame=[&]{drive();(void)host.publish_native_guest_role(motion);};
    // Actual retained body snapshots must not be paced at the legacy
    // 4-Hz game-clock rate. Count separately decoded frames per 2 clock
    // intervals rather than assert an exact frame time on the CI machine.
    auto first_clock=guest.native_guest_game_view(o,member,grant)->sequence;
    auto first_body=guest.native_solved_body_view(o,member,grant,local)->sequence;
    wait("two actual stock clock periods", [&]{drive();auto c=guest.native_guest_game_view(o,member,grant);return c&&c->sequence>=first_clock+2;});
    auto high_rate=guest.native_solved_body_view(o,member,grant,local);
    CHECK(high_rate&&high_rate->sequence>=first_body+4);
    CHECK(!guest.submit_native_guest_motion(o,member,grant,local,walk));
    wait("OV8-backed OV4", [&]{frame();const auto role=guest.native_guest_role_view(o,member,grant,local);const auto sol=guest.native_solved_body_view(o,member,grant,local);
        return role&&sol&&role->solved.role==sol->solved.role&&role->solved.step<=sol->solved.step;});
    CHECK(!host.native_guest_role_current(*lease)&&!host.take_native_guest_motion(*lease));
    wait("physical role ACK", [&]{frame();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));return bool(host.native_guest_role_current(*lease));});
    wait("movement from the actual ACK", [&]{frame();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
        (void)guest.submit_native_guest_motion(o,member,grant,local,walk);auto input=host.take_native_guest_motion(*lease);
        return input&&input->lease().same_lifetime(*lease)&&input->sample().frame.wish==walk;});
    // A genuinely newer native solved sample may be withheld from the
    // outgoing OV8/next grant because OV1 presentation is independently paced.
    CHECK(guest.request_native_combat(o,member,grant));
    wait("exact OV9 subscription",[&]{frame();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
        return host.capture_native_combat();});
    wait("new actual OV8 body can precede its next OV4 grant",[&]{
        frame();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
        const auto sent_body=host.native_solved_body_published(*lease);const auto ack=host.native_guest_role_current(*lease);
        if(!sent_body||!ack||actual.solved.step<=sent_body->solved.step)return false;
        native_combat::ManagedSample visual{*lease,fixture.row,actual.solved.step,model_id("actors/hero_starter"),0,
            {visual_overlay::Kind::idle,0,0,fixture.row.body.health,false}};
        CHECK(host.publish_native_managed_combat({visual}));
        auto old_step=visual;--old_step.step;CHECK(!host.publish_native_managed_combat({old_step}));
        auto wrong_pose=visual;wrong_pose.actor.body.position[0]++;CHECK(!host.publish_native_managed_combat({wrong_pose}));
        CHECK(host.publish_native_managed_combat({visual}));return true;
    });
    // Current independent optional condition telemetry shares the exact
    // solved Step/owner and does not wait for an inventory action receipt.
    actual.sample.psy_health_bits=managed_metabolism::capture_psy(.422f);
    wait("actual negotiated psyche", [&]{
        CHECK(guest.request_native_solved_body(o,member,grant,local));frame();
        const auto v=guest.native_solved_body_view(o,member,grant,local);
        return v&&v->psyche_protocol&&v->sample&&v->sample->psy_health_bits==actual.sample.psy_health_bits;
    });
    actual.sample.psy_health_bits=0u;
    wait("actual zero psyche", [&]{frame();const auto v=guest.native_solved_body_view(o,member,grant,local);
        return v&&v->psyche_protocol&&v->sample&&v->sample->psy_health_bits==0u;});
    actual.sample.psy_health_bits.reset();
    wait("exact unknown psyche withdrawal", [&]{frame();const auto v=guest.native_solved_body_view(o,member,grant,local);
        return v&&v->psyche_protocol&&v->sample&&!v->sample->psy_health_bits;});
    CHECK(!guest.ready()&&!guest.id()&&host.sync_members().empty());
    fixture.withdraw();wait("native source withdrawn",[&]{drive();return guest.native_solved_body_withdrawn(local)&&!guest.native_solved_body_view(o,member,grant,local);});
    CHECK(!host.native_solved_body_published(*lease)&&!host.native_guest_role_current(*lease)&&!guest.ready());
    std::cout<<"NATIVE_SOLVED_BODY_ENET_OK exact sent OV1/body stance, actual native source fixture, stale mismatched pose refusal, no role grant\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

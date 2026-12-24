#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("game stream line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Test-only native evidence source, not a stock CSE or actual game clock. The
// real native Registry/Level fixture separately proves host-owned sampling.
// This harness tests the actual ENet transport, no native Ready/stock ingress.
namespace oxrmp::native_guest {
class Registry{
    lifetime::Owner registry_,actor_,client_,role_,controller_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth,
                       std::function<std::optional<ng::GameClock>()> sample,const bool* row_available=nullptr){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),{{1,2,3},9000,1000},-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row,row_available]()->std::optional<ng::Observation>{if(row_available&&!*row_available)return {};return row;},std::move(sample));
    }
    nr::HostEvidence role(const observer_control::Lease& lease,const personal::Binding& member,const nr::Scope& exact,
        std::function<std::optional<nr::Solved>()> read){
        return nr::HostEvidence(nr::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),controller_.mark()),lease,member,exact,std::move(read));
    }
    void withdraw(){controller_.retire();}
};
}
struct Body{};
template<class F> void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}throw std::runtime_error(std::string("wait: ")+label);}
int main(int argc,char** argv)try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"game-clock"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,legacy;std::uint16_t port=46910,guest_port{};int transit=0;
    if(argc==4){ // fixed local fixture relay supplies two distinct loopback ports and known one-way delay
        const auto hp=std::stoul(argv[1]),gp=std::stoul(argv[2]);transit=std::stoi(argv[3]);
        CHECK(hp>1024&&hp<=65535&&gp>1024&&gp<=65535&&hp!=gp&&(transit==90||transit==100));
        port=std::uint16_t(hp);guest_port=std::uint16_t(gp);CHECK(host.listen_dropin(port,profile,825));
    }else{CHECK(argc==1);while(port<46940&&!host.listen_dropin(port,profile,825))++port;CHECK(port<46940);guest_port=port;}
    CHECK(host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    bootstrap::BaselineId base{epoch,level,821,45000,1};
    auto publish_base=[&]{wait("environment sample",[&]{host.poll();return host.observe_environment(sky);});
        (void)host.observe_journal({});return host.publish_agent_scan(true,{})&&host.publish_dropin(profile,campaign,base);};
    CHECK(publish_base());
    CHECK(guest.connect_dropin(guest_port,profile,"127.0.0.1",true,true,true,false,true)&&legacy.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    observer_control::Book<Body> book;int server,scene,story;
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(legacy.active())legacy.poll();host.enable_observer_actions_host(member);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);}
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    auto o=open(guest);const auto lo=open(legacy);CHECK(guest.request_observer_pairing(o,member));
    wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());auto lease=book.lease(o.token);CHECK(lease);
    auto grant=guest.observer_control_view(o)->grant_serial;
    CHECK(!guest.request_native_guest_game(o,member,grant)&&!legacy.request_native_guest_game(lo,member,legacy.observer_control_view(lo)->grant_serial));
    ng::GameClock clock{86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false};
    unsigned clock_reads=0;bool sample_available=true;auto sample=[&]()->std::optional<ng::GameClock>{++clock_reads;return sample_available?std::optional<ng::GameClock>(clock):std::nullopt;};
    native_guest::Registry fixture;auto proof=fixture.proof(*lease,member,1,sample);
    auto publish=[&]{pump();host.publish_guest_actor(proof);};
    wait("own OV1",[&]{publish();return bool(guest.native_guest_actor_view(o,member,grant));});
    const auto legacy_sequence=guest.native_guest_actor_view(o,member,grant)->sequence;
    // Leave an NPSB viewer unsubscribed across at least one full actor refresh,
    // exactly as an older NPSB client would behave. No unsolicited clock read.
    wait("unsubscribed legacy behavior",[&]{publish();auto q=guest.native_guest_actor_view(o,member,grant);return q&&q->sequence>legacy_sequence;});
    CHECK(clock_reads==0&&!guest.native_guest_game_view(o,member,grant)&&guest.active());
    CHECK(!guest.request_native_guest_game(o,wrong,grant)&&!guest.request_native_guest_game(o,member,grant+1));
    CHECK(guest.request_native_guest_game(o,member,grant)&&guest.request_native_guest_game(o,member,grant));
    wait("actual ENet OV2",[&]{publish();return bool(guest.native_guest_game_view(o,member,grant));});
    auto v=guest.native_guest_game_view(o,member,grant);CHECK(v&&v->clock==clock&&v->birth==1&&v->native_client==101&&v->id==17&&v->offer==o.token&&v->member==member.player()&&clock_reads>0);
    lifetime::Owner native_scene,actor,game;nr::LocalSource local{native_scene.mark(),actor.mark(),game.mark(),guest.dropin_link_lifetime()};
    CHECK(!guest.native_guest_role_view(o,member,grant,local)&&!host.native_guest_role_request(*lease)&&!host.native_guest_role_current(*lease));
    CHECK(!guest.request_native_guest_role(o,wrong,grant,local)&&!guest.request_native_guest_role(o,member,grant+1,local));
    nr::LocalSource bad{native_scene.mark(),actor.mark(),actor.mark(),guest.dropin_link_lifetime()};CHECK(!guest.request_native_guest_role(o,member,grant,bad));
    CHECK(guest.request_native_guest_role(o,member,grant,local));
    wait("actual ENet own active role request",[&]{publish();return bool(host.native_guest_role_request(*lease));});
    CHECK(!host.native_guest_role_current(*lease)&&!guest.native_guest_role_view(o,member,grant,local));
    const auto request=*host.native_guest_role_request(*lease);
    nr::Solved sample_role{17,1};bool actual=true;
    native_guest::Registry wrong_registry;auto wrong_proof=wrong_registry.role(*lease,member,request,[&]()->std::optional<nr::Solved>{return sample_role;});
    CHECK(!host.publish_native_guest_role(wrong_proof));
    auto role=fixture.role(*lease,member,request,[&]()->std::optional<nr::Solved>{return actual?std::optional<nr::Solved>(sample_role):std::nullopt;});
    auto drive=[&]{publish();host.publish_native_guest_role(role);};
    wait("actual ENet active role candidate",[&]{drive();return bool(guest.native_guest_role_view(o,member,grant,local));});
    CHECK(!host.native_guest_role_current(*lease)); // receipt isn't host authorization before local ACK
    const native_guest_motion::Wish intent{{70,70,-9000,500},native_guest_motion::Pace::run,true,false,true};
    CHECK(!guest.submit_native_guest_motion(o,member,grant,local,intent)&&!host.take_native_guest_motion(*lease));
    CHECK(!host.take_native_guest_motion(*lease)); // repeated provisioning reads must not retire future active input
    CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
    wait("confirmed local owner ACK",[&]{drive();return bool(host.native_guest_role_current(*lease));});
    ++sample_role.step;
    wait("managed role new solved step",[&]{drive();auto r=guest.native_guest_role_view(o,member,grant,local);if(r)CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));return r&&r->solved==sample_role;});
    // Actual typed motion reaches only this exact own ACKed role. Native
    // fixture remains source-shape only, no stock actor/Ready claimed.
    CHECK(!guest.submit_native_guest_motion(o,wrong,grant,local,intent)&&!guest.submit_native_guest_motion(o,member,grant+1,local,intent)&&
          !guest.submit_native_guest_motion(o,member,grant,bad,intent)&&!legacy.submit_native_guest_motion(lo,member,grant,local,intent));
    auto tick=[&]{++sample_role.step;drive();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));};
    std::optional<native_guest_motion::AcceptedWish> accepted;
    wait("actual ENet own active movement",[&]{tick();guest.submit_native_guest_motion(o,member,grant,local,intent);accepted=host.take_native_guest_motion(*lease);return bool(accepted);});
    CHECK(accepted->live(native_guest_motion::millis())&&accepted->lease().same_lifetime(*lease)&&accepted->sample().frame.wish==intent&&accepted->sample().jump_at);
    const auto ordinal=accepted->sample().frame.ordinal;
    wait("held jump is not replayed",[&]{tick();guest.submit_native_guest_motion(o,member,grant,local,intent);accepted=host.take_native_guest_motion(*lease);return bool(accepted);});
    CHECK(accepted->sample().frame.ordinal>ordinal&&!accepted->sample().jump_at);
    CHECK(!host.take_native_guest_motion(*lease));
    // Leave one last disposable sample unconsumed across its original TTL,
    // while continuing native proof/ACK refresh. No fresh publish renews it.
    auto released=intent;released.jump=false;
    wait("one held idle sample",[&]{tick();return guest.submit_native_guest_motion(o,member,grant,local,released);});
    const auto expiry=steady_clock::now()+milliseconds(300+transit);while(steady_clock::now()<expiry){tick();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!host.take_native_guest_motion(*lease)&&host.native_guest_role_current(*lease));
    // Native proof loss cannot keep or restore authority on this grant.
    actual=false;wait("native active proof lost",[&]{drive();return !guest.native_guest_role_view(o,member,grant,local)&&!host.native_guest_role_current(*lease);});
    CHECK(!host.take_native_guest_motion(*lease)&&!guest.submit_native_guest_motion(o,member,grant,local,intent));
    actual=true;++sample_role.step;CHECK(!host.publish_native_guest_role(role));
    CHECK(!guest.id()&&!guest.ready()&&!guest.is_ready()&&host.sync_members().empty());
    guest.release_native_guest_role();
    // New exact world/grant legitimately obtains a different native birth.
    host.fence_dropin();wait("fence",[&]{pump();return !guest.dropin_offer();});
    ++base.generation;++base.receipt;++sky.revision;CHECK(publish_base());
    const auto old=o;const auto oldgrant=grant;o=open(guest);CHECK(!bootstrap::same(old,o)&&guest.request_observer_pairing(o,member));
    wait("new pair",[&]{pump();return guest.observer_pairing_ready(o);});CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());
    lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture2;proof=fixture2.proof(*lease,member,2,sample);
    wait("new OV1",[&]{publish();return bool(guest.native_guest_actor_view(o,member,grant));});CHECK(guest.request_native_guest_game(o,member,grant));
    wait("new OV2",[&]{publish();return bool(guest.native_guest_game_view(o,member,grant));});
    CHECK(!guest.native_guest_role_view(old,member,oldgrant,local));
    lifetime::Owner scene2,actor2,game2;nr::LocalSource local2{scene2.mark(),actor2.mark(),game2.mark(),guest.dropin_link_lifetime()};
    CHECK(guest.request_native_guest_role(o,member,grant,local2));
    wait("new role request",[&]{publish();return bool(host.native_guest_role_request(*lease));});
    auto fresh=fixture2.role(*lease,member,*host.native_guest_role_request(*lease),[&]()->std::optional<nr::Solved>{return sample_role;});role=std::move(fresh);
    wait("new role candidate",[&]{drive();return bool(guest.native_guest_role_view(o,member,grant,local2));});
    CHECK(guest.acknowledge_native_guest_role(o,member,grant,local2));
    wait("new ACK",[&]{drive();return bool(host.native_guest_role_current(*lease));});
    // Withhold ANY later ACK; host proof refresh does not extend the local
    // resource ACK lifetime and the current native role cannot reappear.
    wait("missing fresh ACK",[&]{++sample_role.step;drive();return !host.native_guest_role_current(*lease);});
    wait("guest withdrawal",[&]{drive();return !guest.native_guest_role_view(o,member,grant,local2);});
    CHECK(!host.publish_native_guest_role(role));
    // A native controller with a cached solved observation cannot keep a role
    // alive indefinitely even if the viewer keeps ACKing new wire sequences.
    host.fence_dropin();wait("second fence",[&]{pump();return !guest.dropin_offer();});
    ++base.generation;++base.receipt;++sky.revision;CHECK(publish_base());o=open(guest);
    CHECK(guest.request_observer_pairing(o,member));wait("third pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture3;proof=fixture3.proof(*lease,member,3,sample);
    wait("third OV1",[&]{publish();return bool(guest.native_guest_actor_view(o,member,grant));});CHECK(guest.request_native_guest_game(o,member,grant));
    wait("third OV2",[&]{publish();return bool(guest.native_guest_game_view(o,member,grant));});
    lifetime::Owner scene3,actor3,game3;nr::LocalSource local3{scene3.mark(),actor3.mark(),game3.mark(),guest.dropin_link_lifetime()};
    CHECK(guest.request_native_guest_role(o,member,grant,local3));wait("third role request",[&]{publish();return bool(host.native_guest_role_request(*lease));});
    role=fixture3.role(*lease,member,*host.native_guest_role_request(*lease),[&]()->std::optional<nr::Solved>{return sample_role;});
    wait("third role candidate",[&]{++sample_role.step;drive();return bool(guest.native_guest_role_view(o,member,grant,local3));});
    CHECK(guest.acknowledge_native_guest_role(o,member,grant,local3));wait("third ACK",[&]{++sample_role.step;drive();return bool(host.native_guest_role_current(*lease));});
    wait("stalled physical solver",[&]{drive();auto r=guest.native_guest_role_view(o,member,grant,local3);if(r)CHECK(guest.acknowledge_native_guest_role(o,member,grant,local3));return !host.native_guest_role_current(*lease);});
    CHECK(!host.publish_native_guest_role(role));
    std::cout<<"NATIVE_MANAGED_ROLE_ENET_OK actual role request, independently verified host source, repeated exact scoped ACK, own movement/jump/expiry, proof loss and no stock Ready\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

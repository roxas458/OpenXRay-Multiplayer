#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("game stream line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Test-only native evidence source, not a stock CSE or actual game clock. The
// real native Registry/Level fixture separately proves host-owned sampling.
// This harness tests the actual ENet transport, no native Ready/stock ingress.
namespace oxrmp::native_guest {
class Registry{
    lifetime::Owner registry_,actor_,client_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth,
                       std::function<std::optional<ng::GameClock>()> sample,const bool* row_available=nullptr){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),{{1,2,3},9000,1000},-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row,row_available]()->std::optional<ng::Observation>{if(row_available&&!*row_available)return {};return row;},std::move(sample));
    }
};
}
struct Body{};
template<class F> void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}throw std::runtime_error(std::string("wait: ")+label);}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"game-clock"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,legacy;std::uint16_t port=46910;while(port<46940&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<46940&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    bootstrap::BaselineId base{epoch,level,821,45000,1};
    auto publish_base=[&]{wait("environment sample",[&]{host.poll();return host.observe_environment(sky);});
        (void)host.observe_journal({});return host.publish_agent_scan(true,{})&&host.publish_dropin(profile,campaign,base);};
    CHECK(publish_base());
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
    auto o=open(guest);const auto lo=open(legacy);CHECK(guest.request_observer_pairing(o,member));
    wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());auto lease=book.lease(o.token);CHECK(lease);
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
    clock.game_ms+=1000;clock.environment_ms+=1000;clock.phase_elapsed_ms+=500;clock.difficulty=3;
    wait("monotonic new clock",[&]{publish();auto q=guest.native_guest_game_view(o,member,grant);return q&&q->clock==clock&&q->sequence>v->sequence;});
    // Synthetic regressive host sample cannot keep or revive Game context.
    clock.game_ms--;wait("withdraw regression",[&]{publish();return !guest.native_guest_game_view(o,member,grant);});
    CHECK(guest.native_guest_actor_view(o,member,grant));clock.game_ms+=5000;
    const auto until=steady_clock::now()+milliseconds(450);while(steady_clock::now()<until){publish();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!guest.native_guest_game_view(o,member,grant)&&guest.native_guest_actor_view(o,member,grant));
    // Exact fresh Offer and independent actor birth can receive context again.
    legacy.close();host.fence_dropin();wait("fence",[&]{pump();return !guest.dropin_offer();});
    ++base.generation;++base.receipt;++sky.revision;CHECK(publish_base());
    const auto old=o;const auto oldgrant=grant;o=open(guest);CHECK(!bootstrap::same(old,o)&&guest.request_observer_pairing(o,member));
    wait("fresh pair",[&]{pump();return guest.observer_pairing_ready(o);});CHECK(host.enable_native_guest_actor_host());
    lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture2;proof=fixture2.proof(*lease,member,2,sample);
    wait("fresh OV1",[&]{publish();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!guest.native_guest_game_view(old,member,oldgrant)&&!guest.native_guest_game_view(o,member,grant)&&guest.request_native_guest_game(o,member,grant));
    wait("fresh OV2",[&]{publish();auto q=guest.native_guest_game_view(o,member,grant);return q&&q->birth==2&&q->clock==clock;});
    sample_available=false;wait("withdraw missing actual sample",[&]{publish();return !guest.native_guest_game_view(o,member,grant);});
    CHECK(guest.native_guest_actor_view(o,member,grant)&&!guest.id()&&!guest.is_ready()&&!guest.ready()&&host.sync_members().empty());
    // A native clock getter can discover/trigger invalid ownership while weak
    // source marks are still alive. Do NOT refresh an earlier valid OV1 row.
    host.fence_dropin();wait("second fence",[&]{pump();return !guest.dropin_offer();});
    ++base.generation;++base.receipt;++sky.revision;CHECK(publish_base());o=open(guest);
    CHECK(guest.request_observer_pairing(o,member));wait("third pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    bool row_available=true,clock_called=false;native_guest::Registry fixture3;
    proof=fixture3.proof(*lease,member,3,[&]()->std::optional<ng::GameClock>{clock_called=true;row_available=false;return {};},&row_available);
    wait("third OV1",[&]{publish();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!clock_called&&guest.request_native_guest_game(o,member,grant));
    wait("clock invalidates actual actor",[&]{publish();return clock_called&&!guest.native_guest_actor_view(o,member,grant);});
    CHECK(!guest.native_guest_game_view(o,member,grant)&&!guest.id()&&!guest.is_ready());
    std::cout<<"NATIVE_GAME_CLOCK_ENET_OK optional exact own subscription, monotonic full clock, regression/missing/fence refusal, no Ready\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

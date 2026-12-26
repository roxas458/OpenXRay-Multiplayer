#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace oxrmp;using namespace std::chrono;
namespace ng=native_guest_actor;namespace a=native_atmosphere;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("OV6 ENet line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Local transport fixture only. Actual native CEnvironment/zone source
// and stock renderer descriptors are validated separately.
namespace oxrmp::native_guest {
class Registry{
    lifetime::Owner registry_,actor_,client_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),{{1,2,3},9000,1000},-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row]{return std::optional<ng::Observation>(row);});
    }
};
}
struct Body{};
template<class F> void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(3));}throw std::runtime_error(std::string("wait: ")+label);}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"atmosphere-observed"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,old;std::uint16_t port=47031;while(port<47060&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<47060&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};sky.frame_ms={86000000,400000};
    sky.sky_ms=86399000;sky.clock_ms=2000;sky.factor_milli=10000;sky.clock_factor_milli=2000;
    CHECK(host.observe_environment(sky));CHECK(host.observe_journal({}));
    AgentState npc;npc.id=7;npc.section=8;npc.health=1000;npc.level=level;CHECK(host.observe_agent(npc));
    agent_roster::List members{{npc.id,AgentLife::alive}};CHECK(host.publish_agent_scan(true,members));
    bootstrap::BaselineId base{epoch,level,821,45000,1};CHECK(host.publish_dropin(profile,campaign,base));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)&&old.connect_dropin(port,profile,"127.0.0.1",true,true,false,true));
    observer_control::Book<Body> book;int server,scene,story;std::optional<ng::Evidence> proof;
    const a::Zone closest{11,{150,200,300},350,a::Phase::blowout},distant{13,{40000,200,300},200,a::Phase::idle};
    const auto asset=a::idle_asset("anomaly\\group");
    const a::IdleParticle near_fx{77,asset,{150,200,300},{0,0,0,32767}},far_fx{78,asset,{40000,200,300},{0,0,0,32767}};
    std::optional<a::IdleParticles> particles=a::IdleParticles{near_fx,far_fx};
    const a::BurstParticle near_burst{{90,asset,{150,200,300},{0,0,0,32767}},1400,1};
    std::optional<a::BurstParticles> bursts=a::BurstParticles{near_burst};
    std::optional<a::Zones> zones=a::Zones{closest,distant};bool source=true;
    Pose pose;pose.look={0,0,1000};std::uint32_t stamps=0;auto next_sky=steady_clock::now()+milliseconds(250);
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(old.active())old.poll();host.enable_observer_actions_host(member);
        pose.sequence=++stamps;host.publish(pose);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);}
        CHECK(host.publish_agent_scan(true,members));
        if(host.capture_npc_models())CHECK(host.observe_npc_models({{npc.id,model_id("actors/npc")}}));
        if(steady_clock::now()>=next_sky){auto newer=sky;++newer.revision;
            if(host.observe_environment(newer)){sky=newer;if(source){CHECK(host.observe_native_atmosphere(host.ground_generation(),{sky,zones,particles,bursts}));
                CHECK(!host.observe_native_atmosphere(host.ground_generation(),{sky,zones,particles,bursts}));}next_sky=steady_clock::now()+milliseconds(250);}}
        if(proof)host.publish_guest_actor(*proof);
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    auto o=open(guest);const auto original=o,lo=open(old);CHECK(guest.request_observer_pairing(o,member));wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());auto lease=book.lease(o.token);CHECK(lease);auto grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture;proof=fixture.proof(*lease,member,1);
    wait("own OV1",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!guest.native_atmosphere_view(o)&&!old.native_atmosphere_view(lo));
    CHECK(!guest.request_native_atmosphere(o,wrong,grant)&&!guest.request_native_atmosphere(o,member,grant+1));
    CHECK(guest.request_native_atmosphere(o,member,grant)&&guest.request_native_atmosphere(o,member,grant));
    wait("fresh current sky and nearby actual zone",[&]{pump();auto v=guest.native_atmosphere_view(o);return v&&v->image->op==a::Op::burst_snapshot&&v->image->sample->sky.revision>1&&v->image->sample->zones&&*v->image->sample->zones==a::Zones{closest}&&
        v->idle_current&&v->image->sample->idle_particles&&*v->image->sample->idle_particles==a::IdleParticles{near_fx}&&v->image->sample->bursts&&*v->image->sample->bursts==a::BurstParticles{near_burst};});
    CHECK(!old.native_atmosphere_view(lo)&&!guest.environment()&&!guest.is_ready());

    // Source's old generation, changed sky data or a peer observer cannot manufacture authority.
    auto bad=sky;bad.sky_ms=1200;CHECK(!host.observe_native_atmosphere(host.ground_generation(),{bad,zones}));
    CHECK(!host.observe_native_atmosphere(host.ground_generation()+2,{sky,zones,particles,bursts})&&!guest.observe_native_atmosphere(1,{sky,zones,particles,bursts}));
    sky.effect="surge_day";sky.remaining_ms=18000;sky.shelter={ShelterPhase::target,{100,200,300}};zones.reset();particles.reset();bursts.reset();
    wait("actual host WFX and unavailable zone census",[&]{pump();auto v=guest.native_atmosphere_view(o);return v&&v->image->sample->sky.effect=="surge_day"&&v->image->sample->sky.shelter.phase==ShelterPhase::target&&v->has_shelter_distance&&v->shelter_m==4&&!v->image->sample->zones&&!v->image->sample->idle_particles&&!v->idle_current&&v->contact==a::ContactState::unknown;});
    // Actual canonical host shelter already exists. This fixture still has
    // only OV1, no acknowledged managed role/solved body: neither side may
    // manufacture inside/outside geometry, even with the correct guide.
    const auto observer_only=guest.native_guest_actor_view(o,member,grant);CHECK(observer_only);
    CHECK(!host.observe_native_shelter_contact(*lease,*observer_only,1,sky.shelter,true));
    CHECK(!guest.observe_native_shelter_contact(*lease,*observer_only,1,sky.shelter,true));
    source=false;
    wait("current source expires while canonical legacy sky continues",[&]{pump();return !guest.native_atmosphere_view(o)&&guest.native_guest_actor_view(o,member,grant);});
    CHECK(!guest.is_ready());source=true;sky.effect.clear();sky.remaining_ms=0;sky.shelter={};zones=a::Zones{};
    wait("actual WFX ended and complete empty near source",[&]{pump();auto v=guest.native_atmosphere_view(o);return v&&v->image->sample->sky.effect.empty()&&v->image->sample->zones&&v->image->sample->zones->empty();});
    proof.reset();guest.close();wait("old grant retires",[&]{pump();return !book.lease(o.token);});
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));o=open(guest);CHECK(!(o.token==original.token)&&guest.request_observer_pairing(o,member));
    wait("late pair",[&]{pump();return guest.observer_pairing_ready(o);});CHECK(host.enable_native_guest_actor_host());lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture2;proof=fixture2.proof(*lease,member,2);wait("late own descriptor",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!guest.native_atmosphere_view(original)&&guest.request_native_atmosphere(o,member,grant));
    wait("late live atmosphere not immutable BP sky",[&]{pump();auto v=guest.native_atmosphere_view(o);return v&&v->image->sample->sky.revision>5&&v->image->sample->sky.effect.empty();});
    source=false;host.fence_dropin();proof.reset();wait("withdraw exact owner",[&]{pump();return !guest.dropin_offer()&&!guest.native_atmosphere_view(o);});
    CHECK(!guest.id()&&!guest.ready()&&!guest.is_ready()&&host.sync_members().empty());
    std::cout<<"NATIVE_ATMOSPHERE_OV6_ENET_OK current host sky/WFX/shelter, actual near zone observation, stale/late join/fence, old mode isolated, no Ready\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

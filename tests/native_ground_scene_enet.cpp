#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace oxrmp;using namespace std::chrono;
namespace ng=native_guest_actor;namespace ground=native_ground_scene;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("OV5 ENet line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Local transport fixture, not a native stock CInventoryItem or GPU. The
// actual source separately validates its real host ownership and model.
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
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"ground-observed"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,old;std::uint16_t port=46976;while(port<47010&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<47010&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_environment(sky));CHECK(host.observe_journal({}));
    AgentState npc;npc.id=7;npc.section=8;npc.health=1000;npc.level=level;CHECK(host.observe_agent(npc));
    agent_roster::List members{{npc.id,AgentLife::alive}};CHECK(host.publish_agent_scan(true,members));
    bootstrap::BaselineId base{epoch,level,821,45000,1};CHECK(host.publish_dropin(profile,campaign,base));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)&&old.connect_dropin(port,profile,"127.0.0.1",true,true,false,true));
    observer_control::Book<Body> book;int server,scene,story;std::optional<ng::Evidence> proof;
    const auto q=corpse_pose::quantize({.7071068f,0,0,.7071068f});CHECK(q);
    const ground::Row kit{1,section_id("medkit"),{30,20,10},ground::Visual{model_id("equipment/medkit"),*q}},withheld{2,section_id("bread"),{40,20,10},{}};
    ground::Rows actual{kit,withheld};ground_loot::List source{{kit.token,kit.section,kit.cm},{withheld.token,withheld.section,withheld.cm}};
    const auto host_model=model_id("actors/hero_starter");visual_overlay::Row gear{0,host_model,section_id("wpn_pm"),0,{0,0,0},0,visual_overlay::Kind::idle};gear.addons_known=true;gear.addons=5;
    const auto host_visual=npc_scene::capture_host("actors/hero_starter",{0.f,0.f,0.f},{0.f,0.f,1.f});CHECK(host_visual);
    Pose pose;pose.look={0,0,1000};std::uint32_t stamps=0;bool capture_ground=true,observed=true,dead=false;
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(old.active())old.poll();host.enable_observer_actions_host(member);
        pose.sequence=++stamps;host.publish(pose);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);}
        CHECK(host.publish_agent_scan(true,members));
        if(host.capture_npc_models())CHECK(host.observe_npc_models(dead?std::map<std::uint64_t,std::uint64_t>{}:std::map<std::uint64_t,std::uint64_t>{{npc.id,model_id("actors/npc")}}));
        if(host.capture_npc_host())host.observe_npc_host(host_visual);
        if(host.capture_visual_overlay())CHECK(host.publish_visual_overlay({gear}));
        if(capture_ground)host.ground_publish(source);
        if(observed)host.observe_native_ground_scene(actual);
        if(proof)host.publish_guest_actor(*proof);
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    auto o=open(guest);const auto original=o,lo=open(old);CHECK(guest.request_observer_pairing(o,member));wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());auto lease=book.lease(o.token);CHECK(lease);auto grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture;proof=fixture.proof(*lease,member,1);
    wait("own OV1",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(host.native_ground_interests().empty()&&guest.native_ground_interests().empty());
    CHECK(!guest.native_ground_scene_view(o)&&!old.native_ground_scene_view(lo));
    CHECK(!guest.request_native_visual_scene(o,wrong,grant)&&!guest.request_native_visual_scene(o,member,grant+1));
    CHECK(guest.request_native_visual_scene(o,member,grant)&&guest.request_native_visual_scene(o,member,grant));
    wait("actual timed host ground and v3 visual",[&]{pump();guest.request_native_visual_scene(o,member,grant);auto g=guest.native_ground_scene_view(o);auto v=guest.visual_overlay_view(o);return g&&g->op==ground::Op::timed_snapshot&&g->source_age_ms<ground::source_ttl_ms&&g->rows==actual&&v&&v->rows.size()==1&&v->rows[0].addons_known&&v->rows[0].addons==5;});
    wait("old compatible v2",[&]{pump();auto v=old.visual_overlay_view(lo);return v&&v->rows.size()==1&&!v->rows[0].addons_known&&!v->rows[0].addons;});
    CHECK(host.native_ground_interests().size()==1&&!old.native_ground_scene_view(lo)&&!old.corpse_scene_view(lo)&&host.capture_corpse_scene());
    // Host source mismatch or forged position never becomes native ground data.
    auto wrong_rows=actual;wrong_rows[0].cm[0]++;CHECK(!host.observe_native_ground_scene(wrong_rows));CHECK(!guest.observe_native_ground_scene(actual));
    // Known stock attachment trimmed/removed: exact zero mask, not old state.
    gear.addons=0;wait("actual no scope/silencer/launcher",[&]{pump();auto v=guest.visual_overlay_view(o);return v&&v->rows.size()==1&&v->rows[0].addons_known&&!v->rows[0].addons;});
    // Transient source gap expires display, not a false pickup/retired token.
    observed=false;capture_ground=false;
    wait("missing native source explicitly hides",[&]{pump();return !guest.native_ground_scene_view(o);});
    observed=true;capture_ground=true;
    wait("actual same token reappears after source recovers",[&]{pump();auto g=guest.native_ground_scene_view(o);return g&&g->rows==actual;});
    // Real completed tracker withdrawal replaces the complete image. The
    // former token must not revive or suppress other still present items.
    source.erase(source.begin());actual.erase(actual.begin());
    wait("host actual pickup/withdrawal",[&]{pump();auto g=guest.native_ground_scene_view(o);return g&&g->rows==actual;});
    CHECK(!guest.ground_generation()&&guest.ground_peers().empty()&&!guest.ground_publish(source));
    // Existing grant-bound corpse observation can be enabled by OV5 without
    // turning the old movement-only visual observer into NPSD or Ready.
    npc.life=AgentLife::dead;npc.health=0;CHECK(host.observe_agent(npc));members[0].second=AgentLife::dead;dead=true;
    corpse_pose::Snapshot corpse;corpse.id=npc.id;corpse.model=model_id("actors/npc");corpse.rig=1;corpse.visible=1;corpse.bones=1;corpse.root=0;corpse.root_rotation=*q;corpse.pose.push_back({{},*q});
    wait("grant-bound corpse observation",[&]{pump();host.publish_corpse_scene({corpse});auto c=guest.corpse_scene_view(o);return c&&c->rows.size()==1&&c->rows[0]==corpse;});CHECK(!old.corpse_scene_view(lo));
    // Fresh native recipient on the same host baseline sees remaining item.
    proof.reset();guest.close();wait("old grant retires",[&]{pump();return !book.lease(o.token);});
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));o=open(guest);CHECK(!(o.token==original.token)&&guest.request_observer_pairing(o,member));
    wait("late pair",[&]{pump();return guest.observer_pairing_ready(o);});CHECK(host.enable_native_guest_actor_host());lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture2;proof=fixture2.proof(*lease,member,2);wait("late own descriptor",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!guest.native_ground_scene_view(original)&&guest.request_native_visual_scene(o,member,grant));
    wait("late exact ground custody census",[&]{pump();guest.request_native_visual_scene(o,member,grant);auto g=guest.native_ground_scene_view(o);return g&&g->op==ground::Op::timed_snapshot&&g->rows==actual;});
    source.clear();actual.clear();
    wait("actual complete empty differs from incomplete",[&]{pump();const auto g=guest.native_ground_scene_view(o);return g&&g->op==ground::Op::timed_snapshot&&g->rows.empty();});
    host.fence_dropin();proof.reset();wait("withdraw exact owner",[&]{pump();return !guest.dropin_offer()&&!guest.native_ground_scene_view(o);});
    CHECK(!guest.id()&&!guest.ready()&&!guest.is_ready()&&host.sync_members().empty());
    std::cout<<"NATIVE_GROUND_OV5_ENET_OK host exact ground metadata, actual v3 add-ons, old v2 unchanged, corpse, source gap, removal, late join, no stock pickup/Ready\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

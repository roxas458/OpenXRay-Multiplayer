#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace ni=native_npc_identity;namespace np=native_npc_perception;namespace nr=native_agent_roster;namespace wp=native_world_props;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("NPC identity ENet line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Exact recipient transport fixture. Native CSE/runtime capture is tested
// independently; no pretend GPU, actual retail NPC or Ready is created here.
namespace oxrmp::native_guest {
class Registry{
    lifetime::Owner registry_,actor_,client_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth,const companion_input::BodyPose& body){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),body,-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row,&body]{auto live=row;live.body=body;return std::optional<ng::Observation>(live);});
    }
};
}
struct Body{};
template<class F> void wait(const char* label,F f){const auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}throw std::runtime_error(std::string("wait: ")+label);}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"npc-identity"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,legacy;std::uint16_t port=46940;while(port<46975&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<46975&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_environment(sky));CHECK(host.observe_journal({}));
    std::map<std::uint64_t,std::uint64_t> meshes;agent_roster::List members;std::map<std::uint64_t,AgentState> npc_states;
    const auto uniform=model_id("actors/fixture_npc"),mutant_model=model_id("monsters/fixture_mutant");
    for(unsigned n=1;n<=15;++n){AgentState a;a.id=n;a.section=20+n;a.level=level;a.health=1000;a.yaw=90;a.position={int(10*n),0,100};
        a.kind=n==14?AgentKind::mutant:AgentKind::stalker;if(n!=14)a.name="Сталкер "+std::to_string(n);
        if(n==15){a.position={20000,0,100};a.name="Дальний";}
        CHECK(host.observe_agent(a));npc_states.emplace(n,a);members.emplace_back(n,AgentLife::alive);meshes.emplace(n,n==14?mutant_model:uniform);}
    // A real canonical alive NPC may not currently have a valid visible mesh.
    auto hidden=npc_states.at(15);hidden.id=16;hidden.name="Скрытый";CHECK(host.observe_agent(hidden));members.emplace_back(16,AgentLife::alive);
    CHECK(host.publish_agent_scan(true,members));const bootstrap::BaselineId base{epoch,level,821,45000,1};CHECK(host.publish_dropin(profile,campaign,base));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)&&legacy.connect_dropin(port,profile,"127.0.0.1",true));
    observer_control::Book<Body> book;int server,scene,story;std::optional<ng::Evidence> proof;
    std::optional<np::HostRows> perception;bool complete_scan=true;
    std::optional<wp::Rows> props;bool props_complete=true;
    companion_input::BodyPose actual_body{{1,2,3},9000,1000};
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(legacy.active())legacy.poll();host.enable_observer_actions_host(member);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,actual_body,-500);}
        CHECK(host.publish_agent_scan(complete_scan,complete_scan?members:agent_roster::List{}));if(host.capture_npc_models()){const auto ok=host.observe_npc_models(meshes);CHECK(ok==complete_scan);}
        if(proof)host.publish_guest_actor(*proof);
        if(perception&&host.capture_native_npc_perception())host.observe_native_npc_perception(host.ground_generation(),*perception);
        if(host.capture_native_world_props()){wp::VisibleIds visible;if(props_complete&&props)for(const auto& row:*props)visible.push_back(row.pose.id);
            CHECK(host.observe_native_world_props(host.ground_generation(),props_complete&&props?*props:wp::Rows{},props_complete&&bool(props),std::move(visible)));}
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    auto o=open(guest);const auto original_offer=o;wait("legacy scene",[&]{pump();return legacy.dropin_snapshot_complete();});const auto lo=*legacy.dropin_offer();
    CHECK(guest.request_observer_pairing(o,member));wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());auto lease=book.lease(o.token);CHECK(lease);auto grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture;proof=fixture.proof(*lease,member,1,actual_body);
    wait("own OV1",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    // Actual typed local prop observation stays independent from NPCs and
    // legacy peers. No real stock object/physics is synthesized by fixture.
    corpse_pose::Snapshot prop;prop.id=1;prop.model=model_id("physics/fixture_prop");prop.rig=3;prop.visible=1;prop.bones=1;
    prop.root_rotation={0,0,0,32767};prop.pose.push_back({{0,0,0},{0,0,0,32767}});
    auto distant_prop=prop;distant_prop.id=2;distant_prop.root_cm={20000,0,0};
    props=wp::Rows{{wp::Kind::physical,prop},{wp::Kind::container,distant_prop}};
    CHECK(!guest.native_world_props_view(o)&&!legacy.native_world_props_view(lo)&&!host.capture_native_world_props());
    CHECK(!guest.request_native_world_props(o,wrong,grant)&&!legacy.request_native_world_props(lo,member,grant));
    CHECK(guest.request_native_world_props(o,member,grant));
    wait("OV13 own near complete native props",[&]{pump();auto v=guest.native_world_props_view(o);auto centers=host.native_world_props_interests();
        return v&&v->rows.size()==1&&v->rows[0].pose.id==1&&centers.size()==1&&centers[0]==actual_body.position;});
    CHECK(!legacy.native_world_props_view(lo));
    props_complete=false;
    wait("OV13 incomplete source withdraws",[&]{pump();return !guest.native_world_props_view(o);});
    props_complete=true;(*props)[0].pose.root_cm[0]=100;
    wait("OV13 actual moved source repaired",[&]{pump();auto v=guest.native_world_props_view(o);return v&&v->rows.size()==1&&v->rows[0].pose.root_cm[0]==100;});
    const auto hidden_prop=props->front();props->erase(props->begin());
    wait("OV13 actual visible incarnation withdrawn",[&]{pump();auto v=guest.native_world_props_view(o);return !v||v->rows.empty();});
    props->insert(props->begin(),hidden_prop);
    wait("OV13 actual same birth reveals again",[&]{pump();auto v=guest.native_world_props_view(o);return v&&v->rows.size()==1&&v->rows[0]==hidden_prop;});
    CHECK(!guest.native_npc_identity_view(o)&&!legacy.native_npc_identity_view(lo));
    CHECK(!guest.native_agent_roster_supported(o)&&!legacy.native_agent_roster_supported(lo));
    CHECK(!guest.request_native_agent_roster(o,wrong,grant)&&!legacy.request_native_agent_roster(lo,member,grant));
    CHECK(guest.request_native_agent_roster(o,member,grant));
    wait("complete exact live 16-slot membership",[&]{pump();auto v=guest.native_agent_roster_view(o);return v&&v->complete&&v->rows.size()==16&&nr::life(v,16)==AgentLife::alive;});
    CHECK(guest.native_agent_roster_supported(o)&&!legacy.native_agent_roster_supported(lo));
    complete_scan=false;
    wait("explicit incomplete actual native census",[&]{pump();auto v=guest.native_agent_roster_view(o);return v&&!v->complete;});
    complete_scan=true;
    wait("complete actual scan repaired",[&]{pump();auto v=guest.native_agent_roster_view(o);return v&&v->complete&&nr::life(v,16)==AgentLife::alive;});
    CHECK(!guest.request_native_npc_identity(o,wrong,grant)&&!guest.request_native_npc_identity(o,member,grant+1));
    CHECK(!legacy.request_native_npc_identity(lo,member,grant));
    CHECK(guest.request_native_npc_identity(o,member,grant)&&guest.request_native_npc_identity(o,member,grant));
    wait("complete paged exact metadata",[&]{pump();const auto names=guest.native_npc_identity_view(o);return names&&names->rows.size()==14;});
    auto names=guest.native_npc_identity_view(o);const auto* first=ni::match(names,1,uniform);const auto* mutant=ni::match(names,14,mutant_model);
    CHECK(names&&first&&first->name=="Сталкер 1"&&mutant&&mutant->name.empty());
    CHECK(!ni::match(names,1,mutant_model)&&!legacy.native_npc_identity_view(lo));
    CHECK(!ni::match(names,15,uniform));
    CHECK(!guest.native_npc_perception_view(o)&&!legacy.native_npc_perception_view(lo));
    CHECK(!guest.request_native_npc_perception(o,wrong,grant)&&!guest.request_native_npc_perception(o,member,grant+1));
    CHECK(!legacy.request_native_npc_perception(lo,member,grant));
    CHECK(guest.request_native_npc_perception(o,member,grant)&&guest.request_native_npc_perception(o,member,grant));
    const auto identity=ng::game_identity(*guest.native_guest_actor_view(o,member,grant));
    perception=np::HostRows{{1,uniform,np::Target::story,true,{}},{14,mutant_model,np::Target::managed,false,identity},{15,uniform,np::Target::other,true,{}}};
    wait("actual host target projection",[&]{pump();auto v=guest.native_npc_perception_view(o);auto* a=np::match(v,1,uniform);auto* b=np::match(v,14,mutant_model);
        return a&&a->engagement==np::Engagement::story&&a->visible&&!b&&!np::match(v,15,uniform);});
    CHECK(!legacy.native_npc_perception_view(lo)); // OV1 alone is not admitted managed targeting
    (*perception)[1].target=np::Target::other;(*perception)[1].managed.reset();
    wait("actual other target",[&]{pump();auto v=guest.native_npc_perception_view(o);auto* b=np::match(v,14,mutant_model);return b&&b->engagement==np::Engagement::other&&!b->visible;});
    const auto observed_cycle=np::capture_cycle(np::creature_clip("stand_run_fwd_0"),.2f,1.3f,1.2f,false);CHECK(observed_cycle);
    (*perception)[1].cycle=observed_cycle;
    (*perception)[1].target=np::Target::unknown;(*perception)[1].visible=false;
    wait("negotiated actual native creature cycle with unknown target",[&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* b=np::match(v,14,mutant_model);
        return v&&v->op==np::Op::sight_snapshot&&b&&b->cycle==observed_cycle&&b->engagement==np::Engagement::unknown;});
    (*perception)[1].cycle->at_ms=900;
    wait("same stock creature clip actual phase corrected",[&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* b=np::match(v,14,mutant_model);return b&&b->cycle&&b->cycle->at_ms==900;});
    const auto leg_cycle=np::capture_cycle(np::creature_clip("norm_walk_ls_0"),.4f,1.3f,1.f,false,2);CHECK(leg_cycle);
    (*perception)[0].cycle=leg_cycle;
    wait("exact ordinary stalker authored leg cycle",[&]{pump();std::uint16_t age=0;auto v=guest.native_npc_perception_cycle_view(o,&age);auto* a=np::match(v,1,uniform);
        return v&&v->op==np::Op::sight_snapshot&&a&&a->cycle==leg_cycle&&age<np::cycle_ttl_ms;});
    const auto head=np::capture_cycle(np::creature_clip("head_talk_0"),.15f,.8f,1.f,false,1);
    const auto torso=np::capture_cycle(np::creature_clip("norm_torso_0_aim_0"),.7f,1.1f,1.f,false,3);
    CHECK(head&&torso);(*perception)[0].extra={*head,*torso};
    wait("actual independently authored stalker leg, torso and head", [&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* a=np::match(v,1,uniform);
        return v&&v->op==np::Op::sight_snapshot&&a&&a->cycle==leg_cycle&&a->extra==(*perception)[0].extra;});
    const auto body=np::capture_cycle(np::creature_clip("norm_escape_0"),.15f,1.3f,1.2f,false,2,true);
    CHECK(body);auto body_legs=*body;body_legs.part=3;
    (*perception)[0].cycle=body;(*perception)[0].extra={*head,body_legs};
    wait("actual negotiated stock global/script group", [&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* a=np::match(v,1,uniform);
        return v&&v->op==np::Op::sight_snapshot&&a&&a->cycle==body&&a->extra==(*perception)[0].extra;});
    auto bad_group=*perception;bad_group[0].extra[1].clip++;CHECK(!host.observe_native_npc_perception(host.ground_generation(),bad_group));
    (*perception)[0].cycle=leg_cycle;(*perception)[0].extra={*head,*torso};
    wait("withdrawn global group restores genuine ordinary parts", [&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* a=np::match(v,1,uniform);
        return v&&a&&a->cycle==leg_cycle&&a->extra==(*perception)[0].extra;});
    const auto identity_q=corpse_pose::quantize({0.f,0.f,0.f,1.f});
    const auto gaze_q=corpse_pose::quantize({0.f,.70710678f,0.f,.70710678f});
    CHECK(identity_q&&gaze_q);
    np::SightPose sight{777,{8,9,5},{*gaze_q,*identity_q,*identity_q}};
    (*perception)[0].sight=sight;
    wait("actual negotiated stock sight callback inputs", [&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* a=np::match(v,1,uniform);
        return v&&v->op==np::Op::sight_snapshot&&a&&a->sight&&*a->sight==sight;});
    auto bad_sight=*perception;bad_sight[1].cycle.reset();bad_sight[1].extra.clear();bad_sight[1].sight=sight;
    CHECK(!host.observe_native_npc_perception(host.ground_generation(),bad_sight)); // sight cannot attach to a mutant
    (*perception)[0].sight.reset();
    wait("explicit stock sight withdrawal", [&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* a=np::match(v,1,uniform);
        return v&&a&&!a->sight&&a->cycle==leg_cycle;});
    auto bad_extra=*perception;bad_extra[1].cycle.reset();bad_extra[1].extra={*torso};CHECK(!host.observe_native_npc_perception(host.ground_generation(),bad_extra));
    auto wrong_kind=*perception;wrong_kind[1].cycle=leg_cycle;CHECK(!host.observe_native_npc_perception(host.ground_generation(),wrong_kind));
    (*perception)[0].cycle.reset();(*perception)[0].extra.clear();(*perception)[1].cycle.reset();(*perception)[1].target=np::Target::other;
    wait("actual native cycle withdrawn",[&]{pump();auto v=guest.native_npc_perception_cycle_view(o);auto* b=np::match(v,14,mutant_model);return b&&!b->cycle;});
    auto unknown=*perception;unknown[0].model=mutant_model;CHECK(!host.observe_native_npc_perception(host.ground_generation(),unknown));
    perception.reset();
    wait("stopped actual perception withdraws while OV1 remains",[&]{pump();return guest.native_guest_actor_view(o,member,grant)&&!np::match(guest.native_npc_perception_view(o),1,uniform);});
    // Current native own body, not the initial descriptor's foot, selects
    // nearby names. Distant NPC remains the exact same live host incarnation.
    actual_body.position[0]=20000;
    wait("actual native body moved to distant live identity",[&]{pump();auto v=guest.native_npc_identity_view(o);auto r=ni::match(v,15,uniform);return r&&r->name=="Дальний"&&!ni::match(v,1,uniform);});
    wait("OV13 actual recipient changes relevance",[&]{pump();auto v=guest.native_world_props_view(o);return v&&v->rows.size()==1&&v->rows[0].pose.id==2;});
    actual_body.position[0]=1;
    wait("actual native body returned",[&]{pump();auto v=guest.native_npc_identity_view(o);return ni::match(v,1,uniform)&&!ni::match(v,15,uniform);});
    // Stable name heartbeat must preserve complete image and avoid flicker.
    auto stable_names=guest.native_npc_identity_view(o);
    const auto pulse_end=steady_clock::now()+milliseconds(2100);
    while(steady_clock::now()<pulse_end){pump();CHECK(guest.native_npc_identity_view(o)==stable_names);std::this_thread::sleep_for(milliseconds(3));}

    // Host reuses same physical campaign slot with a new incarnation and a
    // new name, AFTER original immutable join snapshot. Never alias old ID.
    auto old=npc_states.at(1);old.life=AgentLife::retired;old.health=0;CHECK(host.observe_agent(old));
    auto spawned=old;spawned.id=1+max_campaign_agents;spawned.life=AgentLife::alive;spawned.health=1000;spawned.name="Новый сталкер";
    CHECK(host.observe_agent(spawned));members.erase(members.begin());members.emplace_back(spawned.id,AgentLife::alive);meshes.erase(1);meshes.emplace(spawned.id,uniform);
    wait("new incarnation and actual name",[&]{pump();auto view=guest.native_npc_identity_view(o);auto poses=guest.npc_scene_view(o);return view&&poses&&
        !ni::match(view,1,uniform)&&ni::match(view,spawned.id,uniform)&&ni::match(view,spawned.id,uniform)->name==spawned.name&&
        std::find_if(poses->rows.begin(),poses->rows.end(),[&](const auto& r){return r.id==spawned.id;})!=poses->rows.end();});
    wait("new exact slot including unrendered identity",[&]{pump();auto v=guest.native_agent_roster_view(o);return v&&v->complete&&!nr::life(v,1)&&nr::life(v,spawned.id)==AgentLife::alive&&nr::life(v,16)==AgentLife::alive;});
    hidden.life=AgentLife::dead;hidden.health=0;CHECK(host.observe_agent(hidden));
    for(auto& row:members)if(row.first==16)row.second=AgentLife::dead;
    wait("actual unrendered death",[&]{pump();auto v=guest.native_agent_roster_view(o);return nr::life(v,16)==AgentLife::dead;});
    hidden.life=AgentLife::retired;CHECK(host.observe_agent(hidden));members.erase(std::remove_if(members.begin(),members.end(),[](const auto& row){return row.first==16;}),members.end());
    wait("explicit terminal retired slot",[&]{pump();return nr::life(guest.native_agent_roster_view(o),16)==AgentLife::retired;});
    // Name changes on same actual host entity; no old local or guessed label.
    spawned.name="Сева Рыжий";CHECK(host.observe_agent(spawned));
    wait("same incarnation renamed by host",[&]{pump();auto v=guest.native_npc_identity_view(o);auto r=ni::match(v,spawned.id,uniform);return r&&r->name==spawned.name;});
    // Another actual pending ENet client after prior one disconnects joins
    // this same already-running immutable baseline, gets CURRENT name set.
    proof.reset();guest.close();wait("old link retired",[&]{pump();return !book.lease(o.token);});
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));o=open(guest);
    CHECK(!(o.token==original_offer.token)&&guest.request_observer_pairing(o,member));wait("late pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host());lease=book.lease(o.token);CHECK(lease);grant=guest.observer_control_view(o)->grant_serial;
    native_guest::Registry fixture2;proof=fixture2.proof(*lease,member,2,actual_body);
    wait("late own descriptor",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});
    CHECK(!guest.native_npc_identity_view(original_offer)&&!guest.native_npc_identity_view(o)&&guest.request_native_npc_identity(o,member,grant));
    wait("late current names",[&]{pump();auto v=guest.native_npc_identity_view(o);const auto* row=ni::match(v,spawned.id,uniform);return row&&row->name==spawned.name&&!ni::match(v,1,uniform);});
    CHECK(!guest.native_agent_roster_supported(original_offer)&&!guest.native_agent_roster_supported(o)&&guest.request_native_agent_roster(o,member,grant));
    wait("late current complete canonical membership, including last retired slot",[&]{pump();auto v=guest.native_agent_roster_view(o);return v&&v->complete&&nr::life(v,16)==AgentLife::retired&&nr::life(v,spawned.id)==AgentLife::alive&&!nr::life(v,1);});
    CHECK(!guest.native_world_props_view(original_offer)&&!guest.native_world_props_view(o)&&guest.request_native_world_props(o,member,grant));
    wait("OV13 late current actual near source",[&]{pump();auto v=guest.native_world_props_view(o);return v&&v->rows.size()==1&&v->rows[0].pose.id==1&&v->rows[0].pose.root_cm[0]==100;});
    // Exact lease withdrawal must immediately hide stale name view.
    host.fence_dropin();proof.reset();wait("old metadata withdrawn",[&]{pump();return !guest.dropin_offer()&&!guest.native_npc_identity_view(o)&&!guest.native_agent_roster_supported(o)&&!guest.native_agent_roster_view(o)&&!guest.native_world_props_view(o);});
    CHECK(!guest.id()&&!guest.ready()&&!guest.is_ready()&&host.sync_members().empty());
    std::cout<<"NATIVE_NPC_IDENTITY_ENET_OK exact subscribed OV3 pages, new incarnation, changed host name, late join, legacy, fence refusal and actual OV10 source withdrawal\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace nc=native_combat;namespace vo=visual_overlay;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("OV9 stream line ")+std::to_string(__LINE__)+": " #x);}while(false)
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
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"combat-observed"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};auto member=*personal::bind_guest(profile,campaign,{5,17}),wrong=*personal::bind_guest(profile,campaign,{5,18});
    Endpoint host,guest,old;std::uint16_t port=47070,guest_port{};const bool wan=argc==3;
    if(wan){port=std::uint16_t(std::stoul(argv[1]));guest_port=std::uint16_t(std::stoul(argv[2]));CHECK(port>1024&&guest_port>1024&&port!=guest_port&&host.listen_dropin(port,profile,825));}
    else{CHECK(argc==1);while(port<47100&&!host.listen_dropin(port,profile,825))++port;CHECK(port<47100);guest_port=port;}
    CHECK(host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));CHECK(host.observe_journal({}));
    AgentState npc;npc.id=7;npc.section=8;npc.health=1000;npc.level=level;CHECK(host.observe_agent(npc));agent_roster::List members{{npc.id,AgentLife::alive}};
    std::vector<AgentState> crowded;for(std::uint64_t id=20;id<42;++id){auto distant=npc;distant.id=id;distant.position={20000+std::int32_t(id)*100,0,0};
        CHECK(host.observe_agent(distant));members.emplace_back(id,AgentLife::alive);crowded.push_back(distant);}
    auto nearby=npc;nearby.id=200;nearby.position={350,0,0};CHECK(host.observe_agent(nearby));members.emplace_back(nearby.id,AgentLife::alive);crowded.push_back(nearby);
    CHECK(host.publish_agent_scan(true,members));
    bootstrap::BaselineId base{epoch,level,821,45000,1};CHECK(host.publish_dropin(profile,campaign,base));
    CHECK(guest.connect_dropin(guest_port,profile,"127.0.0.1",true,true,true,false,true)&&old.connect_dropin(port,profile,"127.0.0.1",true,true,false,true));
    observer_control::Book<Body> book;int server,scene,story;std::optional<ng::Evidence> proof;std::optional<nr::HostEvidence> role;
    nr::Solved solved{455,1};const auto model=model_id("actors/hero_starter"),gun=section_id("wpn_pm"),mesh=model_id("weapons/pm/model");
    const auto host_visual=npc_scene::capture_host("actors/hero_starter",{0.f,0.f,0.f},{0.f,0.f,1.f});CHECK(host_visual);
    vo::Row actual_host{0,model,gun,0,host_visual->cm,host_visual->yaw,vo::Kind::idle,true,5,vo::StockState{vo::Kind::aim,vo::clip_id("norm_torso_1_aim_0",vo::Kind::aim),mesh,1000,true}};
    vo::Row actual_npc{npc.id,model,gun,0,npc.position,npc.yaw,vo::Kind::idle,true,0,vo::StockState{vo::Kind::fire,0,mesh,1000,false}};
    const auto attack=vo::clip_id("norm_torso_1_attack_1",vo::Kind::fire),aim=vo::clip_id("norm_torso_1_aim_0",vo::Kind::aim);CHECK(attack&&aim);
    std::map<std::uint64_t,std::uint64_t> models{{npc.id,model}};
    std::vector<vo::Row> crowded_rows;
    for(const auto& agent:crowded){models.emplace(agent.id,model);crowded_rows.push_back({agent.id,model,gun,attack,agent.position,agent.yaw,vo::Kind::fire,true,0,
        vo::StockState{vo::Kind::fire,attack,mesh,1000,false}});}
    Pose pose;pose.look={0,0,1000};std::uint32_t stamps=0;bool capture=true,role_live=true,publish_subject=false,dense=false;
    std::optional<observer_control::Lease> subject_lease;std::optional<ng::Observation> subject;
    auto sample_managed=[&]{return nc::ManagedSample{*subject_lease,*subject,solved.step,model,gun,{vo::Kind::reload,vo::clip_id("norm_torso_1_reload_0",vo::Kind::reload),mesh,1000,false},0,73};};
    auto pump=[&]{host.poll();if(guest.active())guest.poll();if(old.active())old.poll();host.enable_observer_actions_host(member);
        pose.sequence=++stamps;host.publish(pose);
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);}
        CHECK(host.publish_agent_scan(true,members));
        if(host.capture_npc_models())CHECK(host.observe_npc_models(models));
        if(host.capture_npc_host())host.observe_npc_host(host_visual);
        if(capture&&host.capture_visual_overlay()){
            auto rows=std::vector<vo::Row>{actual_host,actual_npc};if(dense)rows.insert(rows.end(),crowded_rows.begin(),crowded_rows.end());
            CHECK(host.publish_visual_overlay(std::move(rows)));
        }
        if(proof)host.publish_guest_actor(*proof);
        if(role){++solved.step;host.publish_native_guest_role(*role);}
        if(publish_subject&&subject_lease&&subject){host.publish_observer_scene({{*subject_lease,subject->body,model,false,Direction::forward}});host.publish_native_managed_combat({sample_managed()});}
        CHECK(host.sync_members().empty());};
    auto open=[&](Endpoint& g){wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});const auto o=*g.dropin_offer();
        CHECK(g.request_observer_control(o));wait("body",[&]{pump();return bool(g.observer_control_view(o));});return o;};
    auto o=open(guest);const auto lo=open(old);CHECK(guest.request_observer_pairing(o,member));wait("pair",[&]{pump();return guest.observer_pairing_ready(o);});
    CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());subject_lease=book.lease(o.token);CHECK(subject_lease);const auto grant=guest.observer_control_view(o)->grant_serial;
    ng::GameClock clock{86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false};
    native_guest::Registry fixture;proof=fixture.proof(*subject_lease,member,1,[&]{return std::optional<ng::GameClock>(clock);});
    wait("own OV1",[&]{pump();return bool(guest.native_guest_actor_view(o,member,grant));});subject=*guest.native_guest_actor_view(o,member,grant);
    CHECK(!guest.native_combat_view(o)&&!old.native_combat_view(lo));
    CHECK(!guest.request_native_combat(o,wrong,grant)&&!guest.request_native_combat(o,member,grant+1));
    CHECK(guest.request_native_combat(o,member,grant)&&guest.request_native_combat(o,member,grant));
    wait("current stock observed world visual",[&]{pump();guest.request_native_combat(o,member,grant);auto v=guest.native_combat_view(o);const auto* h=nc::match(v,nc::Domain::host,0,model);const auto* n=nc::match(v,nc::Domain::npc,npc.id,model);return v&&v->op==nc::Op::weapon_mount_snapshot&&v->source_age_ms.size()==2&&v->rows.size()==2&&h&&n&&h->stock.kind==vo::Kind::aim&&n->stock.kind==vo::Kind::fire;});
    wait("old wire deliberately excludes new actual state",[&]{pump();auto v=old.visual_overlay_view(lo);return v&&v->rows.size()==2&&!v->rows[0].actual&&v->rows[0].kind==vo::Kind::idle;});
    CHECK(!old.native_combat_view(lo)&&!host.publish_native_managed_combat({sample_managed()})); // no admitted role, no local/remote visual authority
    // A real later reliable heartbeat from the unchanged, still valid native
    // sample must carry its original nonzero age, not manufacture a new clip.
    capture=false;
    wait("same aged stock combat repair",[&]{pump();const auto v=guest.native_combat_view(o);return v&&v->op==nc::Op::weapon_mount_snapshot&&v->rows.size()==2&&v->source_age_ms.size()==2&&
        std::all_of(v->source_age_ms.begin(),v->source_age_ms.end(),[](auto age){return age>=150&&age<nc::source_ttl_ms;});});
    capture=true;
    wait("new genuine stock capture",[&]{pump();const auto v=guest.native_combat_view(o);return v&&v->op==nc::Op::weapon_mount_snapshot&&v->rows.size()==2&&v->source_age_ms.size()==2&&
        std::all_of(v->source_age_ms.begin(),v->source_age_ms.end(),[](auto age){return age<100;});});
    // The test-only source supplies simulated receipt observations, never a
    // stock input or projectile. The actual engine source is separately
    // fenced behind the primary-thread post-AddBullet ownership proof.
    wait("explicit actual shot subscription",[&]{pump();return host.capture_native_combat_shots();});
    const auto no_clip=nc::from_world(actual_npc);CHECK(no_clip&&no_clip->stock.kind==vo::Kind::fire);
    CHECK(!host.record_native_combat_shot(host.ground_generation()+1,*no_clip));
    CHECK(!host.record_native_combat_shot(host.ground_generation(),*nc::from_world(actual_host)));
    // The local delayed relay drops the first disposable receipt and delays
    // the second beyond a newer reliable anchor. Neither must replay.
    std::uint64_t first_live_serial=1;
    if(wan){for(unsigned n=0;n<2;++n){
        CHECK(host.record_native_combat_shot(host.ground_generation(),*no_clip));
        const auto until=steady_clock::now()+milliseconds(750);
        while(steady_clock::now()<until){pump();CHECK(guest.native_combat_shots_view(o).empty());std::this_thread::sleep_for(milliseconds(2));}
        ++first_live_serial;
    }}
    CHECK(host.record_native_combat_shot(host.ground_generation(),*no_clip));
    wait("actual shot receipt without fabricated clip",[&]{pump();const auto rows=guest.native_combat_shots_view(o);return rows.size()==1&&rows.front().id==npc.id&&!rows.front().clip&&rows.front().serial==first_live_serial;});
    CHECK(old.native_combat_shots_view(lo).empty());
    actual_npc.kind=vo::Kind::fire;actual_npc.clip=attack;actual_npc.actual->clip=attack;
    wait("observed exact native fire clip",[&]{pump();const auto v=guest.native_combat_view(o);const auto* n=nc::match(v,nc::Domain::npc,npc.id,model);return n&&n->stock.clip==attack;});
    const auto with_clip=nc::from_world(actual_npc);CHECK(with_clip&&host.record_native_combat_shot(host.ground_generation(),*with_clip));
    CHECK(host.record_native_combat_shot(host.ground_generation(),*with_clip));
    wait("two distinct ordered fixture shot receipts",[&]{pump();const auto v=guest.native_combat_view(o);const auto shots=guest.native_combat_shots_view(o);return nc::matching_shot(nc::match(v,nc::Domain::npc,npc.id,model),shots)==first_live_serial+2;});
    const auto anchored_sequence=guest.native_combat_view(o)->sequence;
    actual_npc.kind=vo::Kind::idle;actual_npc.clip=0;actual_npc.actual=vo::StockState{vo::Kind::aim,aim,mesh,1000,true};
    wait("disposable shot invalidated by newer exact snapshot",[&]{pump();const auto v=guest.native_combat_view(o);const auto* n=nc::match(v,nc::Domain::npc,npc.id,model);
        return v&&v->sequence>anchored_sequence&&n&&n->stock.kind==vo::Kind::aim&&guest.native_combat_shots_view(o).empty();});
    actual_npc.actual=vo::StockState{vo::Kind::fire,0,mesh,1000,false};
    wait("genuine new exact stock capture without old shot replay",[&]{pump();const auto v=guest.native_combat_view(o);const auto* n=nc::match(v,nc::Domain::npc,npc.id,model);
        return n&&n->stock.kind==vo::Kind::fire&&guest.native_combat_shots_view(o).empty();});
    dense=true;
    wait("nearest actual combat despite dense far census",[&]{pump();const auto v=guest.native_combat_view(o);const auto* shooter=nc::match(v,nc::Domain::npc,nearby.id,model);
        return shooter&&shooter->stock.kind==vo::Kind::fire&&shooter->stock.clip==attack&&v->rows.size()==3&&
            std::none_of(v->rows.begin(),v->rows.end(),[](const auto& row){return row.domain==nc::Domain::npc&&row.id>=20&&row.id<42;});});
    wait("old fixed-budget projection",[&]{pump();const auto v=old.visual_overlay_view(lo);return v&&v->rows.size()==vo::max_rows&&
        std::none_of(v->rows.begin(),v->rows.end(),[&](const auto& row){return row.id==nearby.id;});});
    dense=false;
    wait("normal exact visual set restored",[&]{pump();const auto v=guest.native_combat_view(o);return v&&v->rows.size()==2;});
    // In current host fixture only one pairing exists: a real subject must be
    // admitted by exact owner proof, but never appears in its own receipt.
    CHECK(guest.request_native_guest_game(o,member,grant));wait("own OV2",[&]{pump();return bool(guest.native_guest_game_view(o,member,grant));});
    lifetime::Owner local_scene,local_actor,local_game;nr::LocalSource local{local_scene.mark(),local_actor.mark(),local_game.mark(),guest.dropin_link_lifetime()};
    CHECK(guest.request_native_guest_role(o,member,grant,local));wait("exact requested role",[&]{pump();return bool(host.native_guest_role_request(*subject_lease));});
    role=fixture.role(*subject_lease,member,*host.native_guest_role_request(*subject_lease),[&]()->std::optional<nr::Solved>{return role_live?std::optional<nr::Solved>(solved):std::nullopt;});
    wait("role candidate",[&]{pump();return bool(guest.native_guest_role_view(o,member,grant,local));});
    CHECK(!host.publish_native_managed_combat({sample_managed()})); // candidate alone never authorizes
    CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
    wait("actual role ACK",[&]{pump();guest.acknowledge_native_guest_role(o,member,grant,local);return bool(host.native_guest_role_current(*subject_lease));});
    CHECK(host.publish_native_managed_combat({sample_managed()}));auto false_body=sample_managed();false_body.actor.body.position[0]++;CHECK(!host.publish_native_managed_combat({false_body}));
    auto false_held=sample_managed();false_held.native_item=0;CHECK(!host.publish_native_managed_combat({false_held}));
    false_held=sample_managed();false_held.native_item=false_held.actor.id;CHECK(!host.publish_native_managed_combat({false_held}));
    CHECK(host.publish_native_managed_combat({sample_managed()}));
    publish_subject=true;const auto start=steady_clock::now();while(steady_clock::now()-start<milliseconds(450)){pump();guest.acknowledge_native_guest_role(o,member,grant,local);std::this_thread::sleep_for(milliseconds(2));}
    auto view=guest.native_combat_view(o);CHECK(view&&view->rows.size()==2&&!nc::match(view,nc::Domain::companion,grant,model));
    // Native phase shares the exact actual held/reload snapshot. The old
    // ON observer still gets only its legacy clip/gear projection.
    const auto before_reload=actual_npc;
    actual_npc.kind=vo::Kind::reload;actual_npc.clip=vo::clip_id("norm_torso_1_reload_0",vo::Kind::reload);
    actual_npc.actual=vo::StockState{vo::Kind::reload,actual_npc.clip,mesh,1000,false,vo::capture_reload_phase(.5f,1.5f,1.f,2)};
    wait("same observed reload phase",[&]{pump();guest.acknowledge_native_guest_role(o,member,grant,local);const auto v=guest.native_combat_view(o);
        const auto* row=nc::match(v,nc::Domain::npc,npc.id,model);const auto overlay=nc::renderer_overlay(v,row);
        return row&&row->stock.reload_phase==actual_npc.actual->reload_phase&&overlay&&overlay->reload_phase_age_ms&&overlay->reload_phase_sequence==v->sequence;});
    actual_npc.actual->weapon_mount=vo::WeaponMount{81,92,3,7,true};
    wait("same observed native back mount",[&]{pump();guest.acknowledge_native_guest_role(o,member,grant,local);const auto v=guest.native_combat_view(o);
        const auto* row=nc::match(v,nc::Domain::npc,npc.id,model);const auto overlay=nc::renderer_overlay(v,row);
        return row&&overlay&&overlay->actual->weapon_mount==actual_npc.actual->weapon_mount;});
    actual_npc.actual->weapon_mount.reset();
    wait("actual native mount withdrawn",[&]{pump();guest.acknowledge_native_guest_role(o,member,grant,local);const auto v=guest.native_combat_view(o);
        const auto* row=nc::match(v,nc::Domain::npc,npc.id,model);return row&&!row->stock.weapon_mount;});
    actual_npc=before_reload;
    // Real state can be known without an active clip. Rendering never invents
    // an animation or a tactical/gameplay event from the state alone.
    actual_host.actual=vo::StockState{vo::Kind::reload,0,mesh,1000,false};
    wait("real action without clip",[&]{pump();guest.acknowledge_native_guest_role(o,member,grant,local);auto v=guest.native_combat_view(o);const auto* row=nc::match(v,nc::Domain::host,0,model);return row&&row->stock.kind==vo::Kind::reload&&!row->stock.clip&&nc::overlay(*row)->kind==vo::Kind::idle;});
    role_live=false;publish_subject=false;capture=false;
    wait("actual source withdrawal",[&]{pump();auto v=guest.native_combat_view(o);return v&&v->rows.empty();});
    CHECK(!host.publish_native_managed_combat({sample_managed()}));
    capture=true;wait("actual live world scan returns under same recipient",[&]{pump();const auto v=guest.native_combat_view(o);return v&&!v->rows.empty();});
    proof.reset();role.reset(); // OV1 source withdrawal, but the observer lease/offer itself still exists
    wait("timed ownership survives own actor withdrawal",[&]{pump();const auto v=guest.native_combat_view(o);return guest.dropin_offer()&&guest.observer_control_view(o)&&
        !guest.native_guest_actor_view(o,member,grant)&&v&&v->op==nc::Op::weapon_mount_snapshot&&v->rows.empty()&&guest.native_combat_shots_view(o).empty();});
    CHECK(!old.native_combat_view(lo));
    host.fence_dropin();wait("exact recipient revoked",[&]{pump();return !guest.dropin_offer()&&!guest.native_combat_view(o)&&guest.native_combat_shots_view(o).empty();});
    CHECK(!guest.id()&&!guest.ready()&&!guest.is_ready()&&host.sync_members().empty());
    std::cout<<"NATIVE_COMBAT_OV9_ENET_OK actual stock visual state, no old wire leak, candidate/ACK exact and no self/false managed body, withdrawal\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

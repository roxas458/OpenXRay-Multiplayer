#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <chrono>
#include <string>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <memory>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace nd=native_guest_dialogue;namespace na=native_guest_action;
namespace ns=native_ground_scene;namespace ni=native_npc_identity;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("managed party line ")+std::to_string(__LINE__)+": " #x);}while(false)

namespace oxrmp::native_guest {
// Owner-thread test sources only, not stock actors or a gameplay admission.
class Registry{
    lifetime::Owner registry_,actor_,client_,role_,controller_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth,int cm){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),{{cm,2,3},9000,1000},-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row]{return std::optional<ng::Observation>(row);},[]{
            return std::optional<ng::GameClock>({86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false});});
    }
    nr::HostEvidence role(const observer_control::Lease& lease,const personal::Binding& member,const nr::Scope& exact,nr::Solved& solved){
        return nr::HostEvidence(nr::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),controller_.mark()),
            lease,member,exact,[&solved]{return std::optional<nr::Solved>(solved);});
    }
};
}
struct Body{};
struct Guest {
    Endpoint ep;personal::Binding binding;std::uint64_t birth;int cm;
    std::optional<bootstrap::Offer> offer;std::optional<observer_control::Lease> lease;
    std::uint64_t grant{};native_guest::Registry source;
    lifetime::Owner scene,actor,game;std::optional<nr::LocalSource> local;
    nr::Solved solved;std::optional<ng::Evidence> proof;std::optional<nr::HostEvidence> role;bool ack_paused=false;
    Guest(personal::Binding b,std::uint64_t born,int x):binding(std::move(b)),birth(born),cm(x),solved{1000+born,1}{}
    std::optional<ng::View> actor_view()const{return offer?ep.native_guest_actor_view(*offer,binding,grant):std::nullopt;}
    std::optional<nr::Frame> role_view()const{return offer&&local?ep.native_guest_role_view(*offer,binding,grant,*local):std::nullopt;}
};
template<class F> void wait(const char* label,F f,seconds timeout=seconds(6)){
    const auto end=steady_clock::now()+timeout;
    while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}
    throw std::runtime_error(std::string("wait: ")+label);
}
int main(int argc,char** argv)try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"managed-party"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};
    const auto fox=*personal::bind_guest(profile,campaign,{5,17}),raven=*personal::bind_guest(profile,campaign,{5,18});
    std::vector<personal::Binding> expected{fox,raven};
    Endpoint host,duplicate;std::uint16_t port=46910,fp{},rp{};
    if(argc==4){
        port=std::uint16_t(std::stoul(argv[1]));fp=std::uint16_t(std::stoul(argv[2]));rp=std::uint16_t(std::stoul(argv[3]));
        CHECK(port>1024&&fp>1024&&rp>1024&&port!=fp&&port!=rp&&fp!=rp&&host.listen_dropin(port,profile,825));
    }else{
        CHECK(argc==1);while(port<46940&&!host.listen_dropin(port,profile,825))++port;CHECK(port<46940);fp=rp=port;
    }
    CHECK(host.ready()&&host.enable_observer_control_host());
    auto a=std::make_unique<Guest>(fox,1,1),b=std::make_unique<Guest>(raven,2,5);
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    AgentState npc;npc.id=71;npc.story=19;npc.section=9;npc.level=level;npc.health=1000;npc.name="Guide";
    JournalBook journal;journal.rows.push_back({{17,66,0},0,QuestPhase::active,true,"Meet Guide","Speak at camp"});
    agent_roster::List members{{npc.id,npc.life}};
    const auto host_model=model_id("actors/host"),companion_model=model_id("actors/companion");
    CHECK(host.set_identity({"Ведущий",0}));
    const auto model=model_id("actors/npc");std::map<std::uint64_t,std::uint64_t> meshes{{npc.id,model}};
    ns::Rows drops{{1,section_id("medkit"),{30,20,10},{}}};
    ground_loot::List source{{1,section_id("medkit"),{30,20,10}}};
    CHECK(host.observe_environment(sky)&&host.observe_journal(journal)&&host.observe_agent(npc)&&
        host.publish_agent_scan(true,members)&&host.publish_dropin(profile,campaign,{epoch,level,821,45000,1}));
    auto connect=[&](Guest& g,std::uint16_t at){CHECK(g.ep.connect_dropin(at,profile,"127.0.0.1",true,true,true,false,true));};
    connect(*a,fp);connect(*b,rp);
    observer_control::Book<Body> book;int server,scene,story;Pose pose;pose.look={0,0,1000};std::uint32_t seq=0;bool scan_complete=true;
    auto pump=[&]{
        host.poll();for(auto* g:{a.get(),b.get()})if(g->ep.active())g->ep.poll();if(duplicate.active())duplicate.poll();
        CHECK(host.enable_observer_party_actions_host(expected));
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);
        }
        host.observe_agent(npc);CHECK(host.publish_agent_scan(scan_complete,members));host.observe_journal(journal);
        if(host.capture_npc_models())CHECK(host.observe_npc_models(meshes)==scan_complete);
        pose.sequence=++seq;host.publish(pose);host.ground_publish(source);host.observe_native_ground_scene(drops);
        for(auto* g:{a.get(),b.get()}){
            if(g->proof)host.publish_guest_actor(*g->proof);
            if(g->role){++g->solved.step;host.publish_native_guest_role(*g->role);}
            if(!g->ack_paused&&g->role_view())CHECK(g->ep.acknowledge_native_guest_role(*g->offer,g->binding,g->grant,*g->local));
        }
        if(host.capture_npc_host())(void)host.observe_npc_host(npc_scene::HostActor{host_model,{0,0,0},0});
        std::vector<observer_scene::Observation> scene_rows;
        for(auto* g:{a.get(),b.get()})if(g->lease&&g->role&&host.native_guest_role_current(*g->lease))
            scene_rows.push_back({*g->lease,{{g->cm,2,3},9000,1000},companion_model,false,Direction::forward});
        (void)host.publish_observer_scene(scene_rows);
        CHECK(host.sync_members().empty());
    };
    auto open=[&](Endpoint& ep){
        wait("snapshot",[&]{pump();return ep.dropin_snapshot_complete();});const auto o=*ep.dropin_offer();
        CHECK(ep.request_observer_control(o)&&!ep.id()&&!ep.is_ready());
        wait("body",[&]{pump();return bool(ep.observer_control_view(o));});return o;
    };
    auto pair=[&](Guest& g){
        g.offer=open(g.ep);CHECK(g.ep.request_observer_pairing(*g.offer,g.binding));
        wait(g.birth==2?"second independent member pairing":"first/reconnected member pairing",[&]{pump();
            // Same verified intent, never a new candidate. The WAN relay
            // deliberately delays the first Fox claim past permit expiry.
            if(!g.ep.observer_pairing_ready(*g.offer))(void)g.ep.retry_observer_pairing(*g.offer,g.binding);
            return g.ep.observer_pairing_ready(*g.offer);});
        CHECK(!g.ep.retry_observer_pairing(*g.offer,g.binding)); // definitive result closes retries
        CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());
        g.lease=book.lease(g.offer->token);CHECK(g.lease);
        const auto binding=host.observer_action_binding(*g.lease);CHECK(binding&&observer_action::same(*binding,g.binding));
        g.grant=g.ep.observer_control_view(*g.offer)->grant_serial;g.local=nr::LocalSource{g.scene.mark(),g.actor.mark(),g.game.mark(),g.ep.dropin_link_lifetime()};
        g.proof=g.source.proof(*g.lease,g.binding,g.birth,g.cm);
        wait("own actor",[&]{pump();return bool(g.actor_view());});
        CHECK(g.ep.request_native_guest_game(*g.offer,g.binding,g.grant));
        wait("own game",[&]{pump();return bool(g.ep.native_guest_game_view(*g.offer,g.binding,g.grant));});
        CHECK(g.ep.request_native_guest_role(*g.offer,g.binding,g.grant,*g.local));
        wait("own role request",[&]{pump();return bool(host.native_guest_role_request(*g.lease));});
        g.role=g.source.role(*g.lease,g.binding,*host.native_guest_role_request(*g.lease),g.solved);
        wait("own ACK",[&]{pump();const auto current=host.native_guest_role_current(*g.lease);return current&&g.role_view()&&current->solved.role==g.solved.role;});
        CHECK(g.ep.request_native_npc_identity(*g.offer,g.binding,g.grant)&&g.ep.request_native_visual_scene(*g.offer,g.binding,g.grant));
    };
    pair(*a);pair(*b);
    // A re-ordered complete local roster is the same policy, not a
    // different owner or a fresh grant. Preserve both already issued roles.
    std::swap(expected[0],expected[1]);pump();
    CHECK(host.native_guest_role_current(*a->lease)&&host.native_guest_role_current(*b->lease));
    CHECK(a->actor_view()->member==fox.player()&&b->actor_view()->member==raven.player()&&
          a->actor_view()->id!=b->actor_view()->id&&a->offer->token.peer!=b->offer->token.peer);
    CHECK(!a->ep.native_guest_actor_view(*a->offer,raven,a->grant)&&!b->ep.native_guest_role_view(*b->offer,fox,b->grant,*b->local)&&
          !a->ep.native_guest_role_view(*a->offer,fox,a->grant,*b->local));
    CHECK(host.native_guest_actor_binding(*a->lease)->player()==fox.player()&&host.native_guest_actor_binding(*b->lease)->player()==raven.player());

    // Complete actual two-socket OV16 group, with separate owner ACKs.
    // These are transport fixtures, not a retail clock/condition test.
    {
        namespace vote=native_party_sleep;
        const std::vector<observer_control::Lease> group{*b->lease,*a->lease};
        auto view=[&](Guest& g){return g.ep.native_party_sleep_view(*g.offer,g.binding,g.grant,*g.local);};
        wait("OV16 complete group subscription",[&]{pump();
            for(auto* g:{a.get(),b.get()})(void)g->ep.subscribe_native_party_sleep(*g->offer,g->binding,g->grant,*g->local);
            return view(*a)&&view(*b)&&view(*a)->vote==vote::Vote::idle&&view(*b)->vote==vote::Vote::idle;});
        CHECK(!host.request_native_party_sleep(*a->lease,6));
        std::optional<std::uint64_t> shared;
        wait("all exact group recipients have same host ticket",[&]{pump();shared=host.request_native_party_sleep(group,6);return bool(shared);});
        wait("both group proposals",[&]{pump();return view(*a)&&view(*b)&&view(*a)->ticket==*shared&&view(*b)->ticket==*shared;});
        wait("first group member votes",[&]{pump();return a->ep.answer_native_party_sleep(*a->offer,fox,a->grant,*a->local,*shared,true);});
        wait("one vote is not quorum",[&]{pump();return host.native_party_sleep_vote(*a->lease,*shared)==vote::Vote::consented;});
        CHECK(!host.begin_native_party_sleep(group,*shared)&&!host.begin_native_party_sleep(*a->lease,*shared));
        wait("second group member declines",[&]{pump();return b->ep.answer_native_party_sleep(*b->offer,raven,b->grant,*b->local,*shared,false);});
        wait("decline prevents entire group sleep",[&]{pump();return host.native_party_sleep_vote(*b->lease,*shared)==vote::Vote::declined;});
        CHECK(!host.begin_native_party_sleep(group,*shared)&&host.finish_native_party_sleep(*a->lease,*shared,false));
        wait("group cancel receipt",[&]{pump();return view(*a)&&view(*b)&&view(*a)->vote==vote::Vote::cancelled&&view(*b)->vote==vote::Vote::declined;});
        wait("fresh group ticket",[&]{pump();shared=host.request_native_party_sleep(group,2);return bool(shared);});
        wait("fresh group prompts",[&]{pump();return view(*a)&&view(*b)&&view(*a)->ticket==*shared&&view(*b)->ticket==*shared;});
        for(auto* g:{a.get(),b.get()})wait("independent group consent",[&]{pump();return g->ep.answer_native_party_sleep(*g->offer,g->binding,g->grant,*g->local,*shared,true);});
        wait("unanimous group begin",[&]{pump();return host.begin_native_party_sleep(group,*shared);});
        CHECK(!host.finish_native_party_sleep(*a->lease,*shared,true)&&host.finish_native_party_sleep(group,*shared));
        wait("atomic group terminal receipt",[&]{pump();return view(*a)&&view(*b)&&view(*a)->vote==vote::Vote::committed&&view(*b)->vote==vote::Vote::committed;});
    }
    // Actual scoped nickname packet on each distinct managed socket;
    // host's ordinary roster contains only its own canonical nickname.
    CHECK(!a->ep.subscribe_native_player_names(*a->offer,raven,a->grant,*a->local,"Fake")&&
          !a->ep.subscribe_native_player_names(*a->offer,fox,a->grant,*b->local,"Fake"));
    CHECK(host.native_managed_player_name(*a->lease).empty()&&host.native_managed_player_name(*b->lease).empty());
    wait("OV15 exact independent nickname and companion projection",[&]{pump();
        (void)a->ep.subscribe_native_player_names(*a->offer,fox,a->grant,*a->local,"Лис");
        (void)b->ep.subscribe_native_player_names(*b->offer,raven,b->grant,*b->local,"Ворон");
        return host.native_managed_player_name(*a->lease)=="Лис"&&host.native_managed_player_name(*b->lease)=="Ворон"&&
            a->ep.native_player_name(*a->offer,0,host_model)=="Ведущий"&&b->ep.native_player_name(*b->offer,0,host_model)=="Ведущий"&&
            a->ep.native_player_name(*a->offer,b->grant,companion_model)=="Ворон"&&b->ep.native_player_name(*b->offer,a->grant,companion_model)=="Лис";});
    CHECK(a->ep.native_player_name(*a->offer,a->grant,companion_model).empty()&&
          b->ep.native_player_name(*b->offer,a->grant,host_model).empty());
    CHECK(host.identities().size()==1&&!a->ep.is_ready()&&!b->ep.is_ready()&&!a->ep.id()&&!b->ep.id());
    const native_guest_motion::Wish va{{70,70,-9000,500},native_guest_motion::Pace::run,true,false,true};
    const native_guest_motion::Wish vb{{-30,55,7000,-100},native_guest_motion::Pace::walk,false,true,false};
    std::array<unsigned,2> received{};
    auto drive_motion=[&]{
        pump();for(unsigned i=0;i<2;++i){
            auto& g=i?*b:*a;const auto& wish=i?vb:va;
            if(g.role_view())g.ep.submit_native_guest_motion(*g.offer,g.binding,g.grant,*g.local,wish);
            if(auto input=host.take_native_guest_motion(*g.lease)){
                CHECK(input->lease().same_lifetime(*g.lease)&&input->sample().frame.scope.identity.member==g.binding.player()&&input->sample().frame.wish==wish);
                ++received[i];
            }
        }
    };
    wait("two actual own motion streams",[&]{drive_motion();return received[0]>=3&&received[1]>=3;});
    auto complete=[&](Guest& g){
        const auto j=g.ep.dropin_journal_view(*g.offer);const auto gs=g.ep.native_ground_scene_view(*g.offer);const auto names=g.ep.native_npc_identity_view(*g.offer);
        const auto* name=ni::match(names,npc.id,model);
        return j&&j->rows==journal.rows&&gs&&gs->rows==drops&&name&&name->name==npc.name&&host.native_guest_role_current(*g.lease);
    };
    wait("both canonical world streams",[&]{pump();return complete(*a)&&complete(*b);});
    // Managed actions are exact role-owned, not the legacy pending OA verb.
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit));
    CHECK(!host.enable_native_guest_action_host(na::combat_caps)); // ordinary inventory API cannot enable combat
    CHECK(!host.set_native_guest_combat_host(*a->lease,true)); // two physical peer sockets cannot opt in
    CHECK(host.enable_native_guest_action_host(na::all_caps));
    CHECK(!host.set_native_guest_combat_host(*a->lease,true)); // base provider is enabled; two sockets still forbid the experimental path
    auto action_view=[&](Guest& g){return g.ep.native_guest_action_view(*g.offer,g.binding,g.grant,*g.local);};
    auto subscribe_owner=[&](Guest& g){return host.handle_native_guest_action(*g.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::subscribe&&req.request().ordinal==0&&req.lease().same_lifetime(*g.lease));
        return na::Outcome{na::Status::idle,3,true};});};
    wait("managed action subscribe",[&]{pump();(void)host.set_native_guest_treatment_host(*a->lease,true);
        a->ep.subscribe_native_guest_action(*a->offer,fox,a->grant,*a->local);
        b->ep.subscribe_native_guest_action(*b->offer,raven,b->grant,*b->local);
        (void)subscribe_owner(*a);(void)subscribe_owner(*b);
        const auto x=action_view(*a),y=action_view(*b);return x&&y&&x->status==na::Status::idle&&y->status==na::Status::idle;});
    // Legacy global provider is intentionally read-only with two real
    // sockets. Independent private scope is covered by four-party fixture;
    // shared world effects below are exercised with an actual sole guest.
    CHECK(!action_view(*a)->capabilities&&!action_view(*b)->capabilities);
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit)&&
          !b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::drop_medkit));
    const auto departed_raven=*b->lease;b->proof.reset();b->role.reset();b->ep.close();
    wait("actual sole peer before shared world fixture",[&]{pump();return host.native_guest_only_party_member(*a->lease)&&!departed_raven.alive();});
    wait("sole owner capability readback without previous action replay",[&]{pump();(void)host.set_native_guest_treatment_host(*a->lease,true);
        (void)a->ep.subscribe_native_guest_action(*a->offer,fox,a->grant,*a->local);(void)subscribe_owner(*a);
        const auto v=action_view(*a);return v&&v->status==na::Status::idle&&(v->capabilities&na::all_caps)==na::all_caps&&(v->capabilities&na::use_bandage_cap);});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm));
    CHECK((action_view(*a)->capabilities&na::use_bandage_cap)&&!action_view(*b));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_bandage)); // actual count not known
    CHECK(host.set_native_guest_treatment_host(*a->lease,false));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medkit)); // old provider did not advertise pickup
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::take_box_medkit)); // no actual box provider enabled
    CHECK(!a->ep.submit_native_guest_action(*a->offer,raven,a->grant,*a->local,na::Verb::use_medkit));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*b->local,na::Verb::use_medkit));
    wait("fox action dispatch",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit);});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit));
    unsigned action_calls=0;
    auto consume=[&](const na::Accepted& req){
        CHECK(req.lease().same_lifetime(*a->lease)&&req.request().verb==na::Verb::use_medkit&&req.request().ordinal==1&&
            req.request().ack.scope.identity.member==fox.player()&&req.live(native_guest_motion::millis(steady_clock::now())));
        ++action_calls;return na::Outcome{na::Status::pending};
    };
    // Poll may queue the intent but cannot perform inventory/health effects.
    const auto observe_until=steady_clock::now()+milliseconds(240);
    while(steady_clock::now()<observe_until){pump();CHECK(action_calls==0);std::this_thread::sleep_for(milliseconds(2));}
    wait("exact owner action",[&]{pump();
        CHECK(!host.handle_native_guest_action(*b->lease,consume));
        return host.handle_native_guest_action(*a->lease,consume);});
    CHECK(action_calls==1&&!host.complete_native_guest_action(*b->lease,{na::Status::applied,2,true})&&
        !host.handle_native_guest_action(*a->lease,consume));
    wait("actual deferred health completion",[&]{pump();return host.complete_native_guest_action(*a->lease,{na::Status::applied,2,true});});
    CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,2,true}));
    wait("private health receipt",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->inventory_known&&value->medkits==2;});
    CHECK(action_calls==1&&!action_view(*b));
    const auto dedup_until=steady_clock::now()+milliseconds(300);
    while(steady_clock::now()<dedup_until){pump();CHECK(!host.handle_native_guest_action(*a->lease,consume));std::this_thread::sleep_for(milliseconds(2));}
    CHECK(action_calls==1);
    // Asynchronous native drop: no second owner callback/receipt until the
    // original action has an actual completion result. No timeout retry.
    wait("fox async drop submit",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_medkit);});
    unsigned drops_started=0;
    wait("fox async drop begin",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::drop_medkit&&req.request().ordinal==2);++drops_started;return na::Outcome{na::Status::pending};});});
    CHECK(!host.complete_native_guest_action(*b->lease,{na::Status::applied,1,true}));
    CHECK(!host.handle_native_guest_action(*a->lease,consume));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_medkit));
    // Deliberately hold an in-flight native operation past the UI's timeout;
    // the old ordinal is still pending, not automatically retried or replaced.
    wait("timeout is unresolved, not a retry",[&]{pump();const auto value=action_view(*a);
        CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_medkit));
        return value&&value->status==na::Status::recovery;},seconds(13));
    // A real native provider must opt in separately; the transport test
    // uses a fixture callback, not a stock CoP item or retail admission.
    CHECK(host.enable_native_guest_action_host(na::box_caps));
    wait("fox async exact completion",[&]{pump();return host.complete_native_guest_action(*a->lease,{na::Status::applied,1,true,0,2,true});});
    CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,1,true}));
    wait("fox async private receipt",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->medkits==1;});
    CHECK(drops_started==1&&!action_view(*b));
    CHECK(action_view(*a)->capabilities==na::box_caps&&action_view(*a)->bandages==2&&action_view(*a)->bandages_known&&!action_view(*b));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::pickup_medkit));
    wait("fox closed pickup verb",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medkit);});
    unsigned pickup_calls=0;
    wait("fox owner pickup completion",[&]{pump();CHECK(!host.handle_native_guest_action(*b->lease,consume));
        return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==na::Verb::pickup_medkit&&req.request().ordinal==3&&req.lease().same_lifetime(*a->lease));++pickup_calls;
            return na::Outcome{na::Status::applied,2,true,0,2,true}; // explicit fixture native post-count, no target claimed by guest
        });});
    wait("fox exact private pickup receipt",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->medkits==2;});
    CHECK(pickup_calls==1&&!action_view(*b)&&!host.handle_native_guest_action(*a->lease,consume));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::drop_bandage));
    unsigned supply_effects=0;
    auto bandage_round=[&](na::Verb verb,std::uint32_t ordinal,std::uint8_t remaining){
        wait("fox negotiated bandage action",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        wait("fox exact native bandage owner",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==verb&&req.request().ordinal==ordinal&&req.lease().same_lifetime(*a->lease));
            ++supply_effects;return na::Outcome{na::Status::pending};});});
        CHECK(!host.complete_native_guest_action(*b->lease,{na::Status::applied,2,true,0,remaining,true}));
        CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,2,true})); // a medkit count alone is no proof
        CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        wait("fox proved exact bandage post-count",[&]{pump();return host.complete_native_guest_action(*a->lease,{na::Status::applied,2,true,0,remaining,true});});
        wait("fox private bandage receipt",[&]{pump();const auto value=action_view(*a);
            return value&&value->status==na::Status::applied&&value->inventory_known&&value->medkits==2&&value->bandages_known&&value->bandages==remaining;});
        CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,2,true,0,remaining,true}));
        CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!action_view(*b));
    };
    bandage_round(na::Verb::drop_bandage,4,1);bandage_round(na::Verb::pickup_bandage,5,2);CHECK(supply_effects==2);
    // Box extraction is a separate exact owner intent. No request contains
    // a candidate box/item ID or quantity; the provider chooses stock custody.
    unsigned box_effects=0;
    auto box_round=[&](na::Verb verb,std::uint32_t ordinal,std::uint8_t medkits,std::uint8_t bandages){
        CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,verb));
        wait("fox negotiated box extraction",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        wait("fox exact box provider callback",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==verb&&req.request().ordinal==ordinal&&req.lease().same_lifetime(*a->lease));++box_effects;
            return na::Outcome{na::Status::pending};});});
        CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        CHECK(!host.complete_native_guest_action(*b->lease,{na::Status::applied,medkits,true,0,bandages,true}));
        if(na::bandage_verb(verb))CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,medkits,true}));
        na::Outcome actual{na::Status::applied,medkits,true,0,bandages,true};
        if(ordinal==7)actual.weapon={true,true,false,0,8}; // test-only exact owned PM observation
        wait("fox exact box removal/private credit receipt",[&]{pump();return host.complete_native_guest_action(*a->lease,actual);});
        wait("fox private box post-count",[&]{pump();const auto value=action_view(*a);
            return value&&value->status==na::Status::applied&&value->inventory_known&&value->medkits==medkits&&value->bandages_known&&value->bandages==bandages;});
        CHECK(!host.complete_native_guest_action(*a->lease,{na::Status::applied,medkits,true,0,bandages,true})&&!host.handle_native_guest_action(*a->lease,consume));
    };
    box_round(na::Verb::take_box_medkit,6,3,2);CHECK(host.enable_native_guest_action_host(na::weapon_caps));
    box_round(na::Verb::take_box_bandage,7,3,3);CHECK(box_effects==2);
    // Weapon extension has its own explicit negotiation and actual-state
    // fixtures, never a native item ID or a request for stock fire/reload.
    unsigned weapon_effects=0;
    auto weapon_round=[&](na::Verb verb,std::uint32_t ordinal,na::WeaponState native_after){
        CHECK(action_view(*a)->weapon.known&&!action_view(*b));
        CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,verb));
        wait("fox typed PM action",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        wait("exact owner PM effect fixture",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==verb&&req.request().ordinal==ordinal&&req.lease().same_lifetime(*a->lease));++weapon_effects;
            return na::Outcome{na::Status::applied,3,true,0,3,true,native_after};});});
        wait("exact owner PM actual readback",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->weapon.known&&
            value->weapon.hand==native_after.hand&&value->weapon.rounds==native_after.rounds&&value->weapon.reserve==native_after.reserve;});
        CHECK(!host.handle_native_guest_action(*b->lease,consume)&&!host.handle_native_guest_action(*a->lease,consume));
    };
    weapon_round(na::Verb::reload_pm,8,{true,true,false,8,0});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::reload_pm));
    weapon_round(na::Verb::equip_pm,9,{true,true,true,8,0});
    CHECK(!host.enable_native_guest_action_host(na::combat_caps));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm)&&!host.handle_native_guest_action(*a->lease,consume));
    weapon_round(na::Verb::holster_pm,10,{true,true,false,8,0});CHECK(weapon_effects==3);
    std::uint32_t pm_next=11;bool actual_hand=false;
    if(argc==4){
        // Synchronous native provider seals its result, then the original
        // issued ACK temporarily ages out before return. The old code lost
        // the already applied terminal receipt; no new native callback is valid.
        wait("equip before synchronous ACK gap",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::equip_pm);});
        unsigned applied=0;
        wait("synchronous PM outcome survives issued ACK gap",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().ordinal==pm_next&&req.request().verb==na::Verb::equip_pm);++applied;
            const na::Outcome committed{na::Status::applied,3,true,0,3,true,{true,true,true,8,0}};
            a->ack_paused=true;
            wait("same PM role with aged issued ACK",[&]{pump();CHECK(host.native_guest_role_request(*a->lease));return !host.native_guest_role_current(*a->lease);});
            return committed;});});
        CHECK(applied==1&&!host.native_guest_role_current(*a->lease));
        CHECK(!host.handle_native_guest_action(*a->lease,consume));
        a->ack_paused=false;
        wait("one retained PM terminal receipt after fresh ACK",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->weapon.known&&value->weapon.hand;});
        CHECK(applied==1&&!host.handle_native_guest_action(*a->lease,consume));actual_hand=true;++pm_next;
    }
    const auto stale_pm=actual_hand?na::Verb::holster_pm:na::Verb::equip_pm;
    wait("definitive stale PM request",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,stale_pm);});
    wait("PM no-effect expiry is definitive",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::stale&&!value->weapon.known;});
    CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,stale_pm));
    ++pm_next;
    wait("read-only exact inventory refresh",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    unsigned refreshes=0;
    wait("one read-only actual PM snapshot",[&]{pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().ordinal==pm_next&&req.request().verb==na::Verb::refresh_weapon);++refreshes;
        na::Outcome readback{na::Status::applied,3,true,0,3,true,{true,true,actual_hand,8,0}};
        readback.extended={true,{1,2,0,1}};
        CHECK(host.set_native_guest_extended_supply_host(*a->lease,11)); // test fixture: antirad/bread/tin, no sausage
        return readback;});});
    wait("verified PM state restored without replay",[&]{pump();(void)host.set_native_guest_extended_supply_host(*a->lease,11);const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->weapon.known&&value->weapon.hand==actual_hand&&value->weapon.rounds==8&&value->weapon.reserve==0;});
    CHECK(refreshes==1&&!host.handle_native_guest_action(*a->lease,consume));
    // Actual transport fixture for separately negotiated op8, not a game
    // asset/provider test. Only Fox has the stamped exact recipe mask; an
    // absent native source or another owner cannot invoke its callback.
    CHECK(!host.enable_native_guest_action_host(na::extended_caps));
    CHECK(action_view(*a)->extended.known&&action_view(*a)->extended_mask==11&&!action_view(*b));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_sausage));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::pickup_bread));
    unsigned extended_effects=0;std::array<std::uint8_t,4> extra_counts{1,2,0,1};
    auto extended_pump=[&]{pump();(void)host.set_native_guest_extended_supply_host(*a->lease,11);};
    auto extended_round=[&](na::Verb verb){
        ++pm_next;
        wait("Fox separately negotiated ground supply",[&]{extended_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        wait("Fox one exact extended source callback",[&]{extended_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==verb&&req.request().ordinal==pm_next);++extended_effects;return na::Outcome{na::Status::pending};});});
        CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        const auto index=na::extended_index(verb);const auto before=extra_counts[index];
        if(na::extended_drop(verb))--extra_counts[index];else ++extra_counts[index];
        na::Outcome post{na::Status::applied,3,true,0,3,true,{true,true,actual_hand,8,0}};
        post.extended={true,extra_counts};post.native_extended_code=na::extended_code(verb);post.native_extended_before=before;
        CHECK(!host.complete_native_guest_action(*b->lease,post));
        auto wrong=post;wrong.native_extended_code=0;wrong.native_extended_before=0;
        CHECK(!host.complete_native_guest_action(*a->lease,wrong)); // counts alone never prove the selected action
        wait("Fox exact pending supply completion",[&]{extended_pump();return host.complete_native_guest_action(*a->lease,post);});
        wait("Fox exact op8 source readback",[&]{extended_pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&
            value->extended.known&&value->extended.counts==extra_counts&&value->native_extended_code==na::extended_code(verb);});
        CHECK(!host.complete_native_guest_action(*a->lease,post)&&!host.handle_native_guest_action(*a->lease,consume)&&
            !action_view(*b));
    };
    extended_round(na::Verb::drop_bread);extended_round(na::Verb::pickup_bread);CHECK(extended_effects==2&&extra_counts[1]==2);
    // Independent op10/11 readiness and actual owner callback fixture.
    // No provider on Raven, no jacket/box result mixed with ground pickup.
    bool jacket_provider=true,jacket_drop_provider=false,jacket_carried_fixture=false,echo_provider=true,echo_drop_provider=false,echo_carried_fixture=false;std::uint8_t box_provider=9;unsigned new_effects=0;
    auto gear_pump=[&]{pump();(void)host.set_native_guest_jacket_host(*a->lease,jacket_provider);
        (void)host.set_native_guest_expanded_boxes_host(*a->lease,box_provider);(void)host.set_native_guest_jacket_drop_host(*a->lease,jacket_drop_provider);(void)host.set_native_guest_echo_host(*a->lease,echo_provider);(void)host.set_native_guest_echo_drop_host(*a->lease,echo_drop_provider);(void)host.set_native_guest_echo_active_host(*a->lease,echo_carried_fixture&&!actual_hand);};
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_jacket));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::take_box_tin));
    ++pm_next;wait("Fox exact new custody inventory refresh",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    wait("Fox actual passive gear and box provider snapshot",[&]{gear_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().ordinal==pm_next&&req.request().verb==na::Verb::refresh_weapon);
        na::Outcome state{na::Status::applied,3,true,0,3,true,{true,true,actual_hand,8,0}};
        state.extended={true,extra_counts};state.jacket_known=true;state.echo_known=true;return state;});});
    wait("Fox negotiated jacket and selected box capabilities",[&]{gear_pump();const auto value=action_view(*a);return value&&value->jacket_known&&value->jacket_pickup_available&&value->box_mask==box_provider&&value->echo_known&&value->echo_pickup_available;});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::take_box_bread));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::pickup_jacket));
    auto custody_round=[&](na::Verb verb){
        ++pm_next;wait("Fox exact gear/box intent",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        wait("Fox one genuine owner fixture callback",[&]{gear_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().ordinal==pm_next&&req.request().verb==verb&&req.lease().same_lifetime(*a->lease));++new_effects;return na::Outcome{na::Status::pending};});});
        CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        na::Outcome post{na::Status::applied,3,true,0,3,true,{true,true,actual_hand,8,0}};
        post.jacket_known=true;
        if(na::jacket_verb(verb)){post.native_jacket_pickup=true;jacket_provider=false;jacket_drop_provider=true;jacket_carried_fixture=true;}
        else if(na::jacket_drop_verb(verb)){post.native_jacket_drop=true;jacket_drop_provider=false;jacket_provider=true;jacket_carried_fixture=false;}
        else if(na::echo_verb(verb)){post.native_echo_pickup=true;echo_provider=false;echo_drop_provider=true;echo_carried_fixture=true;}
        else if(na::echo_drop_verb(verb)){post.native_echo_drop=true;echo_drop_provider=false;echo_provider=true;echo_carried_fixture=false;}
        else{const auto n=na::expanded_box_index(verb);post.native_box_before=extra_counts[n]++;post.native_box_code=na::expanded_box_code(verb);}
        post.jacket_carried=jacket_carried_fixture;post.echo_known=true;post.echo_carried=echo_carried_fixture;post.extended={true,extra_counts};
        CHECK(!host.complete_native_guest_action(*b->lease,post));
        auto wrong=post;wrong.native_jacket_pickup=false;wrong.native_jacket_drop=false;wrong.native_echo_pickup=false;wrong.native_echo_drop=false;wrong.native_box_code=wrong.native_box_before=0;
        CHECK(!host.complete_native_guest_action(*a->lease,wrong));
        wait("Fox exact native gear/box final receipt",[&]{gear_pump();return host.complete_native_guest_action(*a->lease,post);});
        wait("Fox exact new native custody readback",[&]{gear_pump();const auto value=action_view(*a);return value&&value->status==na::Status::applied&&value->jacket_known&&value->jacket_carried==post.jacket_carried&&
            value->native_jacket_pickup==post.native_jacket_pickup&&value->native_jacket_drop==post.native_jacket_drop&&value->native_echo_pickup==post.native_echo_pickup&&value->native_echo_drop==post.native_echo_drop&&value->echo_known&&value->echo_carried==post.echo_carried&&value->native_box_code==post.native_box_code&&value->extended.counts==extra_counts;});
        CHECK(!host.complete_native_guest_action(*a->lease,post)&&!host.handle_native_guest_action(*a->lease,consume));
    };
    custody_round(na::Verb::pickup_jacket);CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_jacket));
    custody_round(na::Verb::take_box_tin);CHECK(new_effects==2);
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::drop_jacket));
    custody_round(na::Verb::drop_jacket);CHECK(new_effects==3&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_jacket));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::pickup_echo));
    custody_round(na::Verb::pickup_echo);CHECK(new_effects==4&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_echo));
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::drop_echo));
    custody_round(na::Verb::drop_echo);CHECK(new_effects==5&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_echo));
    // Fresh intentional pickup after a complete stock promotion is distinct
    // from a duplicate ordinal and may restore that single carried row.
    custody_round(na::Verb::pickup_echo);CHECK(new_effects==6&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_echo));
    // Actual ENet OP15 fixture: exact native source state represented by
    // owner callback only. No detector asset, scan or gameplay run here.
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::activate_echo));
    if(actual_hand){
        CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::activate_echo));
        ++pm_next;wait("holster before active Echo",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::holster_pm);});
        wait("exact holster source",[&]{gear_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().ordinal==pm_next&&req.request().verb==na::Verb::holster_pm);actual_hand=false;
            CHECK(host.set_native_guest_echo_active_host(*a->lease,true));
            na::Outcome state{na::Status::applied,3,true,0,3,true,{true,true,false,8,0}};state.extended={true,extra_counts};state.jacket_known=true;state.echo_known=state.echo_carried=true;return state;});});
        wait("exact holster receipt before detector refresh",[&]{gear_pump();auto v=action_view(*a);return v&&v->status==na::Status::applied&&v->weapon.known&&!v->weapon.hand;});
    }
    // A provider can become ready after the preceding passive receipt was
    // queued. Read exact current state once before selecting an active action.
    ++pm_next;wait("refresh exact native Echo availability",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    wait("actual Echo provider readback",[&]{gear_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().ordinal==pm_next&&req.request().verb==na::Verb::refresh_weapon);
        na::Outcome state{na::Status::applied,3,true,0,3,true,{true,true,false,8,0}};state.extended={true,extra_counts};state.jacket_known=true;state.echo_known=state.echo_carried=true;return state;});});
    wait("active Echo separate current readiness",[&]{gear_pump();auto v=action_view(*a);return v&&v->echo_activation_available;});
    unsigned toggles=0;
    for(const auto verb:{na::Verb::activate_echo,na::Verb::deactivate_echo}){
        ++pm_next;wait("exact explicit Echo toggle",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb);});
        CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb)&&!host.handle_native_guest_action(*b->lease,consume));
        wait("one actual owner Echo toggle callback",[&]{gear_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
            CHECK(req.request().ordinal==pm_next&&req.request().verb==verb&&req.lease().same_lifetime(*a->lease));++toggles;
            na::Outcome state{na::Status::applied,3,true,0,3,true,{true,true,false,8,0}};state.extended={true,extra_counts};state.jacket_known=true;state.echo_known=state.echo_carried=true;
            state.echo_active=verb==na::Verb::activate_echo;state.native_echo_activate=state.echo_active;state.native_echo_deactivate=!state.echo_active;return state;});});
        wait("exact active Echo native receipt",[&]{gear_pump();const auto v=action_view(*a);return v&&v->status==na::Status::applied&&v->echo_carried&&v->echo_active==(verb==na::Verb::activate_echo)&&
            v->native_echo_activate==(verb==na::Verb::activate_echo)&&v->native_echo_deactivate==(verb==na::Verb::deactivate_echo);});
        CHECK(!host.handle_native_guest_action(*a->lease,consume)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,verb));
        if(verb==na::Verb::activate_echo)CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::drop_echo)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::equip_pm));
    }
    CHECK(toggles==2);
    box_provider=0;CHECK(host.set_native_guest_expanded_boxes_host(*a->lease,0));
    wait("old display press after box provider withdrawal",[&]{gear_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::take_box_tin);});
    wait("withdrawn box provider denies without replay",[&]{gear_pump();const auto v=action_view(*a);return v&&v->status==na::Status::denied;});
    CHECK(new_effects==6&&!host.handle_native_guest_action(*a->lease,consume));
    CHECK(host.set_native_guest_extended_supply_host(*a->lease,0));
    CHECK(host.enable_native_guest_action_host(na::box_caps)); // original stale/supplies regression below

    // Reconnect Raven now that the ordinary single-owner world lanes are
    // settled. Old scope/ordinal remains unavailable; complete scene and
    // both exact native actors precede the shared dialogue tests.
    b=std::make_unique<Guest>(raven,4,5);connect(*b,rp);pair(*b);
    CHECK(!b->lease->same_lifetime(departed_raven)&&!host.handle_native_guest_action(departed_raven,consume));
    wait("returning Raven current read-only roster",[&]{pump();(void)b->ep.subscribe_native_guest_action(*b->offer,raven,b->grant,*b->local);
        (void)subscribe_owner(*b);const auto value=action_view(*b);return complete(*b)&&value&&value->status==na::Status::idle&&!value->capabilities;});
    CHECK(!b->ep.submit_native_guest_action(*b->offer,raven,b->grant,*b->local,na::Verb::use_medkit));
    wait("OV7 subscription before host provider",[&]{pump();const bool x=a->ep.subscribe_native_guest_dialogue(*a->offer,fox,a->grant,*a->local);
        const bool y=b->ep.subscribe_native_guest_dialogue(*b->offer,raven,b->grant,*b->local);return x&&y;});
    const auto before_dialogue_enable=steady_clock::now()+milliseconds(450);
    while(steady_clock::now()<before_dialogue_enable){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local)&&!b->ep.native_guest_dialogue_view(*b->offer,raven,b->grant,*b->local));
    CHECK(host.enable_native_guest_dialogue_host());
    wait("OV7 same role subscription retry",[&]{pump();(void)a->ep.subscribe_native_guest_dialogue(*a->offer,fox,a->grant,*a->local);
        (void)b->ep.subscribe_native_guest_dialogue(*b->offer,raven,b->grant,*b->local);
        return a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local)&&b->ep.native_guest_dialogue_view(*b->offer,raven,b->grant,*b->local);});
    nd::Contact contact{41,npc.story,npc.id,npc.name};
    wait("fox begin",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0);});
    wait("fox offer",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& intent){
        CHECK(intent.lease().same_lifetime(*a->lease));return nd::Outcome{nd::Status::offered,contact,101,{"Ask Guide"},{},{}};
    });});
    wait("fox sees private choice",[&]{pump();auto r=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return r&&r->token==101;});
    CHECK(!b->ep.submit_native_guest_dialogue(*b->offer,raven,b->grant,*b->local,nd::Verb::choose,101,0));
    wait("fox chooses",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,101,0);});
    unsigned begins=0,commits=0;std::optional<nd::Request> original;
    wait("fox deferred original choice",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& intent){
        CHECK(intent.lease().same_lifetime(*a->lease)&&intent.request().token==101);++begins;original=intent.request();
        return nd::Outcome{nd::Status::pending,{},{},{},{},{}};
    });});
    CHECK(original&&host.native_guest_dialogue_deferred(*a->lease)&&!host.native_guest_dialogue_deferred(*b->lease));
    const nd::Outcome final_choice{nd::Status::committed,contact,0,{},"Ask Guide","Done"};
    auto wrong=*original;++wrong.ordinal;
    CHECK(!host.complete_native_guest_dialogue(*a->lease,wrong,final_choice)&&!host.complete_native_guest_dialogue(*b->lease,*original,final_choice));
    // Real owner transaction still unresolved past the previous client's
    // three-second timeout. The old offer stays inert; neither a new ordinal
    // nor a synthetic dialogue/journal success may be emitted.
    const auto pending_until=steady_clock::now()+milliseconds(3200);
    if(argc==4){
        // Both actual relay profiles carry 180/200ms RTT. Withhold only Fox's
        // subsequent ACKs, continue genuine source/feedback/role refresh, and
        // reach the interval after the original issued ACK expires but before
        // its later host arrival expires. The old code erased the slot here.
        a->ack_paused=true;
        wait("same live role with aged issued ACK",[&]{pump();
            CHECK(host.native_guest_role_request(*a->lease)); // not retired/reconnected
            return !host.native_guest_role_current(*a->lease);});
        CHECK(host.native_guest_dialogue_retained(*a->lease,*original)&&!host.native_guest_dialogue_retained(*a->lease,wrong));
        CHECK(!host.native_guest_dialogue_deferred(*a->lease)&&!host.complete_native_guest_dialogue(*a->lease,*original,final_choice));
        CHECK(!host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){++begins;return nd::Outcome{};}));
        CHECK(!a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,101,0));
        a->ack_paused=false;
        wait("same deferred ordinal after fresh ACK",[&]{pump();const auto retained=host.native_guest_dialogue_deferred(*a->lease);
            return retained&&nd::same_request(*retained,*original);});
    }
    while(steady_clock::now()<pending_until){pump();const auto retained=host.native_guest_dialogue_deferred(*a->lease);
        CHECK(retained&&nd::same_request(*retained,*original));
        CHECK(!host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){++begins;return nd::Outcome{};}));
        CHECK(!a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,101,0));
        CHECK(!a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::cancel,101,0));
        CHECK(host.take_native_guest_dialogue_events().empty()&&journal.rows[0].phase==QuestPhase::active);
        std::this_thread::sleep_for(milliseconds(2));
    }
    CHECK(begins==1);++commits; // the test fixture's actual final owner result, no retail game claim
    journal.rows[0].phase=QuestPhase::completed;journal.rows[0].selected=false;CHECK(host.observe_journal(journal));
    // The native provider has already proved and committed the original
    // item/quest result. A subsequent incomplete periodic scene scan cannot
    // uncommit it; this is a historical receipt, not a new NPC offer.
    scan_complete=false;
    wait("fox exact deferred completion with incomplete scene census",[&]{pump();CHECK(!host.agent_scan_verified());
        return host.complete_native_guest_dialogue(*a->lease,*original,final_choice);});
    CHECK(!host.native_guest_dialogue_deferred(*a->lease)&&!host.complete_native_guest_dialogue(*a->lease,*original,final_choice));
    std::array<unsigned,2> events{};
    wait("both choose event + completed journal",[&]{pump();for(unsigned i=0;i<2;++i){auto& g=i?*b:*a;
        for(const auto& e:g.ep.take_native_guest_dialogue_events(*g.offer,g.binding,g.grant,*g.local)){
            CHECK(e.speaker==a->lease->peer()&&e.committed&&e.selected=="Ask Guide");++events[i];}}
        const auto receipt=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);
        const auto ja=a->ep.dropin_journal_view(*a->offer),jb=b->ep.dropin_journal_view(*b->offer);
        return events[0]==1&&events[1]==1&&ja&&jb&&ja->rows==journal.rows&&jb->rows==journal.rows&&
            receipt&&receipt->status==nd::Status::committed;});
    CHECK(commits==1&&host.take_native_guest_dialogue_events().size()==1);
    // Conversely a new visit is not historical. It must still be denied if
    // the provider's proposed contact cannot pass the current census.
    wait("new visit during incomplete census",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0);});
    wait("new offer invalid under incomplete census",[&]{pump();CHECK(!host.agent_scan_verified());
        return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& req){
            CHECK(req.request().verb==nd::Verb::begin);return nd::Outcome{nd::Status::offered,contact,151,{"Not admitted"},{},{}};});});
    wait("new visit denied",[&]{pump();const auto receipt=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);
        return receipt&&receipt->status==nd::Status::denied;});
    CHECK(host.take_native_guest_dialogue_events().empty());scan_complete=true;
    wait("canonical scene recovers after complete census",[&]{pump();return complete(*a)&&complete(*b);});
    // A synchronous real owner result has the same historical semantics as
    // a deferred completion. The native fixture returns once, after the
    // original issued ACK ages but exact role stays alive on WAN. The
    // scene census may change as a consequence of the completed quest.
    wait("visit for synchronous quest completion",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0);});
    wait("synchronous quest offer",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){
        return nd::Outcome{nd::Status::offered,contact,171,{"One-time original reward"},{},{}};});});
    wait("exact synchronous quest choice",[&]{pump();const auto v=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return v&&v->token==171;});
    wait("synchronous quest selection",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,171,0);});
    unsigned sync_commits=0;
    wait("synchronous quest result survives issued ACK gap",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& req){
        CHECK(req.request().verb==nd::Verb::choose&&req.request().token==171&&req.lease().same_lifetime(*a->lease));
        ++sync_commits;scan_complete=false;
        if(argc==4){
            a->ack_paused=true;
            wait("same synchronous quest role with aged issued ACK",[&]{pump();CHECK(host.native_guest_role_request(*a->lease));return !host.native_guest_role_current(*a->lease);});
        }else pump();
        CHECK(!host.agent_scan_verified());
        return nd::Outcome{nd::Status::committed,contact,0,{},"One-time original reward","Completed"};
    });});
    CHECK(sync_commits==1&&!host.native_guest_dialogue_deferred(*a->lease)&&!host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){++sync_commits;return nd::Outcome{};}));
    a->ack_paused=false;
    wait("one retained synchronous quest receipt after fresh ACK",[&]{pump();const auto v=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);
        return v&&v->status==nd::Status::committed&&v->selected=="One-time original reward";});
    CHECK(sync_commits==1&&host.take_native_guest_dialogue_events().size()==1);
    scan_complete=true;wait("scene recovered after original quest consequence",[&]{pump();return complete(*a)&&complete(*b);});
    // Duplicate claim for the same enrolled person must not take over.
    CHECK(duplicate.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    const auto duplicate_offer=open(duplicate);CHECK(duplicate.request_observer_pairing(duplicate_offer,fox));
    const auto denial=steady_clock::now()+milliseconds(350);while(steady_clock::now()<denial){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!duplicate.observer_pairing_ready(duplicate_offer)&&!host.observer_action_binding(*book.lease(duplicate_offer.token))&&
          !duplicate.retry_observer_pairing(duplicate_offer,fox));
    // A real disconnect, unlike the temporary ACK gap, must revoke even an
    // unresolved exact reservation. This fixture starts but never commits
    // another offered choice, and a successor role cannot inherit it.
    wait("fox next visit before disconnect",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0);});
    wait("next private offer",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){
        return nd::Outcome{nd::Status::offered,contact,202,{"Uncommitted handoff"},{},{}};});});
    wait("next exact offer received",[&]{pump();const auto value=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return value&&value->token==202;});
    wait("next uncommitted choice",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,202,0);});
    std::optional<nd::Request> abandoned;
    wait("uncommitted deferred reservation",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& req){
        abandoned=req.request();return nd::Outcome{nd::Status::pending,{},{},{},{},{}};});});
    CHECK(abandoned&&host.native_guest_dialogue_retained(*a->lease,*abandoned));
    const auto old_offer=*a->offer;const auto old_lease=*a->lease;const auto old_local=*a->local;const auto old_grant=a->grant;
    a->proof.reset();a->role.reset();a->ep.close();
    wait("one disconnected exact grant retires",[&]{pump();return !book.lease(old_offer.token);});
    CHECK(!host.native_guest_role_current(old_lease)&&!host.observer_action_binding(old_lease)&&host.native_guest_role_current(*b->lease));
    CHECK(!host.native_guest_dialogue_retained(old_lease,*abandoned)&&!host.native_guest_dialogue_deferred(old_lease)&&
          !host.complete_native_guest_dialogue(old_lease,*abandoned,nd::Outcome{}));
    CHECK(host.native_managed_player_name(old_lease).empty());
    wait("OV15 departed visual cannot retain nickname",[&]{pump();return b->ep.native_player_name(*b->offer,old_grant,companion_model).empty();});
    // Same host keeps running. Change canonical world while Fox is offline.
    drops.clear();source.clear();
    auto old_npc=npc;old_npc.life=AgentLife::retired;old_npc.health=0;CHECK(host.observe_agent(old_npc));
    npc.id+=max_campaign_agents;npc.name="New Guide";npc.story=20;CHECK(host.observe_agent(npc));
    members={{npc.id,npc.life}};meshes={{npc.id,model}};
    journal.rows.push_back({{18,67,0},0,QuestPhase::active,true,"Find the new guide","Now at camp"});CHECK(host.observe_journal(journal));
    wait("Raven stays current",[&]{pump();return complete(*b)&&!ni::match(b->ep.native_npc_identity_view(*b->offer),old_npc.id,model);});
    auto retired=std::move(a);a=std::make_unique<Guest>(fox,3,7);connect(*a,fp);pair(*a);
    wait("returning current campaign and independent role",[&]{drive_motion();return complete(*a)&&complete(*b)&&received[0]>=4&&received[1]>=4;});
    CHECK(!(a->offer->token==old_offer.token)&&!a->ep.native_guest_role_view(old_offer,fox,old_grant,old_local)&&
          !host.native_guest_role_current(old_lease)&&!duplicate.observer_pairing_ready(duplicate_offer));
    CHECK(host.native_guest_role_current(*a->lease)->solved.role==a->solved.role&&host.native_guest_role_current(*b->lease)->solved.role==b->solved.role);
    CHECK(host.native_managed_player_name(*a->lease).empty()&&a->ep.native_player_name(old_offer,0,host_model).empty());
    CHECK(!a->ep.native_guest_action_view(old_offer,fox,old_grant,old_local)&&!action_view(*a));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm)); // old ordinals/effects cannot cross rejoin
    CHECK(!host.handle_native_guest_action(old_lease,consume));
    CHECK(!host.set_native_guest_jacket_host(old_lease,true)&&!host.set_native_guest_expanded_boxes_host(old_lease,15)&&!host.set_native_guest_jacket_drop_host(old_lease,true)&&!host.set_native_guest_echo_host(old_lease,true)&&!host.set_native_guest_echo_drop_host(old_lease,true)&&!host.set_native_guest_echo_active_host(old_lease,true));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_jacket)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::take_box_tin));
    CHECK(!host.native_guest_dialogue_deferred(old_lease)&&!host.complete_native_guest_dialogue(old_lease,*original,final_choice)&&
          !host.complete_native_guest_dialogue(*a->lease,*original,final_choice));
    CHECK(!host.native_guest_dialogue_retained(*a->lease,*abandoned)&&!host.complete_native_guest_dialogue(*a->lease,*abandoned,nd::Outcome{}));
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit));
    wait("new role new action capability",[&]{pump();a->ep.subscribe_native_guest_action(*a->offer,fox,a->grant,*a->local);
        (void)subscribe_owner(*a);auto value=action_view(*a);return value&&value->status==na::Status::idle;});
    CHECK(!action_view(*a)->capabilities&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit));
    CHECK(action_calls==1&&!host.complete_native_guest_action(old_lease,{na::Status::applied,2,true}));
    // Actual native Registry per-row inverse retires only that role.
    host.retire_native_guest_role(*b->lease);
    CHECK(!host.native_guest_role_current(*b->lease)&&host.native_guest_role_current(*a->lease)&&host.observer_action_binding(*b->lease));
    CHECK(!host.handle_native_guest_action(*b->lease,consume));
    // Independent local roster removal should not retire another player's exact native role.
    expected={fox};wait("Raven removed independently",[&]{pump();return !b->ep.observer_pairing_ready(*b->offer);});
    CHECK(host.native_guest_role_current(*a->lease)&&!host.native_guest_role_current(*b->lease)&&!host.observer_action_binding(*b->lease));
    // Exact single-party optional op5 transport fixture. Native receiver
    // itself is tested separately; these owner callbacks only exercise the
    // ordinal/readback/withdrawal contract over actual local ENet.
    CHECK(!host.request_native_party_sleep(*a->lease,8)); // another live socket still belongs to the party
    b->proof.reset();b->role.reset();b->ep.close();duplicate.close();
    wait("sole exact managed guest",[&]{pump();return host.native_guest_only_party_member(*a->lease);});
    // Actual local ENet vote delivery, owner callbacks represented by the
    // fixture only. No stock sleep / world clock change is performed here.
    namespace sl=native_party_sleep;
    auto sleep_view=[&]{return a->ep.native_party_sleep_view(*a->offer,fox,a->grant,*a->local);};
    wait("OV16 exact sleep subscription",[&]{pump();(void)a->ep.subscribe_native_party_sleep(*a->offer,fox,a->grant,*a->local);
        const auto v=sleep_view();return v&&(v->vote==sl::Vote::idle||v->vote==sl::Vote::committed);});
    CHECK(!host.request_native_party_sleep(old_lease,8)&&!host.request_native_party_sleep(*a->lease,25));
    std::optional<std::uint64_t> ticket;
    wait("host-only sleep proposal",[&]{pump();ticket=host.request_native_party_sleep(*a->lease,8);return bool(ticket);});
    CHECK(host.native_party_sleep_blocked(*a->lease)&&!host.begin_native_party_sleep(*a->lease,*ticket)&&!host.request_native_party_sleep(*a->lease,3));
    wait("guest sees exact sleep hours",[&]{pump();const auto v=sleep_view();return v&&v->ticket==*ticket&&v->hours==8&&v->vote==sl::Vote::pending;});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit));
    CHECK(!a->ep.submit_native_guest_motion(*a->offer,fox,a->grant,*a->local,va)&&!host.take_native_guest_motion(*a->lease));
    CHECK(!a->ep.answer_native_party_sleep(*a->offer,fox,a->grant,*a->local,*ticket+1,true));
    wait("one deliberate guest decline",[&]{pump();return a->ep.answer_native_party_sleep(*a->offer,fox,a->grant,*a->local,*ticket,false);});
    CHECK(!a->ep.answer_native_party_sleep(*a->offer,fox,a->grant,*a->local,*ticket,true));
    wait("host respects exact decline",[&]{pump();return host.native_party_sleep_vote(*a->lease,*ticket)==sl::Vote::declined;});
    CHECK(!host.begin_native_party_sleep(*a->lease,*ticket)&&!host.native_party_sleep_blocked(*a->lease));
    wait("guest sees decline, no effect",[&]{pump();const auto v=sleep_view();return v&&v->ticket==*ticket&&v->vote==sl::Vote::declined;});
    const auto declined=*ticket;
    wait("host creates distinct sleep request",[&]{pump();ticket=host.request_native_party_sleep(*a->lease,2);return bool(ticket);});
    CHECK(*ticket>declined&&!host.begin_native_party_sleep(*a->lease,declined));
    wait("guest sees second proposal",[&]{pump();const auto v=sleep_view();return v&&v->ticket==*ticket&&v->hours==2&&v->vote==sl::Vote::pending;});
    wait("one deliberate guest consent",[&]{pump();return a->ep.answer_native_party_sleep(*a->offer,fox,a->grant,*a->local,*ticket,true);});
    wait("owner consumes consent exactly once",[&]{pump();return host.native_party_sleep_vote(*a->lease,*ticket)==sl::Vote::consented&&host.begin_native_party_sleep(*a->lease,*ticket);});
    CHECK(!host.begin_native_party_sleep(*a->lease,*ticket)&&host.native_party_sleep_blocked(*a->lease));
    // An ordinary new local connection is not part of this already reserved
    // sleep. Even its pre-CONNECT handshake must not invalidate the actual
    // sole-role proof needed between the native clock and wake callbacks.
    CHECK(duplicate.connect_dropin(rp,profile,"127.0.0.1",true,true,true,false,true));
    const auto joining_during_sleep=steady_clock::now()+milliseconds(1500);
    while(steady_clock::now()<joining_during_sleep){
        pump();CHECK(host.native_party_sleep_vote(*a->lease,*ticket)==sl::Vote::executing&&
            !duplicate.dropin_offer()&&host.native_party_sleep_blocked(*a->lease));
        std::this_thread::sleep_for(milliseconds(2));
    }
    duplicate.close();
    CHECK(!host.finish_native_party_sleep(old_lease,*ticket,true)&&host.finish_native_party_sleep(*a->lease,*ticket,true)&&!host.finish_native_party_sleep(*a->lease,*ticket,true));
    wait("guest sees genuine owner terminal receipt",[&]{pump();const auto v=sleep_view();return v&&v->ticket==*ticket&&v->vote==sl::Vote::committed;});
    CHECK(!host.native_party_sleep_blocked(*a->lease));
    wait("actual motion resumes after fresh post-sleep ACK",[&]{pump();(void)a->ep.submit_native_guest_motion(*a->offer,fox,a->grant,*a->local,va);
        const auto motion=host.take_native_guest_motion(*a->lease);return motion&&motion->sample().frame.wish==va;});
    // Ordinary late join is available again after the actual owner's terminal
    // receipt. No new actor is admitted or declared Ready by this fixture.
    CHECK(duplicate.connect_dropin(rp,profile,"127.0.0.1",true,true,true,false,true));
    wait("ordinary late join resumes after sleep",[&]{pump();return bool(duplicate.dropin_offer());});
    CHECK(!duplicate.is_ready());duplicate.close();
    wait("sole original managed owner after late join",[&]{pump();return host.native_guest_only_party_member(*a->lease);});
    CHECK(!host.set_native_guest_combat_host(old_lease,true));
    CHECK(host.enable_native_guest_action_host(na::weapon_caps));
    auto combat_pump=[&]{pump();(void)host.set_native_guest_combat_host(*a->lease,true);(void)host.set_native_guest_treatment_host(*a->lease,true);};
    wait("fresh sole role capabilities after read-only party",[&]{combat_pump();(void)a->ep.subscribe_native_guest_action(*a->offer,fox,a->grant,*a->local);
        (void)subscribe_owner(*a);const auto value=action_view(*a);return value&&value->status==na::Status::idle&&(value->capabilities&na::refresh_weapon_cap);});
    wait("single exact provider readback",[&]{combat_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    wait("known experimental source fixture",[&]{combat_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::refresh_weapon&&req.request().ordinal==1);return na::Outcome{na::Status::applied,2,true,0,1,true,{true,true,true,8,0}};});});
    wait("negotiated exact combat capability",[&]{combat_pump();const auto value=action_view(*a);return value&&value->weapon.known&&(value->capabilities&na::fire_pm_cap);});
    // Real ENet exact owner K: test-only pre/post bag fixture, independent
    // of the actual native wound treatment (covered by source regression).
    unsigned treatments=0;
    wait("separately negotiated K action",[&]{combat_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_bandage);});
    wait("one native treatment admission fixture",[&]{combat_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::use_bandage&&req.lease().same_lifetime(*a->lease));++treatments;return na::Outcome{na::Status::pending};});});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_bandage));
    na::Outcome applied_bandage{na::Status::applied,2,true,0,1,true,{true,true,true,8,0}};
    CHECK(!host.complete_native_guest_action(*a->lease,applied_bandage)); // no actual pre-debit count
    applied_bandage.native_bandage_before=2; // real owner fixture changed after earlier HUD snapshot
    wait("exact owner final bandage debit fixture",[&]{combat_pump();return host.complete_native_guest_action(*a->lease,applied_bandage);});
    wait("native pre/post K receipt",[&]{combat_pump();auto value=action_view(*a);return value&&value->native_bandage_before==2&&value->bandages==1;});
    CHECK(treatments==1&&!host.complete_native_guest_action(*a->lease,applied_bandage));
    unsigned discharges=0;
    wait("one explicit trigger",[&]{combat_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm);});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm));
    wait("one exact accepted fire ordinal",[&]{combat_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::fire_pm&&!req.allows_flight()&&req.lease().same_lifetime(*a->lease)&&req.live(native_guest_motion::millis(steady_clock::now())));
        ++discharges;na::Outcome receipt{na::Status::applied,2,true,0,1,true,{true,true,true,7,0}};receipt.native_discharge=771;return receipt;});});
    wait("confirmed serial and one-round fixture receipt",[&]{combat_pump();const auto value=action_view(*a);return value&&value->native_discharge==771&&value->weapon.rounds==7;});
    CHECK(discharges==1&&!host.handle_native_guest_action(*a->lease,consume));
    // Source-only stock flight receipt fixture has distinct disposition. It
    // cannot be mislabeled as terminal hit by an older op5/6 client, and a
    // provider must explicitly renew the additional capability for this role.
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm_flight));
    auto flight_pump=[&]{combat_pump();(void)host.set_native_guest_combat_host(*a->lease,true,true);};
    wait("read current actual flight provider",[&]{flight_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    wait("known flight-capable exact source fixture",[&]{flight_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::refresh_weapon&&!req.allows_flight());return na::Outcome{na::Status::applied,2,true,0,1,true,{true,true,true,7,0}};});});
    wait("explicit negotiated stock flight cap",[&]{flight_pump();const auto value=action_view(*a);return value&&(value->capabilities&na::flight_pm_cap)&&value->weapon.rounds==7;});
    wait("new exact flight intent",[&]{flight_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm_flight);});
    wait("one native flight receipt fixture",[&]{flight_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::fire_pm_flight&&req.allows_flight()&&req.lease().same_lifetime(*a->lease));++discharges;
        na::Outcome receipt{na::Status::applied,2,true,0,1,true,{true,true,true,6,0}};receipt.native_discharge=772;receipt.native_discharge_flight=true;return receipt;});});
    wait("source discharge, not terminal hit",[&]{flight_pump();auto value=action_view(*a);return value&&value->native_discharge==772&&value->native_discharge_flight&&value->weapon.rounds==6;});
    CHECK(discharges==2&&!host.handle_native_guest_action(*a->lease,consume));
    // Withdraw authority between subscription and next press. The old HUD
    // cannot authorize an effect; a definite refusal consumes that ordinal.
    CHECK(host.set_native_guest_combat_host(*a->lease,false));
    wait("old display press after withdrawal",[&]{pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::fire_pm);});
    wait("withdrawn capability definitive denial",[&]{pump();const auto value=action_view(*a);return value&&value->status==na::Status::denied&&!(value->capabilities&na::fire_pm_cap);});
    CHECK(discharges==2&&!host.handle_native_guest_action(*a->lease,consume));
    // OP16 real transport, native provider represented by its owner fixture
    // only: exact deferred world removal/private credit, no duplicate action.
    CHECK(!host.set_native_guest_medusa_host(old_lease,true)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medusa));
    bool medusa_provider=true;unsigned medusa_effects=0;
    auto artefact_pump=[&]{pump();(void)host.set_native_guest_medusa_host(*a->lease,medusa_provider);};
    wait("Medusa provider exact readback request",[&]{artefact_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::refresh_weapon);});
    na::Outcome medusa_state{na::Status::applied,2,true,0,1,true,{true,true,true,6,0}};medusa_state.extended={true,{}};
    medusa_state.jacket_known=medusa_state.echo_known=medusa_state.medusa_known=true;
    wait("actual Medusa provider bag fixture",[&]{artefact_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){CHECK(req.request().verb==na::Verb::refresh_weapon);return medusa_state;});});
    wait("exact Medusa pickup capability",[&]{artefact_pump();const auto v=action_view(*a);return v&&v->medusa_known&&v->medusa_pickup_available&&!v->medusa_carried;});
    wait("one explicit Medusa pickup",[&]{artefact_pump();return a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medusa);});
    wait("one actual owner Medusa custody callback",[&]{artefact_pump();return host.handle_native_guest_action(*a->lease,[&](const na::Accepted& req){CHECK(req.request().verb==na::Verb::pickup_medusa&&req.lease().same_lifetime(*a->lease));++medusa_effects;return na::Outcome{na::Status::pending};});});
    CHECK(!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medusa));
    medusa_state.medusa_carried=true;CHECK(!host.complete_native_guest_action(*a->lease,medusa_state));
    medusa_state.native_medusa_pickup=true;medusa_provider=false;CHECK(!host.complete_native_guest_action(old_lease,medusa_state));
    wait("exact native Medusa final custody proof",[&]{artefact_pump();return host.complete_native_guest_action(*a->lease,medusa_state);});
    wait("Medusa carried only after confirmed receipt",[&]{artefact_pump();const auto v=action_view(*a);return v&&v->medusa_carried&&v->native_medusa_pickup&&!v->medusa_pickup_available;});
    CHECK(medusa_effects==1&&!host.complete_native_guest_action(*a->lease,medusa_state)&&!a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::pickup_medusa));
    // A native callback reporting an inconsistent committed result might
    // have already changed state. It is not a no-effect denial and cannot
    // permit another dialogue or inventory mutation on this live role.
    CHECK(host.enable_native_guest_dialogue_host());
    wait("fresh role dialogue subscription for malformed terminal check",[&]{pump();(void)a->ep.subscribe_native_guest_dialogue(*a->offer,fox,a->grant,*a->local);
        const auto v=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return v&&v->status==nd::Status::idle;});
    const nd::Contact final_contact{41,npc.story,npc.id,npc.name};
    wait("exact visit for inconsistent commit",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0);});
    wait("exact offered row before inconsistent commit",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& req){
        CHECK(req.request().verb==nd::Verb::begin);return nd::Outcome{nd::Status::offered,final_contact,303,{"One genuine choice"},{},{}};});});
    wait("visible exact offered row",[&]{pump();const auto v=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return v&&v->token==303;});
    wait("one original selected row",[&]{pump();return a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::choose,303,0);});
    unsigned inconsistent_commits=0;
    wait("inconsistent synchronous committed owner result",[&]{pump();return host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted& req){
        CHECK(req.request().verb==nd::Verb::choose&&req.request().token==303);++inconsistent_commits;
        return nd::Outcome{nd::Status::committed,final_contact,0,{},"Different reported choice","Done"};});});
    wait("terminal recovery not no-effect denial",[&]{pump();const auto v=a->ep.native_guest_dialogue_view(*a->offer,fox,a->grant,*a->local);return v&&v->status==nd::Status::recovery;});
    CHECK(inconsistent_commits==1&&host.take_native_guest_dialogue_events().empty()&&
        !a->ep.submit_native_guest_dialogue(*a->offer,fox,a->grant,*a->local,nd::Verb::begin,0,0)&&
        !a->ep.submit_native_guest_action(*a->offer,fox,a->grant,*a->local,na::Verb::use_medkit)&&
        !host.handle_native_guest_dialogue(*a->lease,[&](const nd::Accepted&){++inconsistent_commits;return nd::Outcome{};}));
    // An ambiguous local provisioning list must fail closed instead of
    // creating duplicate entitlements or retaining a previous pair.
    CHECK(!host.enable_observer_party_actions_host({fox,fox}));
    CHECK(!host.observer_action_binding(*a->lease)&&!host.native_guest_role_current(*a->lease));
    CHECK(!a->ep.id()&&!b->ep.id()&&!duplicate.id()&&!a->ep.is_ready()&&!b->ep.is_ready()&&host.sync_members().empty());
    std::cout<<"NATIVE_MANAGED_PARTY_OK two independent ACKs, exact owner motion/action receipt and dialogue, common journal/census/ground, duplicate denied, reconnected role and selective withdrawal\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

#include <set>
#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include "typed_stock_quest.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace nd=native_guest_dialogue;namespace na=native_guest_action;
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
    AgentState npc;npc.id=71;npc.story=19;npc.section=9;npc.level=level;npc.health=1000;npc.name="Guide";
    bootstrap::BaselineId base{epoch,level,821,45000,1};
    auto publish_base=[&]{wait("environment sample",[&]{host.poll();return host.observe_environment(sky);});
        (void)host.observe_journal({});(void)host.observe_agent(npc);return host.publish_agent_scan(true,{{npc.id,npc.life}})&&host.publish_dropin(profile,campaign,base);};
    CHECK(publish_base());
    CHECK(guest.connect_dropin(guest_port,profile,"127.0.0.1",true,true,true,false,true)&&legacy.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    observer_control::Book<Body> book;int server,scene,story;
    auto pump=[&]{host.poll();host.observe_agent(npc);(void)host.publish_agent_scan(true,{{npc.id,npc.life}});if(guest.active())guest.poll();if(legacy.active())legacy.poll();host.enable_observer_actions_host(member);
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
    CHECK(!host.native_guest_only_party_member(*lease)); // no admitted role, no party query
    const native_guest_motion::Wish intent{{70,70,-9000,500},native_guest_motion::Pace::run,true,false,true};
    CHECK(!guest.submit_native_guest_motion(o,member,grant,local,intent)&&!host.take_native_guest_motion(*lease));
    CHECK(host.enable_native_guest_dialogue_host()&&!guest.subscribe_native_guest_dialogue(o,member,grant,local));
    CHECK(!host.take_native_guest_motion(*lease)); // repeated provisioning reads must not retire future active input
    CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));
    wait("confirmed local owner ACK",[&]{drive();return bool(host.native_guest_role_current(*lease));});
    const auto acknowledged=*host.native_guest_role_current(*lease);
    CHECK(!host.native_guest_only_party_member(*lease)); // another connected legacy/pending guest makes party incomplete
    ++sample_role.step;
    wait("unacknowledged newer role grant", [&]{drive();auto r=guest.native_guest_role_view(o,member,grant,local);return r&&r->sequence>acknowledged.sequence;});
    const auto still_acknowledged=host.native_guest_role_current(*lease);
    CHECK(still_acknowledged&&still_acknowledged->sequence==acknowledged.sequence&&still_acknowledged->solved==acknowledged.solved);
    wait("managed role new solved step",[&]{drive();auto r=guest.native_guest_role_view(o,member,grant,local);if(r)CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));return r&&r->solved==sample_role;});
    // Actual typed motion reaches only this exact own ACKed role. Native
    // fixture remains source-shape only, no stock actor/Ready claimed.
    CHECK(!guest.submit_native_guest_motion(o,wrong,grant,local,intent)&&!guest.submit_native_guest_motion(o,member,grant+1,local,intent)&&
          !guest.submit_native_guest_motion(o,member,grant,bad,intent)&&!legacy.submit_native_guest_motion(lo,member,grant,local,intent));
    auto tick=[&]{++sample_role.step;drive();if(guest.native_guest_role_view(o,member,grant,local))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local));};
    // Actual managed transport: no legacy role or unacknowledged scope can
    // submit. Owner-thread fixture returns typed speech only, never a quest.
    CHECK(!guest.subscribe_native_guest_dialogue(o,wrong,grant,local)&&!legacy.subscribe_native_guest_dialogue(lo,member,grant,local));
    wait("OV7 subscribe", [&]{tick();return guest.subscribe_native_guest_dialogue(o,member,grant,local);});
    wait("OV7 subscription receipt", [&]{tick();(void)guest.subscribe_native_guest_dialogue(o,member,grant,local);const auto r=guest.native_guest_dialogue_view(o,member,grant,local);return r&&r->status==nd::Status::idle;});
    // Real reliable lanes with a first-armed shaped receipt. The fixture
    // supplies the exact owner outcome; it is not a retail inventory grant.
    CHECK(host.enable_native_guest_action_host(na::weapon_caps));
    auto weapon_view=[&]{return guest.native_guest_action_view(o,member,grant,local);};
    wait("OV11 first-armed subscribe",[&]{tick();return guest.subscribe_native_guest_action(o,member,grant,local);});
    wait("OV11 initial owner receipt",[&]{tick();(void)guest.subscribe_native_guest_action(o,member,grant,local);return host.handle_native_guest_action(*lease,[&](const na::Accepted& req){
        CHECK(na::subscription(req.request().verb)&&req.request().ordinal==0);return na::Outcome{na::Status::idle,1,true,na::weapon_caps,2,true,{true,true,false,0,8}};});});
    wait("OV11 first-armed readback",[&]{tick();auto a=weapon_view();return a&&a->status==na::Status::idle&&a->weapon.known&&a->weapon.reserve==8;});
    // A connected legacy observer cannot establish the single-owner mutation
    // fence. Its presence still permits the exact read-only inventory above.
    const auto read_only=weapon_view();CHECK(read_only&&!(read_only->capabilities&na::reload_pm_cap)&&
          !guest.submit_native_guest_action(o,member,grant,local,na::Verb::reload_pm));
    legacy.close();
    wait("sole owner of native R",[&]{tick();return host.native_guest_only_party_member(*lease);});
    // Wait for the next actual subscription response issued in this cohort,
    // not the cached, correctly read-only two-peer receipt.
    wait("single-owner R capability",[&]{tick();(void)guest.subscribe_native_guest_action(o,member,grant,local);
        const auto v=weapon_view();return v&&(v->capabilities&na::reload_pm_cap);});
    wait("send native R before dialogue",[&]{tick();return guest.submit_native_guest_action(o,member,grant,local,na::Verb::reload_pm);});
    CHECK(!guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::begin,0,0)); // R still in flight, no stale E
    wait("R owner fixture effect",[&]{tick();return host.handle_native_guest_action(*lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::reload_pm);return na::Outcome{na::Status::applied,1,true,0,2,true,{true,true,false,8,0}};});});
    wait("R definitive receipt permits dialogue",[&]{tick();auto a=weapon_view();return a&&a->status==na::Status::applied&&a->weapon.rounds==8&&a->weapon.reserve==0;});
    // Rejoin a real separate legacy observer for the negative dialogue feed
    // assertion below; never exercise that check on a disconnected endpoint.
    CHECK(legacy.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    wait("legacy spectator snapshot",[&]{tick();return legacy.dropin_snapshot_complete();});
    const auto spectator=*legacy.dropin_offer();CHECK(legacy.request_observer_control(spectator));
    wait("legacy spectator body",[&]{tick();return bool(legacy.observer_control_view(spectator));});
    CHECK(!host.native_guest_only_party_member(*lease));
    unsigned handled=0;nd::Contact contact{41,npc.story,npc.id,"Guide"};
    if(!transit){
        // The following deliberately withheld owner poll must start with
        // a genuinely refreshed game source, not a 249ms-old OV2 that could
        // expire independently of dialogue admission on a busy machine.
        const auto game_before=guest.native_guest_game_view(o,member,grant);CHECK(game_before);
        wait("fresh game source before compressed dialogue", [&]{tick();auto fresh=guest.native_guest_game_view(o,member,grant);
            return fresh&&fresh->sequence>game_before->sequence&&host.native_guest_role_current(*lease);});
    }
    wait("targetless BEGIN", [&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::begin,0,0);});
    CHECK(!guest.submit_native_guest_action(o,member,grant,local,na::Verb::equip_pm)); // E outstanding, no native T
    // Real reliable delivery jitter: the first successfully sent request is
    // held until its client-side 100ms cooldown has elapsed. The host may
    // admit it much later than the guest sent it. A legitimate following
    // choice can then arrive immediately, within the host's own cooldown.
    // Keep the WAN fixtures' actual relay RTT unchanged.
    if(!transit){
        std::this_thread::sleep_for(milliseconds(125));
        CHECK(host.native_guest_role_current(*lease)&&host.native_guest_dialogue_current(*lease)); // still actual owner before resuming the poll
    }
    steady_clock::time_point begin_consumed{};
    wait("owner-frame BEGIN", [&]{tick();const auto owner_frame=steady_clock::now();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted& a){
        begin_consumed=owner_frame;
        CHECK(a.lease().same_lifetime(*lease)&&a.request().verb==nd::Verb::begin&&a.request().token==0&&a.live(native_guest_motion::millis()));
        ++handled;return nd::Outcome{nd::Status::offered,contact,101,{"Ask about work"},{},{}};
    });});
    wait("recipient offer", [&]{tick();auto offer=guest.native_guest_dialogue_view(o,member,grant,local);return offer&&offer->status==nd::Status::offered&&offer->token==101;});
    CHECK(!guest.submit_native_guest_action(o,member,grant,local,na::Verb::equip_pm)); // actual offered quest remains exact
    CHECK(!guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,102,0)&&
          !guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,101,1));
    wait("choice", [&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,101,0);});
    wait("owner-frame choice", [&]{tick();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted& a){
        CHECK(a.request().verb==nd::Verb::choose&&a.request().token==101&&a.request().row==0);
        // No callback can run before the previous owner's local cooldown.
        // Deferral retains exactly this request; it must not make us issue it
        // again, advance a token, or mint a new dialogue offer.
        CHECK(steady_clock::now()-begin_consumed>=milliseconds(100));++handled;
        return nd::Outcome{nd::Status::spoken,contact,102,{"Yes","No"},"Ask about work","Can you help?"};
    });});
    wait("next original choices", [&]{tick();auto offer=guest.native_guest_dialogue_view(o,member,grant,local);return offer&&offer->token==102&&offer->options.size()==2;});
    auto host_events=host.take_native_guest_dialogue_events();CHECK(host_events.size()==1&&host_events[0].speaker==lease->peer()&&!host_events[0].committed);
    std::vector<nd::Event> guest_events;
    wait("guest accepted event", [&]{tick();auto rows=guest.take_native_guest_dialogue_events(o,member,grant,local);guest_events.insert(guest_events.end(),rows.begin(),rows.end());return !guest_events.empty();});
    CHECK(guest_events.size()==1&&guest_events[0].selected=="Ask about work"&&guest_events[0].npc_reply=="Can you help?");
    CHECK(legacy.active()&&!legacy.native_guest_dialogue_view(spectator,member,grant,local)&&legacy.take_native_guest_dialogue_events(spectator,member,grant,local).empty());
    // The local two-player area query is unavailable as long as any other
    // probe (even a legacy observer, not a Ready member) could be omitted.
    legacy.close();
    wait("sole acknowledged party member",[&]{tick();return host.native_guest_only_party_member(*lease);});

    CHECK(handled==2&&!host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted&){++handled;return nd::Outcome{};}));
    wait("decline", [&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,102,1);});
    wait("owner-frame decline", [&]{tick();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted& a){
        CHECK(a.request().token==102&&a.request().row==1);++handled;return nd::Outcome{nd::Status::closed,contact,0,{},"No",{}};
    });});
    wait("closed reply", [&]{tick();auto r=guest.native_guest_dialogue_view(o,member,grant,local);return r&&r->status==nd::Status::closed;});
    wait("T after exact closed dialogue",[&]{tick();return guest.submit_native_guest_action(o,member,grant,local,na::Verb::equip_pm);});
    wait("T owner fixture effect",[&]{tick();return host.handle_native_guest_action(*lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::equip_pm);return na::Outcome{na::Status::applied,1,true,0,2,true,{true,true,true,8,0}};});});
    wait("T definitive hand receipt",[&]{tick();auto a=weapon_view();return a&&a->status==na::Status::applied&&a->weapon.hand&&a->weapon.rounds==8;});

    CHECK(handled==3&&!guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,102,1));
    std::cout<<"OV7_MANAGED_ENET_OK actual ACK gate, exact owner choices, host and guest speech, no pending/legacy/Ready\n";
    {
        // This is a fixture owner, not a loaded retail NPC. Exercise the real
        // typed gate, OV7 recipient/ACK handling, journal and late join together.
        namespace tq=typed_stock_quest;int task=0,body_cookie=0,client_cookie=0,bag=0,stable_bag=0;
        lifetime::Owner actor_life,scene_life,owner_life;
        stock_quest::Context context{{{1,2},{3,4}},epoch,level,lease->world(),&story,&server};
        tq::Scope qs{context,lease->peer(),request.identity.id,request.identity.native_client,contact.native_id,contact.story,contact.agent,
            member.player(),lease->body_lifetime(),actor_life.mark(),scene_life.mark(),owner_life.mark(),&npc,&body_cookie,&client_cookie,
            tq::ManagedVisit{request.identity.birth,request.grant,sample_role.role,&body_cookie}};
        tq::BagStamp bags{{&bag,qs.actor,17,1,{}},{&stable_bag,0,66,2,{}}};
        stock_quest::View progress{context,{},{}};const JournalKey key{journal_capture::content("fixture_job"),55,0};
        tq::Gate once;std::uint64_t token=0;unsigned commits=0;std::set<std::string> flags;
        auto round=[&](tq::Kind kind){
            const bool grant_task=kind==tq::Kind::grant,finish=kind==tq::Kind::finish;
            tq::Definition d{kind,"job","0",grant_task?"job_given":finish?"job_done":"earlier_flag","fixture_job","job_done",
                grant_task?"Take job":finish?"Finish job":"Advance job",{},{},grant_task?std::nullopt:std::optional<JournalKey>(key),{"text","caption","title","objective","1"}};
            d.completion.additional={"earlier_flag"};
            if(finish)d.completion.held={"earlier_flag"};
            tq::Snapshot proof{qs,d,progress,bags};CHECK(tq::valid(proof));
            wait("quest BEGIN",[&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::begin,0,0);});
            wait("quest offer",[&]{tick();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted& intent){
                CHECK(intent.live(native_guest_motion::millis())&&intent.request().verb==nd::Verb::begin);
                auto offer=once.publish(proof,tq::Clock::now());CHECK(offer);token=offer->token;
                return nd::Outcome{nd::Status::offered,contact,token,{offer->label},{},{}};
            });});
            wait("quest select",[&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,token,0);});
            wait("once-only guarded quest",[&]{tick();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted& intent){
                CHECK(intent.live(native_guest_motion::millis())&&intent.request().verb==nd::Verb::choose&&intent.request().token==token);
                auto r=once.take(token,proof,tq::Clock::now());CHECK(r);
                auto after=progress;
                if(kind==tq::Kind::progress)CHECK(once.prepare_progress(*r,flags));
                CHECK(flags.insert(d.give_info).second); // fixture's actual host info-store effect
                if(finish){after.book.rows.front().phase=QuestPhase::completed;after.book.rows.front().selected=false;}
                else if(grant_task){after.roots.emplace(key,&task);after.book.rows.push_back({key,0,QuestPhase::active,true,"Fixture job",""});}
                else CHECK(once.confirm_progress(*r,qs,after,bags,flags));
                CHECK(tq::terminal_info_readback(d,[&](const std::string& flag){return bool(flags.count(flag));}));
                CHECK(once.finish(*r,qs,after,bags)&&!once.take(token,proof,tq::Clock::now()));progress=std::move(after);++commits;
                CHECK(host.observe_journal(progress.book)==(kind!=tq::Kind::progress));return nd::Outcome{nd::Status::committed,contact,0,{},d.label,{}};
            });});
            wait("guest canonical quest",[&]{tick();host.observe_journal(progress.book);auto q=guest.dropin_journal_view(o);
                auto r=guest.native_guest_dialogue_view(o,member,grant,local);
                return q&&q->rows==progress.book.rows&&r&&r->status==nd::Status::committed&&r->selected==d.label;});
            CHECK(!guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,token,0)&&!host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted&){++commits;return nd::Outcome{};}));
        };
        round(tq::Kind::grant);round(tq::Kind::progress);
        CHECK(commits==2&&flags.count("earlier_flag")&&!flags.count("job_done")&&progress.book.rows.front().phase==QuestPhase::active);
        round(tq::Kind::finish);CHECK(commits==3&&progress.book.rows.size()==1&&progress.book.rows.front().phase==QuestPhase::completed);
        Endpoint late;CHECK(late.connect_dropin(port,profile,"127.0.0.1",true));
        wait("late completed journal",[&]{tick();host.observe_journal(progress.book);late.poll();const auto newer=late.dropin_offer();
            const auto journal=newer?late.dropin_journal_view(*newer):nullptr;return journal&&journal->rows==progress.book.rows&&host.native_guest_role_current(*lease);});
        CHECK(!late.is_ready()&&!late.id()&&host.sync_members().empty());
        CHECK(host.native_guest_role_current(*lease)&&!host.native_guest_only_party_member(*lease)); // late pending observer, not stale ACK
        late.close();
        std::cout<<"OV7_SHARED_QUEST_ROUNDTRIP_OK accepted, progressed and finished once; active guest and late journal agree\n";
    }
    // A real choice may already be queued while the owner frame is busy.
    // Withhold only owner handling, not network/role ticks. Expire the
    // contacted NPC before claiming, so no native callback can produce an
    // irreversible quest effect from the formerly valid visit.
    wait("visit for lost NPC", [&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::begin,0,0);});
    wait("visit offered", [&]{tick();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted&){
        return nd::Outcome{nd::Status::offered,contact,303,{"Last offer"},{},{}};
    });});
    wait("visit choice ready", [&]{tick();auto offer=guest.native_guest_dialogue_view(o,member,grant,local);return offer&&offer->token==303;});
    wait("visit choice queued", [&]{tick();return guest.submit_native_guest_dialogue(o,member,grant,local,nd::Verb::choose,303,0);});
    const auto release_contact=steady_clock::now()+milliseconds(150+2*transit);
    while(steady_clock::now()<release_contact){tick();std::this_thread::sleep_for(milliseconds(2));}
    const auto queued=host.native_guest_dialogue_current(*lease);CHECK(queued&&queued->token==303);
    npc.life=AgentLife::dead;npc.health=0;CHECK(host.observe_agent(npc)&&host.publish_agent_scan(true,{{npc.id,npc.life}}));
    bool lost_native_callback=false;
    CHECK(!host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted&){
        lost_native_callback=true;return nd::Outcome{nd::Status::committed,contact,0,{},"Last offer",{}};
    })&&!lost_native_callback);
    wait("lost NPC visit withheld", [&]{tick();auto r=guest.native_guest_dialogue_view(o,member,grant,local);return r&&r->status==nd::Status::stale;});
    CHECK(!lost_native_callback&&host.native_guest_role_current(*lease));
    std::cout<<"OV7_LOST_CONTACT_WITHHELD_OK pending valid choice cannot outlive its actual NPC\n";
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
    auto tick3=[&]{++sample_role.step;drive();if(guest.native_guest_role_view(o,member,grant,local3))CHECK(guest.acknowledge_native_guest_role(o,member,grant,local3));};
    CHECK(host.enable_native_guest_dialogue_host());
    wait("third dialogue subscription",[&]{tick3();return guest.subscribe_native_guest_dialogue(o,member,grant,local3);});
    wait("third dialogue idle",[&]{tick3();auto q=guest.native_guest_dialogue_view(o,member,grant,local3);return q&&q->status==nd::Status::idle;});
    wait("third dialogue begin",[&]{tick3();return guest.submit_native_guest_dialogue(o,member,grant,local3,nd::Verb::begin,0,0);});
    wait("native uncertain owner result",[&]{tick3();return host.handle_native_guest_dialogue(*lease,[&](const nd::Accepted&){return nd::Outcome{nd::Status::recovery,{},{},{},{},{}};});});
    wait("terminal dialogue receipt",[&]{tick3();auto q=guest.native_guest_dialogue_view(o,member,grant,local3);return q&&q->status==nd::Status::recovery;});
    CHECK(!guest.submit_native_guest_dialogue(o,member,grant,local3,nd::Verb::begin,0,0));

    wait("stalled physical solver",[&]{drive();auto r=guest.native_guest_role_view(o,member,grant,local3);if(r)CHECK(guest.acknowledge_native_guest_role(o,member,grant,local3));return !host.native_guest_role_current(*lease);});
    CHECK(!host.publish_native_guest_role(role)&&!host.native_guest_only_party_member(*lease));
    std::cout<<"NATIVE_MANAGED_ROLE_ENET_OK actual role request, independently verified host source, repeated exact scoped ACK, own movement/jump/expiry, proof loss and no stock Ready\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

// Real ENet journal receiver and transport lifecycle; native role/custody is
// deliberately only a contract fixture until a playable guest actor exists.
#include "admitted_guest_diary.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace gd=guest_diary;
using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"admitted guest diary "<<__LINE__<<": " #x "\n";return 1;}}while(false)
const party_profile::World world{{21,22},{23,24}};
const personal::Guid campaign{31,32},guest{33,34},story{35,36};
const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"guest-diary"),wire_version};
const JournalKey focus_key{12,200,1};
JournalBook book(unsigned n=0){
    JournalBook b;
    if(!n)b.rows.push_back({{11,100,0},0,QuestPhase::active,true,"First mission","Find the guide"});
    b.rows.push_back({focus_key,0,n?QuestPhase::completed:QuestPhase::active,false,"Repeat mission","Shared progress"});
    b.rows.push_back({focus_key,1,n?QuestPhase::completed:QuestPhase::active,false,"Objective","A shared objective"});
    for(unsigned i=0;i<n;++i)b.rows.push_back({{100+i,400+i,0},0,QuestPhase::active,false,"More missions","Read only"});
    return b;
}
int main(){
    Endpoint host,member,probe_host,pending;std::uint16_t port=43840,probe_port=43910;
    while(port<43910&&!host.listen(port,profile))++port;
    while(probe_port<43980&&!probe_host.listen_dropin(probe_port,profile,919))++probe_port;
    // Real normal and pending endpoints are DIFFERENT host protocols. The
    // drop-in listener intentionally cannot promote ordinary wire Ready.
    CHECK(port<43910&&probe_port<43980&&host.ready()&&member.connect(port,profile)&&probe_host.ready()&&pending.connect_dropin(probe_port,profile,"127.0.0.1",true));
    EnvironmentState sky;sky.level=campaign_level_id(profile.adapter);sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_journal(book())&&probe_host.observe_environment(sky)&&probe_host.publish_agent_scan(true,{})&&probe_host.observe_journal(book())&&probe_host.publish_dropin(profile,campaign,{71,sky.level,678,1024,1}));
    auto pump=[&]{host.poll();member.poll();if(member.id()&&!member.is_ready())member.ready();probe_host.observe_journal(book());probe_host.poll();pending.poll();std::this_thread::sleep_for(milliseconds(3));};
    auto until=[&](auto condition){auto end=steady_clock::now()+seconds(5);while(steady_clock::now()<end){pump();if(condition())return true;}return false;};
    CHECK(until([&]{return member.campaign_quest_baseline(profile,1)&&pending.dropin_snapshot_complete();}));
    auto offer=pending.dropin_offer();CHECK(offer&&until([&]{return bool(pending.dropin_journal_view(*offer));}));
    const auto socket=member.admitted_journal_socket(profile,1);CHECK(socket.alive());
    CHECK(!host.admitted_journal_socket(profile,1).alive()&&!pending.admitted_journal_socket(profile,1).alive());
    CHECK(!member.admitted_journal_socket(profile,3).alive()&&!member.admitted_journal_socket(Profile{profile.game,"openxray16:jupiter",profile.manifest,wire_version},1).alive());
    // Fixture-only independent role facts: not a real CActor, CInventoryOwner
    // or admission. A future native owner must prove these before constructing a Scope.
    lifetime::Owner scene_life,actor_life,owner_life,lease_life;
    int scene=0,actor=0,owner=0,inventory=0;
    auto binding=personal::bind_guest(profile,campaign,guest);CHECK(binding);
    gd::Scope scope{gd::Role::admitted_guest,profile,world,*binding,story,member.id(),1,71,42,
        socket,scene_life.mark(),actor_life.mark(),owner_life.mark(),lease_life.mark(),&scene,&actor,&owner,&inventory};
    auto inspect=[&]()->std::optional<gd::Scope>{return scope;};
    gd::Gate gate;CHECK(gate.begin(member,inspect));
    CHECK(gate.press(member,inspect,journal_view::Action::toggle,3));
    CHECK(gate.focus(member,inspect,focus_key,1));
    auto selected=[&](QuestPhase phase){return gate.visit(member,inspect,[&](const journal_view::Model& view){return view.open()&&view.item()&&view.item()->key==focus_key&&view.item()->objective==1&&view.item()->phase==phase;});};
    CHECK(selected(QuestPhase::active));
    CHECK(!gate.focus(member,inspect,{12,200,0},1)&&selected(QuestPhase::active)); // exact occurrence
    CHECK(!gate.focus(member,inspect,focus_key,99)&&selected(QuestPhase::active));
    auto denied=[&](const gd::Scope& invalid,Endpoint& ep){gd::Gate refuse;return !refuse.begin(ep,[&]()->std::optional<gd::Scope>{return invalid;})&&refuse.retired();};
    auto wrong=scope;wrong.role=gd::Role::prepared_observer;CHECK(denied(wrong,member));
    wrong=scope;wrong.native_actor=0;CHECK(denied(wrong,member));
    wrong=scope;wrong.native_client=0;CHECK(denied(wrong,member));
    wrong=scope;wrong.inventory=nullptr;CHECK(denied(wrong,member));
    wrong=scope;wrong.owner_life=wrong.actor_life;CHECK(denied(wrong,member));
    wrong=scope;wrong.story_player=guest;CHECK(denied(wrong,member));
    wrong=scope;wrong.world.graph[0]++;CHECK(denied(wrong,member));
    wrong=scope;wrong.socket=pending.dropin_link_lifetime();CHECK(denied(wrong,pending)&&denied(wrong,member));
    CHECK(denied(scope,host));
    auto peer_mismatch=scope;peer_mismatch.peer=member.id()+1;CHECK(denied(peer_mismatch,member));
    bool foreign_called=false,foreign_view=true;
    std::thread other([&]{foreign_view=gate.visit(member,[&]()->std::optional<gd::Scope>{foreign_called=true;return scope;},[](const auto&){return true;});});
    other.join();CHECK(!foreign_view&&!foreign_called&&!gate.retired()&&selected(QuestPhase::active));
    // Fresh receipt with changed actual native owner cannot reuse a bound gate.
    gd::Gate replaced;CHECK(replaced.begin(member,inspect));int replacement_owner=0;
    auto changed=scope;changed.owner=&replacement_owner;
    CHECK(!replaced.visit(member,[&]()->std::optional<gd::Scope>{return changed;},[](const auto&){return true;})&&replaced.retired());
    // Destination cursor survives row reordering and multi-flush complete revision.
    CHECK(host.observe_journal(book(45)));
    CHECK(until([&]{return member.journal()&&member.journal()->revision==1&&!member.campaign_quest_baseline(profile,1);}));
    bool visited=false;CHECK(!gate.visit(member,inspect,[&](const auto&){visited=true;return true;})&&!visited&&!gate.retired());
    CHECK(!gate.press(member,inspect,journal_view::Action::next,3));
    CHECK(until([&]{return member.campaign_quest_baseline(profile,1)&&member.campaign_quest_baseline(profile,1)->revision==2;}));
    CHECK(selected(QuestPhase::completed));
    auto omitted=book(45);omitted.omitted=1;CHECK(host.observe_journal(omitted));
    CHECK(until([&]{return member.journal()&&member.journal()->revision==3;}));
    CHECK(!selected(QuestPhase::completed)&&!gate.retired());
    CHECK(host.observe_journal(book(45))&&until([&]{auto b=member.campaign_quest_baseline(profile,1);return b&&b->revision==4;}));
    CHECK(selected(QuestPhase::completed));
    // Read-only focus/navigation cannot modify the canonical host book.
    const auto canonical=host.journal();CHECK(canonical&&canonical->revision==4&&canonical->rows==book(45).rows);
    // Source lifetime invalidation (lease) immediately prevents even cached drawing.
    gd::Gate stale;CHECK(stale.begin(member,inspect));lease_life.retire();
    CHECK(!stale.visit(member,inspect,[&](const auto&){visited=true;return true;})&&stale.retired());
    CHECK(!gate.press(member,inspect,journal_view::Action::toggle,3)&&gate.retired());
    lifetime::Owner next_lease;scope.lease_life=next_lease.mark();
    gd::Gate fresh;CHECK(fresh.begin(member,inspect));
    host.dialogue_barrier(true);CHECK(until([&]{return !member.ground_generation();}));
    CHECK(!fresh.visit(member,inspect,[](const auto&){return true;})&&fresh.retired());
    host.dialogue_barrier(false);CHECK(host.ground_generation()==3&&host.observe_journal(book()));
    CHECK(until([&]{return bool(member.campaign_quest_baseline(profile,3));}));
    CHECK(!fresh.begin(member,inspect));
    // A real rollback revokes independent native lifetime/lease owners and
    // requires an explicitly newly verified actor/owner. Do not recover by
    // editing generation on the old admission evidence.
    next_lease.retire();actor_life.retire();owner_life.retire();
    lifetime::Owner recovered_lease,recovered_actor,recovered_owner;
    scope.generation=3;scope.lease_life=recovered_lease.mark();scope.actor_life=recovered_actor.mark();scope.owner_life=recovered_owner.mark();
    gd::Gate reopened;CHECK(reopened.begin(member,inspect));
    CHECK(reopened.visit(member,inspect,[](const auto& m){return !m.open()&&m.book()&&m.book()->epoch==3;}));
    // Reusing the Endpoint object on a new socket cannot reuse the previous mark.
    member.close();CHECK(!socket.alive());CHECK(!reopened.visit(member,inspect,[](const auto&){return true;})&&reopened.retired());
    CHECK(member.connect(port,profile)&&until([&]{return bool(member.campaign_quest_baseline(profile,3));}));
    gd::Gate reused;CHECK(!reused.begin(member,inspect)&&reused.retired());
    const auto new_socket=member.admitted_journal_socket(profile,3);
    CHECK(new_socket.alive()&&!new_socket.same(socket));
    // Native owner would revoke the old lease on reconnect and create a fresh
    // one only after genuine admission; now test transport freshness separately.
    recovered_lease.retire();lifetime::Owner reconnect_lease;scope.lease_life=reconnect_lease.mark();scope.peer=member.id();scope.socket=new_socket;
    gd::Gate stalled;CHECK(stalled.begin(member,inspect));
    std::this_thread::sleep_for(milliseconds(2700)); // no ENet owner polling/receive on either endpoint
    CHECK(new_socket.alive()&&!member.admitted_journal_socket(profile,3).alive());
    CHECK(!stalled.visit(member,inspect,[](const auto&){return true;})&&stalled.retired());
    // Ordinary Free Play keeps its complete, epoch-zero journal but cannot
    // produce the newly added Shared Campaign guest diary link mark.
    member.close();host.close();auto free=profile;free.manifest="free-diary";
    CHECK(host.listen(port,free)&&host.ready()&&member.connect(port,free)&&host.observe_journal(book()));
    CHECK(until([&]{return bool(member.journal());}));
    CHECK(member.journal()->epoch==0&&member.journal()->rows==book().rows&&!member.admitted_journal_socket(free,0).alive());
    std::cout<<"ADMITTED_GUEST_DIARY_CONTRACT_OK real normal ENet current complete journal, exact scope and focus; no native guest admission\n";
}

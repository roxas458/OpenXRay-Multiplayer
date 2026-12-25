#include "dropin_menu_probe.hpp"
#include "pending_resident_book.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <thread>
using namespace oxrmp;
namespace dm=dropin_menu;
namespace fs=std::filesystem;
#define CHECK(b) do{if(!(b)){std::cerr<<"menu live failure at "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const fs::path home=fs::temp_directory_path()/("oxrmp-menu-"+std::to_string(dm::time_ms())+"-"+std::to_string(std::random_device{}()));
    if(!dropin_local::io::make_private_leaf(home))return 1;
    struct Remove{fs::path p;~Remove(){std::error_code e;fs::remove_all(p,e);}} cleanup{home};
    const auto dir=home/"transfer",saves=home/"guest-saves";fs::create_directory(saves);
    {std::ofstream f(saves/"sentinel.scop");f<<"untouched";}
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_DROPIN","1")&&!_putenv_s("OXRMP_ADDRESS","localhost"));
    CHECK(!dm::opted_in()); // Explicit loopback IP, not a local-looking host name.
    CHECK(!_putenv_s("OXRMP_ADDRESS","127.0.0.1")&&!_wputenv_s(L"OXRMP_LOCAL_DROPIN_DIR",dir.c_str()));
#else
    CHECK(!setenv("OXRMP_LOCAL_DROPIN","1",1)&&!setenv("OXRMP_ADDRESS","localhost",1));
    CHECK(!dm::opted_in());
    CHECK(!setenv("OXRMP_ADDRESS","127.0.0.1",1)&&!setenv("OXRMP_LOCAL_DROPIN_DIR",dir.c_str(),1));
#endif
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_STATIC_MAP","0")&&!_putenv_s("OXRMP_LOCAL_CONTROL_OBSERVER","0")&&!_putenv_s("OXRMP_OBSERVER_ACTIONS","0")&&!_putenv_s("OXRMP_LOCAL_PREPARED_ACTOR","0"));
#else
    CHECK(!setenv("OXRMP_LOCAL_STATIC_MAP","0",1)&&!setenv("OXRMP_LOCAL_CONTROL_OBSERVER","0",1)&&!setenv("OXRMP_OBSERVER_ACTIONS","0",1)&&!setenv("OXRMP_LOCAL_PREPARED_ACTOR","0",1));
#endif
    CHECK(dm::opted_in());
    const auto campaign=dropin_local::initialize(dir);CHECK(campaign&&dropin_local::claim(dir,*campaign));
    const party_profile::World world{{11,12},{15,16}};
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto member_text=session+player;
    CHECK(dropin_local::io::write(home,"guest.member",dropin_local::Bytes(member_text.begin(),member_text.end())));
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto binding=dropin_member::configured_binding(profile,*campaign);
    CHECK(binding);
    const checkpoint_file::Header h{UINT32_MAX,7,90};const std::uint8_t fixture[]={2,3,4,5};
    const auto image=party_disk::capture(h.data(),fixture,sizeof(fixture));CHECK(image);
    const auto level=campaign_level_id(profile.adapter);
    bootstrap::BaselineId base{71,level,image->receipt,image->bytes.size(),1};
    auto m=dropin_local::describe(profile,world,*campaign,base);CHECK(m&&dropin_local::publish(dir,*m,image));
    Endpoint host;std::uint16_t port=38370;while(port<38410&&!host.listen_dropin(port,profile,723))++port;
    CHECK(port<38410&&host.ready());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};CHECK(host.observe_environment(sky));
    AgentState agent;agent.id=4;agent.section=5;agent.health=1000;agent.level=level;
    CHECK(host.observe_agent(agent)&&host.publish_agent_scan(true,{{4,AgentLife::alive}}));
    JournalBook book;book.rows={{{4,1,0},0,QuestPhase::failed,false,"Old job","Lost"}};
    CHECK(host.observe_journal(book)&&host.publish_dropin(profile,*campaign,base));
    dm::Request req{true,true,true,true,"127.0.0.1",port};
    dm::Probe probe;dm::Flow<dm::Probe> dialog(probe);
    auto run=[&]{
        dialog.start(req,dm::time_ms());
        auto until=std::chrono::steady_clock::now()+std::chrono::seconds(4);
        while(dialog.busy()&&std::chrono::steady_clock::now()<until){
            host.poll();dialog.tick(dm::time_ms());std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }host.poll();return dialog.result();
    };
    CHECK(run()==dm::Result::verified_locked&&probe.observed_level()=="zaton"&&probe.observed_world()==world);
    CHECK(host.sync_members().empty()); // no gameplay receipt or player appeared
    CHECK(!probe.has_surface()&&!probe.take_surface()); // no retained live socket by default
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_STATIC_MAP","1"));
#else
    CHECK(!setenv("OXRMP_LOCAL_STATIC_MAP","1",1));
#endif
    CHECK(run()==dm::Result::verified_locked&&probe.has_surface()&&probe.surface_current());
    const auto consumed=probe.take_surface();
    CHECK(consumed&&!probe.take_surface()&&consumed->world()==world&&consumed->level()=="zaton");
    bool native_seen=false;const auto native_capture=[&](const auto&...){native_seen=true;};
    CHECK(!consumed->native_actor_capable()&&!consumed->visit_native_actor(0,native_capture)&&!native_seen);

    bool inspected=false;
    CHECK(consumed->visit([&](const Endpoint& peer,const bootstrap::Offer& exact){
        inspected=peer.dropin_snapshot_complete()&&exact.campaign==*campaign&&bootstrap::same(exact,*peer.dropin_offer());
    })&&inspected&&host.sync_members().empty());
    // A read-only retained ticket cannot gain control when a process-local
    // mode changes. The control capability must have been requested at connect.
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_CONTROL_OBSERVER","1")&&!_putenv_s("OXRMP_OBSERVER_ACTIONS","1")&&!_putenv_s("OXRMP_LOCAL_PREPARED_ACTOR","1"));
#else
    CHECK(!setenv("OXRMP_LOCAL_CONTROL_OBSERVER","1",1)&&!setenv("OXRMP_OBSERVER_ACTIONS","1",1)&&!setenv("OXRMP_LOCAL_PREPARED_ACTOR","1",1));
#endif
    CHECK(!consumed->control_capable()&&!consumed->request_observer_control());
    CHECK(!consumed->native_actor_capable()&&!consumed->visit_native_actor(1,native_capture)&&!native_seen);
    CHECK(host.enable_observer_control_host());
    CHECK(run()==dm::Result::verified_locked&&probe.has_surface()&&probe.surface_current());
    const auto controlled=probe.take_surface();CHECK(controlled&&controlled->control_capable());
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
    CHECK(controlled->native_actor_capable()); // explicit NPSB, not ordinary control
#else
    CHECK(!controlled->native_actor_capable()); // standard overlay ignores the experimental flag
#endif
    CHECK(!controlled->visit_native_actor(0,native_capture)&&!native_seen);
    const auto clock_capture=[](const auto&...){throw std::runtime_error("unexpected native Game context");};
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_PREPARED_GAME","1"));
#else
    CHECK(!setenv("OXRMP_LOCAL_PREPARED_GAME","1",1));
#endif
    CHECK(!controlled->request_native_game(0)&&!controlled->visit_native_game(0,clock_capture));
    CHECK(host.observer_control_links().size==0); // mere title preflight never requests/allocates a body
    CHECK(controlled->request_observer_control()); // explicit native-stage caller boundary (fixture)
    auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(host.observer_control_links().size==0&&std::chrono::steady_clock::now()<until){
        host.poll();controlled->current();std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const auto links=host.observer_control_links();CHECK(links.size==1&&host.sync_members().empty());
    struct Body{};
    observer_control::Book<Body> residents;int server,scene,story;
    observer_control::Scope scope{&server,&scene,&story,links.members[0].offer.token.epoch,links.world,level};
    CHECK(residents.sync(scope,links,[](const auto&){return std::make_unique<Body>();})==1);
    const auto lease=residents.lease(links.members[0].offer.token);CHECK(lease&&host.arm_observer_control(*lease));
    std::optional<observer_control::View> accepted;
    const companion_input::BodyPose private_body{{100,200,300},500,1000};
    until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(!accepted&&std::chrono::steady_clock::now()<until){
        host.poll();host.publish_observer_feedback(*lease,private_body,700);
        controlled->visit([&](const Endpoint& peer,const bootstrap::Offer& exact){accepted=peer.observer_control_view(exact);});
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(accepted&&accepted->grant_serial&&accepted->body==private_body&&accepted->pitch==700);
    const companion_input::Move move{70,-70,-1200,800};
    CHECK(!controlled->send_observer_control(move,0)&&!controlled->send_observer_control(move,accepted->grant_serial+1));
    CHECK(controlled->send_observer_control(move,accepted->grant_serial));
    std::optional<companion_input::Move> applied;until=std::chrono::steady_clock::now()+std::chrono::seconds(1);
    while(!applied&&std::chrono::steady_clock::now()<until){
        host.poll();applied=host.read_observer_control(*lease);controlled->current();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(applied&&*applied==move&&host.sync_members().empty());
    // Exact local profile pairing is explicit and no action (including
    // read-only inspection) can precede it. Host is the only inventory owner.
    namespace action=observer_action;using static_surface::PairingPhase;
    const auto serial=accepted->grant_serial;
    CHECK(!controlled->visit_native_actor(serial,native_capture)&&!native_seen);
    CHECK(controlled->action_view(serial).phase==PairingPhase::unpaired);
    CHECK(!controlled->request_observer_pairing(serial+1));
    CHECK(!controlled->send_observer_action(action::Kind::inspect,serial));
    CHECK(host.enable_observer_actions_host(*binding));
    CHECK(controlled->request_observer_pairing(serial));
    int calls=0,private_medkits=1;
    auto execute=[&](const personal::Binding& who,action::Kind kind)->action::Outcome{
        if(!observer_action::same(who,*binding))return {};
        ++calls;
        switch(kind){
        case action::Kind::use_nearby:return action::Result::talk_requested;
        case action::Kind::inspect:return {action::Result::inspected,std::uint8_t(private_medkits),true};
        case action::Kind::drop_medkit:if(private_medkits==1){private_medkits=0;return {action::Result::dropped,0,true};}return {};
        case action::Kind::pickup_medkit:if(private_medkits==0){private_medkits=1;return {action::Result::picked_up,1,true};}return {};
        }return {};
    };
    auto pump=[&]{
        host.poll();host.publish_observer_feedback(*lease,private_body,700);
        host.handle_observer_action(*lease,execute);
        controlled->current();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(controlled->action_view(serial).phase!=PairingPhase::paired&&std::chrono::steady_clock::now()<until)pump();
    CHECK(controlled->action_view(serial).phase==PairingPhase::paired&&!calls&&!controlled->action_view(serial).receipt);
    // Even exact local pairing + controlled host body is not the distinct
    // native registry receipt: this portable host has no native CSE owner.
    CHECK(!controlled->visit_native_actor(serial,native_capture)&&
          !controlled->visit_native_actor(serial+1,native_capture)&&!native_seen);
    CHECK(!controlled->request_native_game(serial)&&!controlled->visit_native_game(serial,clock_capture));
    CHECK(!controlled->send_observer_action(action::Kind::drop_medkit,serial)); // count still unknown
    const auto perform=[&](action::Kind kind,action::Result expected,std::uint32_t seq,bool known,int count){
        const auto pause=std::chrono::steady_clock::now()+std::chrono::milliseconds(220);
        while(std::chrono::steady_clock::now()<pause)pump();
        if(!controlled->send_observer_action(kind,serial)||controlled->action_view(serial).receipt)return false;
        const auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while(std::chrono::steady_clock::now()<limit){
            pump();auto state=controlled->action_view(serial);const auto& r=state.receipt;
            if(r)return r->sequence==seq&&r->kind==kind&&r->result==expected&&r->inventory_known==known&&(!known||r->medkits==count);
        }return false;
    };
    CHECK(perform(action::Kind::use_nearby,action::Result::talk_requested,1,false,0));
    CHECK(!controlled->send_observer_action(action::Kind::drop_medkit,serial)); // talk result is not inventory
    CHECK(perform(action::Kind::inspect,action::Result::inspected,2,true,1));
    CHECK(!controlled->send_observer_action(action::Kind::pickup_medkit,serial)); // confirmed capacity full
    CHECK(perform(action::Kind::drop_medkit,action::Result::dropped,3,true,0)&&private_medkits==0);
    CHECK(perform(action::Kind::pickup_medkit,action::Result::picked_up,4,true,1)&&private_medkits==1&&calls==4);
    // Replacing the private member marker never transfers the live pairing.
    {std::ofstream f(home/"guest.member",std::ios::trunc);f<<session<<session;}
    CHECK(!controlled->send_observer_action(action::Kind::inspect,serial));
    CHECK(controlled->action_view(serial).phase==PairingPhase::revoked&&!controlled->action_view(serial).receipt);
    CHECK(!controlled->visit_native_actor(serial,native_capture)&&!native_seen);
    CHECK(!controlled->request_native_game(serial)&&!controlled->visit_native_game(serial,clock_capture));
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_PREPARED_GAME","0"));
#else
    CHECK(!setenv("OXRMP_LOCAL_PREPARED_GAME","0",1));
#endif
    CHECK(!controlled->request_observer_pairing(serial)&&calls==4&&host.sync_members().empty());
    {std::ofstream f(home/"guest.member",std::ios::trunc);f<<member_text;}
    CHECK(!controlled->request_observer_pairing(serial)); // require a new verified socket

#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_CONTROL_OBSERVER","0")&&!_putenv_s("OXRMP_OBSERVER_ACTIONS","0")&&!_putenv_s("OXRMP_LOCAL_PREPARED_ACTOR","0"));
#else
    CHECK(!setenv("OXRMP_LOCAL_CONTROL_OBSERVER","0",1)&&!setenv("OXRMP_OBSERVER_ACTIONS","0",1)&&!setenv("OXRMP_LOCAL_PREPARED_ACTOR","0",1));
#endif
    // A plausible file/metadata name is not proof: same-length corrupt bytes must fail.
    const auto path=dir/(m->slot+".scop");
    {std::fstream f(path,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('x');}
    CHECK(run()==dm::Result::bad_package&&host.sync_members().empty());
    // Changing only the on-disk advertisement can't switch the current host ticket.
    ++base.generation;m=dropin_local::describe(profile,world,*campaign,base);
    CHECK(m&&dropin_local::publish(dir,*m,image)&&run()==dm::Result::changed);
    host.fence_dropin();
    CHECK(!lease->alive()&&!host.observer_control_active(*lease));
    CHECK(!controlled->send_observer_control(move,accepted->grant_serial));
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(consumed->current()&&std::chrono::steady_clock::now()<deadline){host.poll();std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    CHECK(!consumed->current()&&!consumed->visit([](const Endpoint&,const bootstrap::Offer&){})&&host.sync_members().empty());
    // A cold rejoin must request precisely the newly observed local export,
    // never silently switch to a different file while opening the socket.
    const auto fresh=*m;
    auto stale=fresh;--stale.base.generation;stale.slot=dropin_local::name(stale.base);
    probe.require_candidate(stale);CHECK(run()==dm::Result::changed);
    CHECK(!probe.has_surface()&&host.sync_members().empty());
    CHECK(host.publish_dropin(profile,*campaign,base));
    probe.require_candidate(fresh);CHECK(run()==dm::Result::verified_locked&&probe.surface_current());
    auto rejoined=probe.take_surface();CHECK(rejoined&&!rejoined->automatic_pairing()&&rejoined->rejoin_still_current());
    CHECK(rejoined->visit([&](const Endpoint& peer,const bootstrap::Offer& ticket){
        (void)peer;if(!(ticket.base==fresh.base))throw std::runtime_error("stale rejoin offer");
    })&&host.sync_members().empty());
    probe.clear_requirement();
    // Fresh explicit check after replacing the real listening transport.
    // The prior acknowledged-role metadata is a fixture input, not a real
    // native actor. Both current offers/immutable export checks use ENet.
    std::optional<bootstrap::Offer> prior_offer;
    CHECK(rejoined->visit([&](const Endpoint&,const bootstrap::Offer& ticket){prior_offer=ticket;})&&prior_offer);
    native_guest_role::Scope old_scope{prior_offer->token,99,1,1,1,{8,9,10,binding->player()}};
    const native_guest_role::Frame old_role{native_guest_role::Op::grant,old_scope,1,{17,30}};
    auto prior=managed_rejoin::origin(*prior_offer,world,*binding,dir,port,old_role);CHECK(prior);
    const personal::Store private_store(home);
    const auto created=private_store.join(*binding,personal::Arrival::first,personal::StarterKit::managed_supplies);
    CHECK(created.record&&created.status==personal::Status::created);
    auto bag=created.record->state;bag.money=32;bag.health=807;
    CHECK(private_store.seal_checkpoint(profile,*campaign,{fresh.base.level,fresh.base.receipt,fresh.base.byte_count},
        {{*binding,created.record->revision,bag}}).status==personal::Status::created);
    rejoined.reset();host.close();
    CHECK(host.listen_dropin(port,profile,724)&&host.ready());
    CHECK(host.observe_environment(sky)&&host.observe_agent(agent)&&host.publish_agent_scan(true,{{4,AgentLife::alive}}));
    CHECK(host.observe_journal(book));
    const bootstrap::BaselineId reset_base{1,level,image->receipt,image->bytes.size(),1};
    const auto restarted=dropin_local::describe(profile,world,*campaign,reset_base);
    CHECK(restarted&&dropin_local::publish(dir,*restarted,image)&&host.publish_dropin(profile,*campaign,reset_base));
    CHECK(run()==dm::Result::verified_locked&&probe.surface_current());
    const auto checked_restart=probe.take_surface();CHECK(checked_restart);
    bool explicit_ok=false;
    CHECK(checked_restart->visit([&](const Endpoint& peer,const bootstrap::Offer& live){
        explicit_ok=peer.dropin_snapshot_complete()&&live.token.session!=prior_offer->token.session&&
            !managed_rejoin::matches(*prior,*restarted,live)&&
            managed_rejoin::explicit_returning(*prior,*restarted,*binding,dir,port,live);
    })&&explicit_ok&&host.sync_members().empty());
    CHECK(!managed_rejoin::explicit_returning(*prior,fresh,*binding,dir,port,*prior_offer));
    CHECK(std::distance(fs::directory_iterator(saves),fs::directory_iterator{})==1);
    std::ifstream f(saves/"sentinel.scop");std::string value;f>>value;CHECK(value=="untouched");
    std::cout<<"Main menu preflight/real loopback: correct offer, exact control/action grant and local pairing fence, stale offer, altered bytes, no gameplay member/guest files\n";
}

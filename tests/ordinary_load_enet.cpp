#include "menu_session.hpp"
#include "bridge.hpp"
#include "dialogue_transport.hpp"
#include "ground_loot_transport.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"ordinary load failure at "<<__LINE__<<": " #b "\n";return 1;}}while(false)
#include "ordinary_load.hpp"
int main(){
    const party_profile::World world{{11,12},{21,22}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"cop-local-test"),wire_version};
    std::uint16_t port=38510;Endpoint peer;while(port<38570&&!peer.listen(port,profile))++port;
    CHECK(port<38570);peer.close();
    menu_session::Settings cfg;auto select=[&](menu_session::Role role){
        if(menu_session::parse(role,"127.0.0.1",std::to_string(port).c_str(),cfg)!=menu_session::Input::ok)return false;
        cfg.shared_campaign=true;menu_session::select(cfg);return true;};
    CHECK(select(menu_session::Role::host));
    auto tick=[&]{float p[3]{},d[3]{0,0,1};native::tick([](const char*){},"zaton",p,d,0,0,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);};
    auto wait=[&](auto f){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        do{tick();for(auto& m:peer.poll())if(m.kind==Kind::welcome)peer.ready();
            if(f())return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));}while(std::chrono::steady_clock::now()<end);return false;};
    tick();CHECK(native::is_host()&&peer.connect(port,profile));
    JournalBook past,future;JournalRow row{{7,100,0},0,QuestPhase::completed,true,"Guide","Found"};
    future.rows={row};CHECK(native::observe_journal(future));
    CHECK(wait([&]{return peer.campaign_quest_baseline(profile,1)!=nullptr;}));
    // A native quest notification may already be queued while a stock load starts
    // synchronously, before the next owner-thread bridge tick drains it.
    AgentState npc;npc.id=71;npc.level=native::campaign_level();npc.section=section_id("guide");npc.story=7;npc.health=1000;npc.name="Guide";
    CHECK(native::observe_agent(npc));
    const auto notify=[&]{
        if(!native::talk_publish({0,npc.level,npc.id,44,{{55,"Found him"}},"Guide"}))return false;
        const auto offer=native::talk_offer();
        native::talk_announce({0,offer.generation,offer.level,offer.npc,offer.dialogue,55},"Found him","Guide",7,{TaskChange::completed,"Guide"});
        return true;
    };
    CHECK(notify());tick();
    native::talk_barrier(true,true); // passive checkpoint preserves the still-valid world UI
    CHECK(native::talk_task_cards().size()==1&&native::talk_spoken().size()==1);
    native::talk_barrier(false);
    CHECK(notify());tick(); // bridge-buffered, not drawn
    CHECK(notify()); // endpoint-buffered, not even pulled into bridge
    native::talk_local("Recovery prompt");
    native::ordinary_load_begin();
    CHECK(!native::journal()&&!native::ground_generation());
    CHECK(native::talk_task_cards().empty()); // future quest-completed HUD gone on rollback
    CHECK(native::talk_spoken().empty());
    auto notices=native::talk_notices();CHECK(notices.size()==1&&notices.front()=="Recovery prompt");
    tick();CHECK(native::talk_task_cards().empty()&&native::talk_spoken().empty());
    native::ordinary_load_begin();native::talk_barrier(false); // duplicate storage hook/normal frame must not reopen
    native::ordinary_load_actor(true); // old actor available, stock load not completed yet
    CHECK(!native::ground_generation()&&!native::observe_journal(future));
    // Stock loading holds the host thread; the pre-I/O gate already left its socket.
    const auto sealed=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(peer.journal()&&std::chrono::steady_clock::now()<sealed){
        const auto batch=peer.poll();
        if(!peer.ground_generation())for(const auto& msg:batch)CHECK(msg.kind!=Kind::dialogue_event);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(!peer.journal());
    native::ordinary_load_verified();native::ordinary_load_actor(false);native::talk_barrier(false);
    CHECK(!native::ground_generation());
    native::ordinary_load_actor(true);native::talk_barrier(false);
    row.phase=QuestPhase::active;row.description="Find him";past.rows={row};
    CHECK(native::ground_generation()==3&&!native::journal()&&native::observe_journal(past));
    CHECK(wait([&]{auto b=peer.campaign_quest_baseline(profile,3);return b&&b->rows==past.rows;}));
    peer.close();native::stop();
    CHECK(peer.listen(port,profile)&&peer.ready()&&select(menu_session::Role::client));
    CHECK(wait([&]{return native::shared_campaign()&&!native::is_host();}));
    native::ordinary_load_begin();CHECK(!native::session_ready());
    native::stop();CHECK(menu_session::status()==menu_session::Link::local_load);native::ordinary_load_verified();native::ordinary_load_actor(true);
    for(unsigned i=0;i<30;++i){tick();peer.poll();}
    CHECK(!native::session_ready()&&peer.sync_members().empty()); // no fabricated host epoch, no automatic retry
    CHECK(select(menu_session::Role::client)&&wait([&]{return native::shared_campaign();}));
    CHECK(menu_session::status()==menu_session::Link::connected);
    native::stop();peer.close();
    auto freeplay=profile;freeplay.manifest="cop-local-test";
    CHECK(peer.listen(port,freeplay)&&peer.ready());
    cfg.shared_campaign=false;menu_session::select(cfg);
    CHECK(wait([&]{return native::session_ready()&&!native::shared_campaign();}));
    native::ordinary_load_begin();native::ordinary_load_verified();native::ordinary_load_actor(true);
    CHECK(native::session_ready()&&!native::ordinary_host_pending()); // no change to solo / Free Play
    native::stop();std::cout<<"ordinary host load fenced until verified save + ready actor; guest explicitly rejoins\n";
}

#include "bridge.hpp"
#include "menu_session.hpp"
#include "peer_identity_transport.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("local relay line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct Peer {
    Endpoint ep;Replicas replicas;std::uint32_t sequence{};
    int position{};bool saw_action{},saw_speech{},refused{};
    explicit Peer(int p):position(p){}
    void pump(){
        const auto now=duration<double>(steady_clock::now().time_since_epoch()).count();
        for(const auto& m:ep.poll()){
            CHECK(m.id!=1); // no phantom host lifecycle, pose or identity
            if(m.kind==Kind::welcome){CHECK(ep.id()>1&&ep.ready());}
            if(m.kind==Kind::action)saw_action=true;
            if(m.kind==Kind::dialogue_observation)saw_speech=true;
            if(m.kind==Kind::dialogue_invite_reply)refused=m.invite_reply.result==DialogueResult::unavailable;
            if(m.id!=ep.id())replicas.apply(m,now);
        }
        if(ep.is_ready()){
            CHECK(!ep.identities().count(1));
            Pose p;p.sequence=sequence+1;p.position={position*100,0,0};p.look={0,0,1000};
            if(ep.publish(p))++sequence;
            (void)ep.set_identity({"Peer"+std::to_string(position),71});
        }
    }
};
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:relay_test","cop-local-test",wire_version};
    const Profile campaign{Game::call_of_pripyat,profile.adapter,party_profile::manifest({{1,2},{3,4}},"test"),wire_version};
    Endpoint relay;
    CHECK(!relay.listen_freeplay_relay(47820,campaign)&&!relay.active());
    std::uint16_t port=47820;while(port<47890&&!relay.listen_freeplay_relay(port,profile))++port;
    CHECK(port<47890&&relay.relay_listening()&&relay.relay_peer_count()==0&&!relay.id()&&!relay.is_ready()&&!relay.ready());
    CHECK(!relay.listen(port,profile)&&!relay.ground_generation()&&relay.sync_members().empty());
    CHECK(!relay.enable_control_host(7)&&!relay.enable_native_guest_actor_host()&&!relay.enable_native_guest_dialogue_host());
    CHECK(!relay.register_world_object(77,ObjectKind::door,{0,0,0})&&!relay.register_item({77,20,{OwnerKind::ground,0},1},{0,0,0}));
    CHECK(!relay.observe_world_object(77,true,false)&&!relay.observe_journal({})&&!relay.journal());
    // Exact profile admission; the campaign wire is not a compatible relay
    // world even when its level name matches.
    Endpoint wrong;CHECK(wrong.connect(port,campaign));
    bool rejected=false;
    auto deadline=steady_clock::now()+seconds(5);
    while(!rejected&&steady_clock::now()<deadline){relay.poll();for(const auto& m:wrong.poll())if(m.kind==Kind::reject)rejected=true;
        std::this_thread::sleep_for(milliseconds(2));}
    CHECK(rejected&&!wrong.active()&&relay.relay_peer_count()==0);
    std::vector<std::unique_ptr<Peer>> peers;
    auto add=[&](int position){auto p=std::make_unique<Peer>(position);CHECK(p->ep.connect(port,profile));peers.push_back(std::move(p));};
    // This is the actual production native Free Play bridge with the same
    // menu/config/hello/ready/presentation path as a loaded CoP client, but
    // a local synthetic actor fixture instead of retail graphics/gameplay.
    menu_session::Settings cfg;
    CHECK(menu_session::parse(menu_session::Role::client,"127.0.0.1",std::to_string(port).c_str(),cfg)==menu_session::Input::ok);
    CHECK(!cfg.shared_campaign);menu_session::select(cfg);
    const float pos[]{1,0,0},look[]{0,0,1};
    add(2);
    auto pump=[&]{
        for(const auto& m:relay.poll())CHECK(m.id!=1); // server emits only actual admitted peer events
        native::tick([](const char*){},"relay_test",pos,look,0,1,Motion::idle,Direction::forward,false,"actors\\stalker",{},1.f);
        if(native::session_ready())native::publish_identity({"Native",71});
        for(auto& peer:peers)peer->pump();
        CHECK(relay.active()&&relay.relay_listening()&&!relay.is_ready()&&!relay.id()&&!native::shared_campaign());
    };
    auto wait=[&](const char* reason,auto predicate){const auto until=steady_clock::now()+seconds(5);
        do{pump();if(predicate())return;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<until);
        throw std::runtime_error(reason);};
    auto native_sees=[&](std::uint64_t id){const auto visible=native::visible();return std::any_of(visible.begin(),visible.end(),[&](const auto& v){return v.id==id;});};
    wait("actual native bridge and ordinary peer",[&]{
        return native::session_ready()&&relay.relay_peer_count()==2&&peers.front()->ep.is_ready()&&native_sees(peers.front()->ep.id());});
    const auto first=peers.front()->ep.id();
    wait("identity and fresh second client",[&]{const auto identities=native::peer_identities();return identities.size()==2&&!identities.count(1)&&identities.count(first)&&identities.at(first).nickname=="Peer2";});
    CHECK(!native::is_host());
    // Non-authoritative native requests remain unavailable and cannot
    // mutate a world or create a synthetic host NPC/item/quest authority.
    CHECK(peers.front()->ep.interact({1,77,1,ObjectAction::open}));
    CHECK(peers.front()->ep.transfer_item({1,77,1,{OwnerKind::player,first}}));
    CHECK(peers.front()->ep.invite_dialogue(campaign_level_id(profile.adapter),77));
    wait("typed unavailable reply",[&]{return peers.front()->refused;});
    CHECK(!relay.world_object(77)&&!relay.item_state(77)&&!relay.dialogue_offer().npc&&relay.agent_snapshots().empty()&&relay.quest_snapshots().empty());
    CHECK(!peers.front()->ep.world_object(77)&&!peers.front()->ep.item_state(77));
    add(3);
    wait("late join sees current real peers",[&]{return relay.relay_peer_count()==3&&peers.back()->ep.identities().size()==3&&native_sees(peers.back()->ep.id());});
    CHECK(peers.front()->ep.publish_action({1,Motion::jump})&&peers.front()->ep.report_dialogue("Guide","Hello"));
    wait("actual discrete event and display-only speech relayed",[&]{return peers.back()->saw_action&&peers.back()->saw_speech;});
    for(int position=4;position<=8;++position)add(position);
    wait("eight actual clients, no reserved ID1",[&]{
        if(relay.relay_peer_count()!=8||native::peer_identities().size()!=8)return false;
        return std::all_of(peers.begin(),peers.end(),[](const auto& p){return p->ep.is_ready()&&p->ep.identities().size()==8&&!p->ep.identities().count(1);});});
    Endpoint extra;CHECK(extra.connect(port,profile));
    deadline=steady_clock::now()+milliseconds(350);
    while(steady_clock::now()<deadline){pump();for(const auto& m:extra.poll())CHECK(m.kind!=Kind::welcome);std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!extra.is_ready()&&!extra.id()&&relay.relay_peer_count()==8);extra.close();
    peers.front()->ep.close();peers.erase(peers.begin());
    wait("exact leave removes old roster and replica",[&]{return relay.relay_peer_count()==7&&!native::peer_identities().count(first)&&!native_sees(first);});
    add(9);
    wait("fresh client has new identity after freed capacity",[&]{return relay.relay_peer_count()==8&&peers.back()->ep.is_ready()&&native_sees(peers.back()->ep.id());});
    CHECK(peers.back()->ep.id()!=first&&peers.back()->ep.id()>1&&!native::peer_identities().count(first));
    native::stop();for(auto& p:peers)p->ep.close();relay.close();
    // Explicit mode switch cannot preserve a relay flag or suppress a real
    // listen host's historical ID1 membership on a subsequent session.
    CHECK(relay.listen(port,profile)&&relay.ready()&&relay.id()==1&&!relay.relay_listening());
    relay.close();std::cout<<"LOCAL_FREEPLAY_RELAY_OK native bridge client, eight real ready peers, no phantom host, refusal and exact rejoin\n";return 0;
}catch(const std::exception& e){native::stop();std::cerr<<e.what()<<'\n';return 1;}

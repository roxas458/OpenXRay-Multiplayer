#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <cstdlib>
using namespace oxrmp;
int main() {
    Profile p{Game::call_of_pripyat,"openxray16","test",1};
    Endpoint server,a,b,bad;
    const char* address=std::getenv("OXRMP_TEST_ADDRESS");
    if(!address) address="127.0.0.1";
    std::uint16_t port=29860;
    while(port<29900 && !server.listen(port,p,address)) ++port;
    if(!server.active() || !a.connect(port,p,address) || !b.connect(port,p,address)) return 1;
    auto until=[&](auto condition,auto event) {
        const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while(std::chrono::steady_clock::now()<end) {
            for(auto& m:server.poll()) event(0,m);
            for(auto& m:a.poll()) event(1,m);
            for(auto& m:b.poll()) event(2,m);
            for(auto& m:bad.poll()) event(3,m);
            if(condition()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        } return false;
    };
    auto ignore=[](int,const Message&){};
    if(!until([&]{return a.id() && b.id();},ignore) || a.id()==b.id()) return 2;
    const auto aid=a.id();
    if(!a.ready() || !b.ready()) return 3;
    bool seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::ready && m.id==aid) seen=true;})) return 4;
    Pose pose{1,{100,-200,300},{0,0,1000},1,4500,Motion::run,Direction::right};
    pose.appearance=987654321ull; pose.equipment={123,0,456}; pose.health=700;
    if(!a.publish(pose)) return 8;
    seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::pose && m.id==aid && m.pose.position==pose.position && m.pose.body_yaw==pose.body_yaw && m.pose.motion==pose.motion && m.pose.direction==pose.direction && m.pose.appearance==pose.appearance && m.pose.equipment==pose.equipment && m.pose.health==pose.health) seen=true;})) return 9;
    if(!a.publish_action({1,Motion::jump}) || a.publish_action({1,Motion::jump})) return 18;
    seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::action && m.id==aid && m.action.sequence==1 && m.action.motion==Motion::jump) seen=true;})) return 19;
    if(!server.ready() || !server.publish(pose)) return 10;
    // After publish, the first packet must not require another host poll/frame.
    seen=false;
    const auto pose_deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(500);
    while(std::chrono::steady_clock::now()<pose_deadline && !seen) {
        for(const auto& m:b.poll()) if(m.kind==Kind::pose && m.id==server.id()) seen=true;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    if(!seen) return 11;
    auto q=p; q.manifest="wrong";
    if(!bad.connect(port,q,address)) return 5;
    bool rejected=false;
    if(!until([&]{return rejected;},[&](int side,const Message& m){if(side==3 && m.kind==Kind::reject) rejected=true;})) return 6;
    a.close(); seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::left && m.id==aid) seen=true;})) return 7;
    // A reconnect must get a fresh server ID and permit sequence 1 again.
    if(!a.connect(port,p,address)) return 12;
    if(!until([&]{return a.id()!=0;},ignore) || a.id()==aid || a.id()==b.id()) return 13;
    const auto renewed=a.id();
    if(!a.ready()) return 14;
    seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::ready && m.id==renewed) seen=true;})) return 15;
    if(!a.publish(pose)) return 16;
    seen=false;
    if(!until([&]{return seen;},[&](int side,const Message& m){if(side==2 && m.kind==Kind::pose && m.id==renewed && m.pose.sequence==1) seen=true;})) return 17;
    if(!server.register_world_object(42,ObjectKind::door,pose.position)) return 20;
    if(!until([&]{return a.world_object(42).has_value() && b.world_object(42).has_value();},ignore)) return 21;
    if(!a.interact({1,42,1,ObjectAction::open}) || a.interact({1,42,1,ObjectAction::open})) return 22;
    if(!until([&]{auto state=b.world_object(42); return state && state->open && state->revision==2;},ignore)) return 23;
    auto state=server.world_object(42); if(!state || !state->open || state->revision!=2) return 24;
    if(!server.register_world_object(43,ObjectKind::container,pose.position,true,false,false)
        || !server.observe_contents(43,{{10,2},{20,1}})
        || !server.register_item({77,20,{OwnerKind::ground,0},1},pose.position)) return 27;
    if(!until([&]{return a.item_state(77).has_value() && b.container_contents(43).has_value();},ignore)) return 28;
    if(!a.transfer_item({1,77,1,{OwnerKind::player,renewed}}) || a.transfer_item({1,77,1,{OwnerKind::player,renewed}})) return 29;
    if(!until([&]{auto item=b.item_state(77); return item && item->owner.id==renewed && item->revision==2;},ignore)) return 30;
    if(!server.observe_contents(43,{})) return 31;
    if(!until([&]{auto s=b.container_contents(43); return s && s->revision==2 && s->sections.empty();},ignore)) return 32;
    NativeItem native{1,123,20,1,NativeLocation::host_inventory,900};
    if(!server.observe_native_item(native) || server.observe_native_item(native) || a.observe_native_item(native)) return 34;
    if(!until([&]{return a.native_item(1).has_value() && b.native_item(1).has_value();},ignore)) return 35;
    native.revision=2; native.location=NativeLocation::ground; native.condition=800; native.position={100,-200,300};
    if(!server.observe_native_item(native)) return 36;
    if(!until([&]{auto s=b.native_item(1);return s && s->revision==2 && s->location==NativeLocation::ground;},ignore)) return 37;
    // Refresh poses before checking late join and ownership recovery.
    std::this_thread::sleep_for(std::chrono::milliseconds(80));
    pose.sequence=2; if(!a.publish(pose) || !server.publish(pose)) return 39;
    if(!until([&]{return true;},ignore)) return 40;
    Endpoint late;
    if(!late.connect(port,p,address)) return 25;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    bool late_pose=false;
    while(std::chrono::steady_clock::now()<deadline && (!late.world_object(42) || !late.item_state(77) || !late.container_contents(43) || !late.native_item(1) || !late_pose)) {
        server.poll(); a.poll(); b.poll();
        for(const auto& m:late.poll()) if(m.kind==Kind::pose && m.id==1 && m.pose.sequence==2) late_pose=true;
        if(late.id()) late.ready();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    auto late_state=late.world_object(42);
    if(!late_state || !late_state->open || late_state->revision!=2) return 26;
    auto late_item=late.item_state(77); auto late_contents=late.container_contents(43);
    if(!late_item || late_item->revision!=2 || late_item->owner.id!=renewed || !late_contents || late_contents->revision!=2) return 33;
    auto native_late=late.native_item(1);
    if(!native_late || native_late->revision!=2 || native_late->condition!=800 || native_late->position!=native.position) return 38;
    if(!late_pose) return 41;
    // Two normal, well-spaced updates can reach the game in one host frame
    // (level streaming, a breakpoint or an unfocused host). With no more
    // updates the final position must still reach host and observer.
    std::this_thread::sleep_for(std::chrono::milliseconds(80));
    ++pose.sequence; pose.position[0]+=100;
    if(!a.publish(pose)) return 43;
    std::this_thread::sleep_for(std::chrono::milliseconds(80));
    ++pose.sequence; pose.position[0]+=100;
    if(!a.publish(pose)) return 44;
    bool latest_host=false, latest_observer=false;
    if(!until([&]{return latest_host && latest_observer;},[&](int side,const Message& m){
        if(m.kind==Kind::pose && m.id==renewed && m.pose.sequence==pose.sequence && m.pose.position==pose.position) {
            if(side==0) latest_host=true;
            if(side==2) latest_observer=true;
        }
    })) { std::cerr<<"Final pose lost after host frame gap: host="<<latest_host<<" observer="<<latest_observer<<'\n'; return 45; }
    a.close();
    if(!until([&]{auto item=b.item_state(77); return item && item->owner.kind==OwnerKind::ground && item->revision==3;},ignore)) return 42;
    return 0;
}

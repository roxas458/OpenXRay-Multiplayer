#include "menu_session.hpp"
#include "menu_text.hpp"
#include "bridge.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>
using namespace oxrmp;
using namespace oxrmp::menu_session;
int main() {
    // CTest supplies deliberately wrong CLI defaults: the UI's settings must
    // supersede them when chosen; untouched launcher must keep its settings.
    if(std::strcmp(launch_value("OXRMP_MANIFEST"),"launch-profile") || effective().role!=Role::client) return 1;
    if(static_cast<unsigned char>(menu_text::title(true)[0])!=0xca || std::strcmp(menu_text::title(false),"Cooperative")) return 2;
    // A cold picker that is backed out must restore inherited CLI settings,
    // not turn a later unrelated stock game into a shared host.
    Settings staged;staged.role=Role::host;staged.shared_campaign=true;
    select_cold_host(staged);native_continue_entry(true);cancel_cold_host_selection();
    if(effective().role!=Role::client||take_native_continue_entry()||
       std::strcmp(launch_value("OXRMP_MANIFEST"),"launch-profile"))return 26;
    Settings cfg;
    for(const char* ip:{"1.1.1.1","0.0.0.0","localhost","127.00.0.1","127.1","127.0.0.1x","::1"})
        if(parse(Role::host,ip,"29860",cfg)!=Input::bad_address || cfg.role!=Role::solo) return 3;
    for(const char* port:{"","0","00080","65536","29860xyz","-1","12 3"})
        if(parse(Role::client,"127.0.0.1",port,cfg)!=Input::bad_port || cfg.role!=Role::solo) return 4;
    for(const char* port:{"1","9","29860","65535"})
        if(parse(Role::host,"192.168.1.5",port,cfg)!=Input::ok) return 5;
    Profile p{Game::call_of_pripyat,"openxray16:menu-test","cop-local-test",wire_version};
    Endpoint peer;
    std::uint16_t port=31000;
    while(port<31100 && !peer.listen(port,p)) ++port;
    if(port==31100) return 6;
    auto role=[&](Role r) {
        Settings n;
        if(parse(r,"127.0.0.1",std::to_string(port).c_str(),n)!=Input::ok) return false;
        select(n);
        return !native::session_ready() && status()==Link::waiting && effective().role==r;
    };
    float pos[3]{},look[3]{0,0,1};
    auto frame=[&](bool ready=true) {
        native::tick([](const char* s){std::cout<<s<<'\n';},"menu-test",ready?pos:nullptr,ready?look:nullptr,
                     0,1,Motion::idle,Direction::forward,false,"actors\\stalker",Equipment{},1);
    };
    auto until=[&](auto check) {
        auto until=std::chrono::steady_clock::now()+std::chrono::seconds(4);
        do { frame(); peer.poll(); if(peer.id()&&!peer.is_ready()) peer.ready(); if(check())return true;
             std::this_thread::sleep_for(std::chrono::milliseconds(2)); } while(std::chrono::steady_clock::now()<until);
        return false;
    };
    if(!role(Role::client)) return 7;
    frame(false); if(status()!=Link::waiting || native::session_ready()) return 8;
    if(!until([&]{return native::session_ready();}) || status()!=Link::connected || native::is_host())return 9;
    // Invalid text never tears down a healthy transport; Back never calls select.
    if(parse(Role::host,"8.8.8.8","123",cfg)!=Input::bad_address || !native::session_ready()) return 10;
    if(!role(Role::solo))return 11;
    frame(); if(native::session_ready() || launch_value("OXRMP_MODE")!=nullptr) return 12;
    // Remove old server; deliberately incompatible host refuses the bridge, no infinite retries.
    peer.close(); auto wrong=p;wrong.manifest="different";
    if(!peer.listen(port,wrong) || !role(Role::client) || !until([&]{return status()==Link::rejected;}))return 13;
    if(native::session_ready())return 14;
    if(!role(Role::host))return 15;
    frame(); if(status()!=Link::retrying || native::session_ready())return 16; // UDP port held by peer
    peer.close();
    if(!role(Role::host))return 17;
    frame(); if(!native::is_host()||status()!=Link::listening)return 18;
    if(!peer.connect(port,p)||!until([&]{return peer.id()&&peer.is_ready();}))return 19;
    if(!role(Role::solo))return 20;
    peer.close(); if(!peer.listen(port,p)) return 21; // old port released
    // Explicit native Create intent is single-use, cannot be inherited by
    // solo/client or a different menu choice.
    native_create_entry(true);if(take_native_create_entry())return 22;
    Settings native_host;native_host.role=Role::host;native_host.shared_campaign=true;select(native_host);
    if(native_menu_host_requested()){
        select(Settings{});
        select_cold_host(native_host);native_create_entry(true);cancel_cold_host_selection();
        if(effective().role!=Role::solo||take_native_create_entry())return 27;
        select_cold_host(native_host);native_create_entry(true);
        if(take_native_continue_entry()||!take_native_create_entry())return 28;
        cancel_cold_host_selection();
        if(!native_menu_host_requested())return 29;
        native_create_entry(true);if(!take_native_create_entry()||take_native_create_entry())return 23;
        native_create_entry(true);native_create_entry(false);if(take_native_create_entry())return 24;
        native_create_entry(true);select(native_host);if(take_native_create_entry())return 25;
    }
    std::cout<<"MENU_SESSION_OK"<<std::endl;
}

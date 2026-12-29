#include "menu_session.hpp"
#include "menu_preferences.hpp"
#include "menu_text.hpp"
#include "dropin_menu_text.hpp"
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
    // Verify actual CP1251 byte glyphs, not just first Russian letter.
    // ASCII UCNs keep this fixture independent of the test compiler ACP.
    constexpr auto letters=menu_text::russian(u"\u0401\u0451\u0410\u042f\u0430\u044f");
    static_assert(static_cast<unsigned char>(letters[0])==0xa8&&static_cast<unsigned char>(letters[1])==0xb8&&
        static_cast<unsigned char>(letters[2])==0xc0&&static_cast<unsigned char>(letters[3])==0xdf&&
        static_cast<unsigned char>(letters[4])==0xe0&&static_cast<unsigned char>(letters[5])==0xff&&letters[6]==0);
    constexpr auto punctuation=menu_text::russian(u"\u0410\u00ab\u00bb\u2013\u2014\u2026\u2116?");
    static_assert(static_cast<unsigned char>(punctuation[1])==0xab&&static_cast<unsigned char>(punctuation[2])==0xbb&&
        static_cast<unsigned char>(punctuation[3])==0x96&&static_cast<unsigned char>(punctuation[4])==0x97&&
        static_cast<unsigned char>(punctuation[5])==0x85&&static_cast<unsigned char>(punctuation[6])==0xb9&&punctuation[7]=='?');
    if(std::strcmp(dropin_menu::probe_label(true),"\xcf\xf0\xee\xe2\xe5\xf0\xe8\xf2\xfc \xf5\xee\xf1\xf2 [F2]")||
       std::strcmp(dropin_menu::probe_label(false),"Check host [F2]")||
       std::strcmp(dropin_menu::message(dropin_menu::Result::offline,true),
           "\xd5\xee\xf1\xf2 \xed\xe5\xe4\xee\xf1\xf2\xf3\xef\xe5\xed. \xcf\xf0\xee\xe2\xe5\xf0\xfc \xef\xee\xf0\xf2 \xe8 \xe2\xe5\xf0\xf1\xe8\xfe \xf1\xe1\xee\xf0\xea\xe8."))return 38;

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
    {
        namespace mp=oxrmp::menu_preferences;
        namespace fs=std::filesystem;
        // Exact draft parse only: a saved VPN address cannot manufacture a
        // live role, authorize an interface or start an engine connection.
        const auto draft=mp::decode("OXRMP-MENU-1\n1\n26.12.34.56\n29860\n");
        if(!draft||draft->role!=Role::solo||!draft->shared_campaign||
           std::strcmp(draft->address,"26.12.34.56")||draft->port!=29860)return 30;
        for(std::string bad:{"OXRMP-MENU-1\n1\n26.12.34.56\n29860\nextra",
            "OXRMP-MENU-1\n0\n26.12.34.56\n29860\n",
            "OXRMP-MENU-1\n1\n8.8.8.8\n29860\n",
            "OXRMP-MENU-1\n1\n192.168.01.4\n65535\n",
            "OXRMP-MENU-1\n1\n127.0.0.1\n00080\n",
            "OXRMP-MENU-1\n1\n127.0.0.1\n65536\n"})
            if(mp::decode(bad))return 31;
        const auto dir=fs::temp_directory_path()/("oxrmp-menu-pref-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if(!fs::create_directory(dir))return 32;
        struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
        const auto file=dir/"prefs.txt";
        if(mp::read(file)||!mp::save(file,*draft))return 33;
        auto reread=mp::read(file);if(!reread||reread->role!=Role::solo||reread->port!=draft->port)return 34;
        auto change=*draft;change.port=32001;
        if(!mp::save(file,change)||(reread=mp::read(file),!reread||reread->port!=32001))return 35;
        change.port=0;
        if(mp::save(file,change)||(reread=mp::read(file),!reread||reread->port!=32001))return 36;
        {std::ofstream corrupt(file,std::ios::binary|std::ios::app);corrupt<<"unexpected";}
        if(mp::read(file)||effective().role!=Role::client||
           std::strcmp(launch_value("OXRMP_MANIFEST"),"launch-profile"))return 37;
    }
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

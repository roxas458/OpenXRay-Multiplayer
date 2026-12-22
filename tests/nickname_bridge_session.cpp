#include "peer_identity_transport.hpp"
#include "bridge.hpp"
#include "menu_session.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;
int main(){
    Endpoint host;const Profile p{Game::call_of_pripyat,"openxray16:name_session","cop-local-test",wire_version};
    std::uint16_t port=32300;while(port<32400&&!host.listen(port,p))++port;
    if(port==32400||!host.ready())return 1;
    menu_session::Settings cfg;if(menu_session::parse(menu_session::Role::client,"127.0.0.1",std::to_string(port).c_str(),cfg)!=menu_session::Input::ok)return 2;
    menu_session::select(cfg);
    const float pos[]{0,0,0},dir[]{0,0,1};
    auto spin=[&](auto when,const PartyIdentity& desired){
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(6);
        do{host.poll();native::tick([](const char*){},"name_session",pos,dir,0,1,Motion::idle,Direction::forward,false,"actors\\stalker",{},1);
           native::publish_identity(desired);if(when())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        while(std::chrono::steady_clock::now()<deadline);return false;
    };
    const PartyIdentity a{"North",71},b{"\xd0\x9b\xd0\xb8\xd1\x81",71};
    if(!spin([&]{return host.identities()[2]==a&&native::peer_name(2)==a.nickname;},a))return 3;
    if(native::session_latency().find(" / ")==std::string::npos)return 8;
    const auto epoch=native::connection_epoch();
    if(!spin([&]{return host.identities()[2]==b&&native::peer_name(2)==b.nickname;},b)||native::connection_epoch()!=epoch)return 4;
    if(!host.set_identity(b)||!spin([&]{return native::peer_name(1)==b.nickname+" (P1)"&&native::peer_name(2)==b.nickname+" (P2)";},b))return 5;
    PartyIdentity empty{"",71};if(!spin([&]{return native::peer_name(2)=="P2"&&native::peer_name(1)==b.nickname;},empty))return 6;
    native::stop();if(!native::peer_identities().empty()||!native::session_latency().empty()||native::peer_name(1)!="P1")return 7;
    std::cout<<"LIVE_NICK_RENAME_SAME_SESSION_OK\n";
}

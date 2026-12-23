// Exercise the actual in-game menu settings -> native bridge -> ENet admission.
#include "menu_session.hpp"
#include "bridge.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;
int main(){
 using namespace menu_session;
 Endpoint host;const party_profile::World world{{19,23},{29,31}};
 const Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"cop-local-test"),wire_version};
 std::uint16_t port=32640;while(port<32700&&!host.listen(port,p))++port;
 if(port==32700)return 1;
 if(!host.ready())return 2;
 auto select_guest=[&](bool campaign){Settings s;if(parse(Role::client,"127.0.0.1",std::to_string(port).c_str(),s)!=Input::ok)return false;
   s.shared_campaign=campaign;select(s);return true;};
 auto pump=[&](const party_profile::World& w){float pos[3]{},look[]={0.f,0.f,1.f};native::tick([](const char*){},"zaton",pos,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},w);host.poll();};
 auto until=[&](const party_profile::World& w,auto pred){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(4);do{pump(w);if(pred())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}while(std::chrono::steady_clock::now()<end);return false;};
 auto rejected=[&]{return status()==Link::rejected&&!native::shared_campaign()&&!native::session_ready();};
 if(!select_guest(false)||!until(world,rejected))return 3;
 auto wrong=world;wrong.graph[1]++;if(!select_guest(true)||!until(wrong,rejected))return 4;
 wrong=world;wrong.spawn[1]++;if(!select_guest(true)||!until(wrong,rejected))return 5;
 if(!select_guest(true))return 6;
 pump({});if(status()!=Link::waiting||native::shared_campaign())return 7;
 if(!until(world,[&]{return native::shared_campaign()&&native::campaign_manifest()==p.manifest;}))return 8;
 // A same-level change must not reuse the previous session/authority.
 pump(wrong);if(native::session_ready()||!until(wrong,rejected))return 9;
 select(Settings{});host.close();std::cout<<"ENet: free/campaign, both GUID mismatches and same-level swap rejected\n";
}

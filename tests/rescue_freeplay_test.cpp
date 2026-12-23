#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x)){std::cerr<<"Free Play boundary "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 const Profile free{Game::call_of_pripyat,"openxray16:zaton","coop-play",wire_version};
 auto shared=free;shared.manifest=party_profile::manifest({{1,2},{3,4}},"coop-play");
 Endpoint host,guest;std::uint16_t port=30311;
 for(;port<30350&&!host.listen(port,free);++port){}
 CHECK(host.active()&&host.ready()&&guest.connect(port,free));auto until=Clock::now()+std::chrono::seconds(4);
 while(host.sync_members().empty() && Clock::now()<until){
  host.poll();for(const auto& m:guest.poll())if(m.kind==Kind::welcome)CHECK(guest.ready());
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 CHECK(guest.is_ready()&&host.sync_members()==std::vector<std::uint64_t>{guest.id()});
 RescueFrame f{123,campaign_level_id(free.adapter),456,1,0,0,RescueVerb::seal};
 CHECK(!encode(Message{Kind::hello,0,free}).empty()&&rescue_valid(true,f));
 CHECK(!host.rescue_send(guest.id(),f));
 f.verb=RescueVerb::sealed;f.fingerprint=12345;CHECK(rescue_valid(false,f)&&!guest.rescue_send(1,f));
 // A valid shared profile cannot join Free Play, or vice versa, even on the
 // same map. Refusal must not evict already-admitted Free Play peers.
 Endpoint wrong;CHECK(wrong.connect(port,shared));bool refused=false;
 until=Clock::now()+std::chrono::seconds(4);
 auto clean=[](const auto& events){for(const auto& m:events)if(m.kind==Kind::rescue_command||m.kind==Kind::rescue_reply)return false;return true;};
 while(!refused&&Clock::now()<until){
  CHECK(clean(host.poll())&&clean(guest.poll()));for(const auto& m:wrong.poll()){
    CHECK(m.kind!=Kind::welcome&&m.kind!=Kind::ready);
    if(m.kind==Kind::reject)refused=true;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 CHECK(refused&&!wrong.active()&&host.is_ready()&&guest.is_ready());
 Endpoint party,wrong_free;++port;for(;port<30390&&!party.listen(port,shared);++port){}
 CHECK(party.active()&&party.ready()&&wrong_free.connect(port,free));refused=false;
 until=Clock::now()+std::chrono::seconds(4);
 while(!refused&&Clock::now()<until){
  CHECK(clean(host.poll())&&clean(guest.poll())&&clean(party.poll()));for(const auto& m:wrong_free.poll()){
    CHECK(m.kind!=Kind::welcome&&m.kind!=Kind::ready);
    if(m.kind==Kind::reject)refused=true;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 CHECK(refused&&!wrong_free.active()&&party.sync_members().empty()&&host.sync_members().size()==1);
 std::cout<<"Free Play: both rescue directions disabled; crossed admissions explicitly refused both ways\n";
}

#include "oxrmp/checkpoint_state.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;
int main() {
 Endpoint host,one,two; Profile profile{Game::call_of_pripyat,"openxray16:zaton","coop",wire_version};
 std::uint16_t port=31700;while(port<31800&&!host.listen(port,profile))++port;
 if(port==31800||!host.ready()||!one.connect(port,profile)||!two.connect(port,profile))return 1;
 checkpoint::Host op;checkpoint::Guest guest[2];
 int saves[2]{},departs[2]{};
 auto spin=[&](auto condition){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
  while(std::chrono::steady_clock::now()<until){
   for(auto& m:host.poll())if(m.kind==Kind::sync_reply)op.receive(m.id,m.sync);
   for(int i=0;i<2;++i){auto& ep=i?two:one;for(auto& m:ep.poll()){
    if(m.kind!=Kind::sync_command)continue;
    auto& s=guest[i];using A=checkpoint::Guest::Action;
    switch(s.receive(m.sync)){
     case A::save:saves[i]++;s.acknowledge(SyncVerb::saved);ep.sync_send(1,s.last);break;
     case A::prepare:s.acknowledge(SyncVerb::ready);ep.sync_send(1,s.last);break;
     case A::commit:departs[i]++;s.acknowledge(SyncVerb::departing);ep.sync_send(1,s.last);break;
     default:break;
    }
   }if(ep.id()&&!ep.is_ready())ep.ready();}
   if(condition())return true;
   std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }return false;
 };
 if(!spin([&]{return host.sync_members().size()==2;}))return 2;
 const auto level=campaign_level_id(profile.adapter);
 SyncFrame f{42,1,level,0,0,SyncVerb::save};
 if(one.sync_send(1,f)||!op.begin(f,host.sync_members()))return 3;
 for(auto id:host.sync_members())if(!host.sync_send(id,f)||!host.sync_send(id,f))return 4;
 if(!spin([&]{return op.count(SyncVerb::saved)==2;})||saves[0]!=1||saves[1]!=1)return 5;
 op={};f={42,2,level,campaign_level_id("openxray16:jupiter"),7654,SyncVerb::prepare};
 if(!op.begin(f,host.sync_members())||op.commit())return 6;
 for(auto id:host.sync_members())if(!host.sync_send(id,f))return 7;
 if(!spin([&]{return op.count(SyncVerb::ready)==2;})||!op.commit())return 8;
 for(auto id:host.sync_members())if(!host.sync_send(id,op.frame))return 9;
 if(!spin([&]{return op.count(SyncVerb::departing)==2;})||departs[0]!=1||departs[1]!=1)return 10;
 two.close();if(!spin([&]{return host.sync_members().size()==1;}))return 11;
 std::cout<<"CHECKPOINT_ENET_HOST_TWO_CLIENTS_OK\n";
}

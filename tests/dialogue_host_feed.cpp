#include "bridge.hpp"
#include "dialogue_transport.hpp"
#include "peer_identity_transport.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
int main(int argc,char** argv){
 if(argc!=3)return 1;
 const std::string role=argv[1],name=role=="host"?"Hare":role=="guest1"?"Fox":"Raven";
 const bool host=role=="host",first=role=="guest1";fs::path d=argv[2];
 auto mark=[&](std::string key){std::ofstream f(d/key); f<<"ok";};
 auto seen=[&](std::string key){return fs::exists(d/key);};
 auto all=[&](std::string phase){return seen("host."+phase)&&seen("guest1."+phase)&&seen("guest2."+phase);};
 auto log=[](const char*){};
 const float pos[]={0.f,0.f,0.f},look[]={0.f,0.f,1.f};
 bool sent=false,offered=false,asked=false,denied=false,refused=false,host_spoke=false,dead_checked=false;
 int guestSeen=0,hostSeen=0,sharedSeen=0;
 const std::string phrase="Where is the ship? 100%";dialogue_feed::Recent visible;
 const auto finish=std::chrono::steady_clock::now()+std::chrono::seconds(15);
 while(std::chrono::steady_clock::now()<finish){
  // The host may disconnect after the shared completion barrier; this final check
  // must not require a ready endpoint on the very next guest frame.
   if(all("done")){native::stop();if(!native::talk_spoken().empty())return 15;
    std::cout<<"BRIDGE_RUNTIME_OK "<<role<<": local guest cards="<<guestSeen<<" local host="<<hostSeen<<" confirmed guest choice="<<sharedSeen<<"\n";return 0;}
  const bool died=first&&seen("deny-done");
  native::tick(log,"zaton",pos,look,0,1,Motion::idle,Direction::forward,false,"actors\\stalker",{},died?0.f:1.f);
  if(native::session_ready()){
   native::publish_identity({name,0});
   auto identity=native::peer_identities();bool players=false,fox=false,raven=false,hare=false;
   for(const auto& [id,peer]:identity){(void)id;fox|=peer.nickname=="Fox";raven|=peer.nickname=="Raven";hare|=peer.nickname=="Hare";}
   players=fox&&raven&&hare;
   if(players&&!seen(role+".joined"))mark(role+".joined");
   AgentState npc;npc.id=71;npc.level=native::campaign_level();npc.section=17;npc.story=27;npc.health=1000;npc.name="Guide";
   if(host)native::observe_agent(npc);
   if(all("joined")&&first&&!sent){
    if(dialogue_feed::after_native("Guide",phrase,[]{return false;},[](const auto&,const auto&){throw 1;}))return 2;
    bool ok=false;
    if(!dialogue_feed::after_native("Guide",phrase,[]{return true;},[&](const auto& n,const auto& s){ok=native::talk_observe(n,s);})||!ok)return 3;
    sent=true;mark(role+".heard");
   }
   for(auto& row:native::talk_spoken()){
    visible.add(row,123);const auto& card=visible.rows().back().line;
    if(card.player=="Fox"&&card.npc=="Guide"&&card.phrase==phrase&&card.local){if(first||++guestSeen>1)return 4;mark(role+".heard");}
    else if(card.player=="Hare"&&card.npc=="Doctor"&&card.phrase=="Thank you"&&card.local){if(host||++hostSeen>1)return 5;mark(role+".reverse");}
    else if(card.player=="Fox"&&card.npc=="Guide"&&card.phrase=="Accept the job"&&!card.local){if(++sharedSeen>1)return 6;mark(role+".shared");}
    else {std::cerr<<role<<" unexpected speech: "<<card.player<<"/"<<card.npc<<"/"<<card.phrase<<"\n";return 7;}
   }
   if(host&&all("heard")&&!host_spoke){if(!native::talk_observe("Doctor","Thank you"))return 8;host_spoke=true;mark("host.reverse");}
   if(host&&all("reverse")&&!offered){
    DialogueOffer o{};o.level=npc.level;o.npc=npc.id;o.dialogue=9;o.npc_label="Guide";o.options={{7,"Accept the job"}};
    if(!native::talk_publish(o))return 9;
    offered=true;
   }
   if(first&&native::talk_offer().npc&&!asked){if(!native::talk_request(0))return 10;asked=true;}
   if(host)if(auto request=native::talk_next()){
    if(!native::talk_claim(*request))return 11;
    if(denied){native::talk_finish(*request,DialogueResult::denied);mark("deny-done");}
    else native::talk_finish(*request,DialogueResult::accepted);
   }
   if(host&&all("shared")&&!denied){
    DialogueOffer o{};o.level=npc.level;o.npc=npc.id;o.dialogue=10;o.npc_label="Guide";o.options={{8,"REJECTED MUST NOT APPEAR"}};
    if(!native::talk_publish(o))return 12;
    denied=true;mark("denial-armed");
   }
   if(first&&seen("denial-armed")&&!refused&&native::talk_offer().dialogue==10){
    static auto after=std::chrono::steady_clock::now()+std::chrono::milliseconds(275);
    if(std::chrono::steady_clock::now()>=after){if(!native::talk_request(0))return 13;refused=true;}
   }
   if(seen("deny-done")&&!dead_checked){
    static auto after=std::chrono::steady_clock::now()+std::chrono::milliseconds(160);
    if(std::chrono::steady_clock::now()>=after){
     if(first&&native::talk_observe("Ghost","should never be displayed"))return 14;
     dead_checked=true;mark(role+".done");
    }
   }
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(3));
 }
 std::cerr<<"timeout "<<role<<" local="<<guestSeen<<" reverse="<<hostSeen<<" shared="<<sharedSeen<<"\n";return 16;
}

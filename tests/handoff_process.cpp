#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
using S=handoff_wire::Stage;
namespace fs=std::filesystem;
int main(int argc,char** argv)try{
 if(argc!=4)return 1;
 std::string role=argv[1];bool host=role=="host",src=role=="first",dst=role=="second";fs::path d(argv[3]);
 auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
 auto file=[&](std::string const& k){return fs::exists(d/k);};
 auto mark=[&](std::string k,std::uint64_t id=1){if(file(k))return;auto t=k+"."+role+".tmp";{std::ofstream f(d/t);f<<id;}fs::rename(d/t,d/k);};
 auto id_of=[&](std::string k){std::uint64_t x=0;std::ifstream f(d/k);f>>x;return x;};
 auto ok=[&](bool v,const char* why){if(!v)throw std::runtime_error(role+": "+why);};
 Profile profile{Game::call_of_pripyat,"openxray16:zaton","handoff-test",wire_version};
 Endpoint ep;ok(host?ep.listen(port,profile):ep.connect(port,profile),"start");
 if(host)ok(ep.ready(),"host ready");
 auto end=Clock::now()+std::chrono::seconds(19),last=Clock::time_point{},next=Clock::time_point{};
 unsigned seq=0,stage=0,commits=0;bool closed=false;
 while(Clock::now()<end){
  if(!closed)for(auto& m:ep.poll()){
   if(m.kind==Kind::welcome)ok(ep.ready(),"guest ready");
   if(host&&m.kind==Kind::pose){
    if(m.pose.equipment[0]==12&&m.pose.position[0]==1200)mark("far-ready");
    if(m.pose.equipment[0]==12&&m.pose.position[0]==80)mark("near-ready");
    if(m.pose.equipment[0]==23)mark("dst-ready");
   }
   if(m.kind!=Kind::handoff_event)continue;
   auto p=m.handoff;ok(m.id==ep.id() && (m.id==p.source||m.id==p.target),"wrong audience");
   ok(role!="late","observer received private transaction");
   ok(!(p.source==id_of("first.id")&&p.seq==1),"out-of-range offer delivered");
   if(p.stage==S::invite){
    ok(p.target==ep.id()&&p.type==handoff::Section::bandage&&p.condition==0x3f123456u&&p.remaining==1,"wrong candidate");
    if(p.source==id_of("first.id")&&p.seq==4){ok(dst,"disconnect wrong peer");ep.close();closed=true;mark("dropped");break;}
    if(p.source==id_of("first.id")&&p.seq==3)p.stage=S::decline;else p.stage=S::accept;
    ok(ep.handoff_send(p),"response");ok(ep.handoff_send(p)||host,"double response submit"); // duplicate has no second effect
   }else if(p.stage==S::recheck){ok(p.source==ep.id(),"recheck delivered to recipient");p.stage=S::verify;ok(ep.handoff_send(p),"source verified");}
   else if(p.stage==S::consented){
    if(p.source==id_of("first.id")){ok(p.seq==2,"unexpected source sequence");mark(role+".consented");}
    else {ok(p.source==1,"unexpected owner");mark(role+".hostconsent");}
    ++commits;
   }else if(p.stage==S::declined){ok(p.seq==3,"wrong rejection");mark(role+".declined");}
   else if(p.stage==S::expired){ok(src&&p.seq==4,"unexpected timeout");mark("cleared");}
   else throw std::runtime_error("unexpected state");
  }
  auto n=Clock::now();
  if(!closed&&ep.is_ready()&&n-last>=std::chrono::milliseconds(60)){
   Pose p;p.sequence=++seq;p.look={0,0,1000};p.position={src?(file("move-near")?80:1200):0,0,0};p.equipment[0]=src?12:dst?23:0;
   ok(ep.publish(p),"pose");last=Clock::now();mark(role+".id",ep.id());
  }
  if(!closed&&src&&file("second.id")&&file("far-ready")&&file("dst-ready")&&file("late.id")&&n>=next){
   handoff_wire::Packet p{S::propose,stage+1,0,ep.id(),id_of("second.id"),773,handoff::Section::bandage,0x3f123456u,1,1};
   if(stage==0){ok(ep.handoff_send(p),"send far");stage=1;next=n+std::chrono::milliseconds(800);}
   else if(stage==1){mark("move-near");if(file("near-ready")){ok(ep.handoff_send(p),"offer");stage=2;next=n+std::chrono::milliseconds(900);}}
   else if(stage==2&&file("second.consented")&&file("first.consented")){ok(ep.handoff_send(p),"offer for decline");stage=3;next=n+std::chrono::milliseconds(900);}
   else if(stage==3&&file("second.declined")&&file("first.declined")&&file("host.hostconsent")&&file("first.hostconsent")){
     ok(ep.handoff_send(p),"offer disconnect");stage=4;}
  }
  if(host&&stage==0&&file("first.declined")&&file("second.declined")){
    handoff_wire::Packet p{S::propose,1,0,1,id_of("first.id"),998,handoff::Section::bandage,0x3f123456u,1,1};
    ok(ep.handoff_send(p),"host offer");stage=1;
  }
  if(file("cleared")&&file("dropped")&&file("host.hostconsent")&&file("first.hostconsent")){
   ok(commits==(host?1u:src?2u:dst?1u:0u),"duplicate or missing completion");
   std::cout<<"handoff OK: "<<role<<"\n";return 0;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(3));
 }
 throw std::runtime_error("timeout "+role+" "+std::to_string(stage));
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}

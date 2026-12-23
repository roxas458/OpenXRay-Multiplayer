#include "oxrmp/endpoint.hpp"
#include "oxrmp/rescue.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
using V=RescueVerb;
int main(int argc,char** argv){
 if(argc!=5)return 2;
 const unsigned role=std::stoul(argv[1]);const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
 const auto dir=std::filesystem::path(argv[3]);const unsigned count=std::stoul(argv[4]);
 if((count!=4&&count!=8)||role>=count||!port)return 2;
 auto path=[&](unsigned i){return dir/("done-"+std::to_string(i));};
 Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"net-regression"),wire_version};
 const auto level=campaign_level_id(p.adapter);Endpoint ep;rescue::Host host;rescue::Guest guest;
 bool started=false,finish=false,dead=false,armed=false,rebound=false,replaced=false;unsigned commits=0;std::uint64_t armed_at=0;
 if(role==0){if(!ep.listen(port,p)||!ep.ready())return 3;}
 else if(!ep.connect(port,p))return 4;
 const auto start=Clock::now();
 auto ms=[&]{return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count());};
 auto handle=[&](const RescueFrame& cmd){
  const auto id=ep.id();if(!guest.receive(cmd))return false;
  auto response=[&](V verb,std::uint64_t receipt){auto r=guest.reply(verb,receipt);return r&&(role?ep.rescue_send(1,*r):host.receive(1,*r,ms()));};
  auto reply=[&](V verb){return response(verb,987000+id);};
  if(cmd.verb==V::rebind){
    if(rebound||cmd.generation!=2||cmd.source_generation!=1||cmd.fingerprint!=987000+id)return false;
    rebound=true;return reply(V::sealed);
  }
  if(cmd.verb==V::seal){
    if(cmd.generation==2&&role%2){ // Edge racing a failed candidate must survive the exact rebind.
      ep.rescue_observe_health(500);ep.rescue_observe_health(0);
      auto premature=cmd;premature.fingerprint=987000+id;premature.verb=V::death;
      if(ep.rescue_send(1,premature))return false;
    }
    if(cmd.generation==2){
      // A replacement is deliberately refused by one member; others have
      // genuinely different receipts for B, which may not satisfy rebind A.
      return role?response(V::sealed,1987000+id):response(V::missing,0);
    }
    return reply(V::sealed);
  }
  if(cmd.verb==V::armed){
    if(cmd.generation==1)return true;
    if(!rebound||cmd.generation!=2||rescue::slot_generation(cmd)!=1)return false;
    armed=true;armed_at=ms();
    auto false_death=cmd;false_death.verb=V::death;false_death.alive_sample=33;false_death.dead_sample=34;
    // Caller-supplied evidence cannot bypass actual local positive -> zero.
    if(role%2==0){if(role&&ep.rescue_send(1,false_death))return false;ep.rescue_observe_health(750);}
    return true;}
  if(cmd.episode!=1)return false;
  if(cmd.verb==V::countdown){armed=false;return true;}
  if(cmd.verb==V::prepare)return reply(V::ready);
  if(cmd.verb==V::commit){++commits;return commits==1&&reply(V::loaded);} // Simulated receipts only; no retail game.
  if(cmd.verb==V::finish){finish=true;std::ofstream(path(role))<<"1\n";return true;}
  return false;
 };
 while(ms()<28000){
  if(finish){
   bool all=true;for(unsigned i=0;i<count;++i)all=all&&std::filesystem::exists(path(i));
   if(all){std::cout<<"RESCUE_PROCESS_OK "<<role<<" single commit="<<commits<<" episode="<<guest.current().episode<<'\n';return 0;}
  }
  auto inbox=ep.poll();if(!ep.active())return 5;
  if(!role&&started)host.tick(ep.sync_members(),ms());
  for(const auto& m:inbox){
   if(m.kind==Kind::welcome){if(!ep.ready())return 6;}
   if(m.kind==Kind::rescue_reply){if(role)return 7;host.receive(m.id,m.rescue,ms());}
   if(m.kind==Kind::rescue_command){if(!role||!handle(m.rescue))return 8;}
  }
  if(!role){
   if(!started&&ep.sync_members().size()==count-1){started=host.seal(8675309,level,1,ep.sync_members(),ms());if(!started)return 9;}
   if(started && !replaced && guest.current().verb==V::armed && guest.current().generation==1){
     replaced=host.seal(8675309,level,2,ep.sync_members(),ms());if(!replaced)return 14;
   }
   for(auto batch=host.take();!batch.empty();batch=host.take())for(const auto& row:batch){
    if(row.first==1){if(!handle(row.second))return 10;}else if(!ep.rescue_send(row.first,row.second))return 11;
   }
  }else if(armed&&!dead&&ms()-armed_at>=700){
    if(role%2==0)ep.rescue_observe_health(0);
    auto r=guest.reply(V::death,987000+ep.id());
    if(!r||!ep.rescue_send(1,*r)||ep.rescue_send(1,*r))return 12;
    dead=true;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 std::cerr<<"timeout role "<<role<<" phase "<<static_cast<unsigned>(host.phase())<<" native command "<<static_cast<unsigned>(guest.current().verb)<<'\n';return 13;
}

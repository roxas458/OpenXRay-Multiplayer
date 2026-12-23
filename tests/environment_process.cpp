#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace oxrmp;using Clock=std::chrono::steady_clock;namespace fs=std::filesystem;
int main(int argc,char** argv)try{
 if(argc!=4)return 2;
 std::string role=argv[1];const bool host=role=="host",late=role=="late";auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
 fs::path d(argv[3]);auto has=[&](const std::string& n){return fs::exists(d/n);};
 auto mark=[&](const std::string& n){std::ofstream f(d/n);};auto ok=[&](bool v,const char* why){if(!v)throw std::runtime_error(role+": "+why);};
 Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"weather-process"),wire_version};
 EnvironmentState s;s.level=campaign_level_id(profile.adapter);s.revision=1;s.sky_ms=86390000;s.clock_ms=55000;s.factor_milli=5000;
 s.cycle="clear";s.frame_key={31,32};s.frame_ms={85000000,40000};
 Endpoint ep;auto begin=Clock::now();
 if(!host)while(!(late?has("effect-live"):has("server"))&&Clock::now()-begin<std::chrono::seconds(10))std::this_thread::sleep_for(std::chrono::milliseconds(4));
 ok(host?ep.listen(port,profile):ep.connect(port,profile),"start");
 if(host){ok(ep.ready(),"host ready");ok(ep.observe_environment(s),"initial state");mark("server");}
 int stage=0;bool finished=false;auto sent=Clock::now();
 while(Clock::now()-begin<std::chrono::seconds(18)){
  for(const auto&m:ep.poll())if(m.kind==Kind::welcome)ok(ep.ready(),"guest ready");
  if(!host&&ep.is_ready()){
   ok(!ep.observe_environment(s),"client must not be authority");
   if(auto w=ep.environment()){
    ok(w->level==s.level,"wrong level");if(w->revision==1){ok(!late&&w->shelter.phase==ShelterPhase::none,"stale baseline after late join");mark(role+".cycle");}
    if(w->revision==2){ok(w->effect=="surge"&&w->remaining_ms==125000&&w->frame_key[1]==71&&w->shelter==ShelterGuide{ShelterPhase::target,{-1234,2100,8333}},"bad WFX or shelter");mark(role+".fx");}
    if(w->revision==3){ok(w->effect.empty()&&w->clock_ms==5100&&w->sky_ms==3000&&w->shelter.phase==ShelterPhase::none,"post-midnight clock or stale shelter");mark(role+".new");}
   }else if(has(role+".new")){mark(role+".stale");finished=true;}
  }
  if(host&&stage==0&&has("first.cycle")&&has("second.cycle")&&Clock::now()-sent>std::chrono::milliseconds(230)){
   ++s.revision;s.effect="surge";s.remaining_ms=125000;s.frame_key[1]=71;s.shelter={ShelterPhase::target,{-1234,2100,8333}};
   ok(ep.observe_environment(s),"effect");ok(!ep.observe_environment(s),"duplicate");mark("effect-live");sent=Clock::now();stage=1;
  }
  if(host&&stage==1&&has("first.fx")&&has("second.fx")&&has("late.fx")&&Clock::now()-sent>std::chrono::milliseconds(230)){
   ++s.revision;s.shelter={};s.effect.clear();s.remaining_ms=0;s.sky_ms=3000;s.clock_ms=5100;
   auto wrong=s;wrong.level++;ok(!ep.observe_environment(wrong),"wrong level");ok(ep.observe_environment(s),"effect end");stage=2;
  }
  if(host&&has("first.stale")&&has("second.stale")&&has("late.stale")){ok(!ep.environment(),"host lease");finished=true;mark("done");}
  if(finished&&(host||has("done"))){ep.close();ok(!ep.environment(),"disconnect");std::cout<<"environment OK: "<<role<<"\n";return 0;}
  std::this_thread::sleep_for(std::chrono::milliseconds(3));
 }
 throw std::runtime_error("timeout "+role);
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}

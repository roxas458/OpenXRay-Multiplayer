#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"party-snapshot failure "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
 Endpoint host,a,b;Profile p{Game::call_of_pripyat,"openxray16:zaton","party-qa",wire_version};const auto lvl=campaign_level_id(p.adapter);
 unsigned port=35700;while(port<35800&&!host.listen(static_cast<std::uint16_t>(port),p))++port;
 CHECK(port<35800&&host.ready()&&host.set_identity({"\xd0\x92\xd0\xbe\xd1\x80\xd0\xbe\xd0\xbd",101})&&a.connect(static_cast<std::uint16_t>(port),p));
 auto poll=[&]{host.poll();for(auto* g:{&a,&b})if(g->active())for(auto& m:g->poll())if(m.kind==Kind::welcome)g->ready();};
 auto wait=[&](auto f,int ms=2200){auto until=steady_clock::now()+milliseconds(ms);do{poll();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<until);return false;};
 CHECK(wait([&]{return a.is_ready()&&host.sync_members().size()==1;}));
 const auto aid=a.id();CHECK(!a.set_identity({"P1",999})&&a.set_identity({"\xd0\x81\xd0\xb6\xd0\xb8\xd0\xba",7})&&!a.set_identity({"\xd0\x9d\xd0\xbe\xd0\xb2\xd1\x8b\xd0\xb9",8}));
 EnvironmentState e;e.level=lvl;e.revision=7;e.cycle="overcast";e.frame_key={5,6};e.frame_ms={0,1800};auto invalid=e;invalid.level^=1;
 CHECK(!a.observe_environment(e)&&!host.observe_environment(invalid)&&host.observe_environment(e)&&!host.observe_environment(e));
 auto skyis=[&](Endpoint& ep,unsigned v){auto s=ep.environment();return s&&s->revision==v;};
 auto nameis=[&](Endpoint& ep,std::uint64_t id,const std::string& n){auto roster=ep.identities();auto i=roster.find(id);return i!=roster.end()&&i->second.nickname==n;};
 CHECK(wait([&]{return skyis(a,7)&&nameis(host,aid,"\xd0\x81\xd0\xb6\xd0\xb8\xd0\xba")&&nameis(a,1,"\xd0\x92\xd0\xbe\xd1\x80\xd0\xbe\xd0\xbd");}));
 CHECK(b.connect(static_cast<std::uint16_t>(port),p));CHECK(wait([&]{return skyis(b,7)&&nameis(b,aid,"\xd0\x81\xd0\xb6\xd0\xb8\xd0\xba");}));
 a.close();CHECK(!a.environment()&&a.identities().empty());
 CHECK(wait([&]{return !b.identities().count(aid)&&!host.identities().count(aid);}));
 CHECK(wait([&]{return !host.environment()&&!b.environment();},3200));
 CHECK(a.connect(static_cast<std::uint16_t>(port),p));CHECK(wait([&]{return a.is_ready()&&a.identities().size()==3&&a.id()!=aid;}));
 CHECK(!a.environment()&&!a.identities().count(aid)&&!host.observe_environment(e));
 ++e.revision;e.effect="storm";e.remaining_ms=6000;CHECK(host.observe_environment(e));
 CHECK(wait([&]{return skyis(a,8)&&skyis(b,8);}));
 host.close();CHECK(wait([&]{return !a.active()&&!b.active()&&!a.environment()&&a.identities().empty();}));
 std::cout<<"party roster/sky fresh replay, expiry, ownership, rejoin and teardown OK\n";
}

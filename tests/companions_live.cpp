#include "resident_book.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"resident "<<__LINE__<<": " #x "\n";return 1;}}while(false)
struct Body{unsigned born;};
int main(){
 const Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"resident"),wire_version};
 Endpoint host,a,b;std::uint16_t port=46112;while(port<46212&&!host.listen(port,p))++port;
 CHECK(port<46212&&host.ready()&&a.connect(port,p)&&b.connect(port,p));bool ready=false;
 auto wait=[&](auto f){using namespace std::chrono;const auto end=steady_clock::now()+seconds(5);do{host.poll();for(auto* g:{&a,&b})if(g->active()){g->poll();if(ready&&g->id()&&!g->is_ready())g->ready();}if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);return false;};
 CHECK(wait([&]{return a.id()&&b.id();})&&host.resident_links().size==0);ready=true;
 CHECK(wait([&]{return host.resident_links().size==2;}));CHECK(!a.resident_links().size&&!b.resident_links().size);
 resident::Book<Body> book;unsigned births=0;auto make=[&]{return std::make_unique<Body>(Body{++births});};
 auto links=host.resident_links();int server=0,scene=0,story=0;
 resident::Domain d{&server,&scene,&story,1,links.world};CHECK(book.sync(d,links,make)==2&&births==2);
 const auto first=a.id();CHECK(book.with(first,[&](const Body& v){return v.born>0;}));
 CHECK(book.sync(d,links,make)==2&&births==2);host.dialogue_barrier(true,true);CHECK(book.sync(d,host.resident_links(),make)==2&&births==2);
 a.close();CHECK(wait([&]{return host.resident_links().size==1;}));CHECK(!book.with(first,[](const Body&){return true;}));
 CHECK(book.sync(d,host.resident_links(),make)==1&&births==2);
 host.dialogue_barrier(true);CHECK(book.sync(d,host.resident_links(),make)==0);host.dialogue_barrier(false);
 CHECK(book.sync(d,host.resident_links(),make)==0);d.world=host.resident_links().world;CHECK(book.sync(d,host.resident_links(),make)==1&&births==3);
 b.close();host.close();CHECK(!book.with(links.members[0].id,[](const Body&){return true;}));int other=0;d.server=&other;CHECK(!book.sync(d,host.resident_links(),make));
 Profile free=p;free.manifest="free";CHECK(host.listen(port,free)&&host.ready()&&a.connect(port,free));CHECK(wait([&]{return !host.sync_members().empty();}));CHECK(!host.resident_links().world);a.close();host.close();
 CHECK(host.listen(port,p,"127.0.0.2")&&host.ready()&&a.connect(port,p,"127.0.0.2"));CHECK(wait([&]{return !host.sync_members().empty();}));CHECK(!host.resident_links().world);
 std::cout<<"LIVE_RESIDENT_ROSTER_OK two sockets, ready-only, rollback, disconnect and Free Play isolation\n";
}

#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#include "companion_stock_fixture.hpp"
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"companion test line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    using namespace std::chrono;
    namespace n=companion_native;
    static_assert(!std::is_default_constructible_v<companion::Evidence>);
    static_assert(!std::is_default_constructible_v<companion::Lease>);
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"contract"),wire_version};
    personal::Guid campaign{1,9},hostId{3,5};
    auto foxKey=*personal::bind_guest(p,campaign,{4,7}),ravenKey=*personal::bind_guest(p,campaign,{8,9});
    Endpoint host,fox,raven;
    std::uint16_t port=38370;while(port<38399&&!host.listen(port,p))++port;
    CHECK(port<38399&&host.ready()&&fox.connect(port,p)&&raven.connect(port,p));
    auto pump=[&]{host.poll();for(auto* g:{&fox,&raven})if(g->active())for(const auto& m:g->poll())if(m.kind==Kind::welcome)g->ready();};
    auto wait=[&](auto f){auto end=steady_clock::now()+seconds(4);do{pump();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);return false;};
    CHECK(wait([&]{return host.sync_members().size()==2;}));
    CHECK(host.companion_configure(campaign,hostId)&&!host.companion_configure({1,8},hostId));
    CHECK(!fox.companion_configure(campaign,hostId));
    native::bound=&host;World w;
    auto first=w.make(20),second=w.make(21);
    auto inspect=[&](auto id){return n::Inspect::observe(w.server,id);};
    auto a=inspect(20),b=inspect(21);CHECK(a&&b&&!inspect(w.story.ID));
    const auto fid=fox.id(),rid=raven.id();
    CHECK(!host.companion_enroll(1,foxKey,*a)&&!host.companion_enroll(999,foxKey,*a));
    CHECK(!host.companion_enroll(fid,*personal::bind_guest(p,campaign,hostId),*a));
    CHECK(!host.companion_enroll(fid,*personal::bind_guest(p,{22,12},{4,7}),*a));
    auto other=p;other.manifest=party_profile::manifest({{5,6},{7,8}},"contract");
    CHECK(!host.companion_enroll(fid,*personal::bind_guest(other,campaign,{4,7}),*a));
    { // A second host with the same profile/ready numeric slot cannot claim this engine's actor.
        Endpoint foreign,otherGuest;std::uint16_t alternate=port+40;
        CHECK(foreign.listen(alternate,p)&&foreign.ready()&&otherGuest.connect(alternate,p));
        CHECK(wait([&]{foreign.poll();for(const auto& m:otherGuest.poll())if(m.kind==Kind::welcome)otherGuest.ready();return foreign.sync_members().size()==1;}));
        CHECK(foreign.companion_configure(campaign,hostId)&&!foreign.companion_enroll(otherGuest.id(),foxKey,*a));
    }
    auto lease=host.companion_enroll(fid,foxKey,*a);CHECK(lease);
    CHECK(!host.companion_enroll(rid,foxKey,*b)&&!host.companion_enroll(rid,ravenKey,*a)&&!host.companion_enroll(fid,ravenKey,*b));
    CHECK(host.companion_matches(*lease,fid,*a)&&!host.companion_matches(*lease,rid,*a)&&!host.companion_matches(*lease,fid,*b));
    auto ravenLease=host.companion_enroll(rid,ravenKey,*b);CHECK(ravenLease);
    CHECK(!fox.companion_matches(*lease,fid,*a));
    CHECK(host.companion_matches(*lease,fid,*a,foxKey)&&!host.companion_matches(*lease,fid,*a,ravenKey));
    CHECK(!host.companion_matches(*lease,fid,*a,*personal::bind_guest(p,{1,2},foxKey.player())));
    CHECK(!host.companion_matches(*lease,fid,*a,*personal::bind_guest(other,campaign,foxKey.player())));
    CHECK(n::blocks_ownership(first.get(),&w.item)&&n::blocks_ownership(&w.item,first.get())&&n::blocks_ownership(first.get(),second.get()));
    CHECK(!n::blocks_ownership(&w.story,&w.item)&&!n::blocks_ownership(&w.item,nullptr));
    auto& c=*first;
    for(auto* flag:{&c.m_bALifeControl,&c.m_bDirectControl}){
        *flag=true;CHECK(!inspect(20));*flag=false;
    }
    c.m_flags.set(c.flCanSave,true);CHECK(!inspect(20)&&!host.companion_matches(*lease,fid,*a));c.m_flags.set(c.flCanSave,false);
    for(auto flag:{M_SPAWN_OBJECT_ASPLAYER,M_SPAWN_OBJECT_PHANTOM,M_SPAWN_OBJECT_LOCAL}){c.s_flags.set(flag,true);CHECK(!inspect(20));c.s_flags.set(flag,false);}
    c.children.push_back(30);CHECK(!inspect(20));c.children.clear();
    c.ID_Parent=5;CHECK(!inspect(20));c.ID_Parent=UINT16_MAX;
    c.m_story_id=5;CHECK(!inspect(20));c.m_story_id=INVALID_STORY_ID;
    w.sim.reg.rows[20]=first.get();CHECK(!inspect(20));w.sim.reg.rows.erase(20);
    w.host.owner=first.get();CHECK(!inspect(20));w.host.owner=&w.story;
    c.owner=&w.wrong;CHECK(!inspect(20));c.owner=&w.host;
    w.server.rows[20]=second.get();CHECK(!inspect(20));w.server.rows[20]=first.get();
    w.sim.g.story=first.get();CHECK(!inspect(20));w.sim.g.story=&w.story;
    w.front.id=20;CHECK(!inspect(20));w.front.id=w.story.ID;
    CHECK(inspect(20));
    fox.close();CHECK(wait([&]{return host.sync_members().size()==1;}));
    CHECK(!host.companion_matches(*lease,fid,*a)&&!host.companion_matches(*lease,fid,*a,foxKey));
    CHECK(fox.connect(port,p)&&wait([&]{return host.sync_members().size()==2;}));
    CHECK(fox.id()!=fid&&!host.companion_enroll(fox.id(),foxKey,*a));
    auto collision=w.make(20); // replacement CSE at the same numeric id, old one still alive
    CHECK(!host.companion_enroll(fox.id(),foxKey,*inspect(20)));
    first.reset();CHECK(!host.companion_matches(*lease,fox.id(),*a)); // stale evidence is weak
    auto rebound=host.companion_enroll(fox.id(),foxKey,*inspect(20));CHECK(rebound);
    CHECK(!host.companion_matches(*lease,fox.id(),*inspect(20))&&host.companion_matches(*rebound,fox.id(),*inspect(20)));
    host.dialogue_barrier(true,true);CHECK(host.companion_matches(*rebound,fox.id(),*inspect(20)));
    second->alive=false;CHECK(!host.companion_matches(*ravenLease,rid,*b));second->alive=true;
    CHECK(!inspect(21)&&!host.companion_matches(*ravenLease,rid,*b));
    auto orphan=w.make(23);w.story.alive=false;CHECK(!inspect(23));w.story.alive=true;CHECK(!inspect(23));
    const auto old=*inspect(20);auto neverAdmitted=w.make(24);auto oldUnbound=*inspect(24);
    host.dialogue_barrier(true);host.dialogue_barrier(false);
    CHECK(!inspect(20)&&!inspect(24)&&!host.companion_matches(*rebound,fox.id(),old)&&!host.companion_matches(*ravenLease,rid,*b));
    CHECK(!host.companion_enroll(fox.id(),foxKey,old)&&!host.companion_enroll(fox.id(),foxKey,oldUnbound));
    // Identical endpoint slots can be issued again on a completely different server session.
    fox.close();raven.close();host.close();++native::generation;
    CHECK(host.listen(port,p)&&host.ready()&&fox.connect(port,p)&&wait([&]{return host.sync_members().size()==1;}));
    CHECK(host.companion_configure(campaign,hostId)&&fox.id()==2);
    CHECK(!inspect(20)&&!host.companion_enroll(fox.id(),foxKey,old)); // no adopt across sessions even with a repeated link id
    auto fresh=w.make(22);CHECK(!host.companion_enroll(fox.id(),foxKey,*inspect(22)));
    collision.reset();second.reset();w.server.rows.erase(20);w.server.rows.erase(21);
    auto newLease=host.companion_enroll(fox.id(),foxKey,*inspect(22));CHECK(newLease);
    CHECK(!host.companion_matches(*lease,fox.id(),*inspect(22))&&host.companion_matches(*newLease,fox.id(),*inspect(22)));
    std::cout<<"real ENet ready-link + stock-shaped CSE domain; dormant class, no gameplay or inventory mutation\n";
}

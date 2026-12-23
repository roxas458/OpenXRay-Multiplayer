#include "oxrmp/personal_profile.hpp"
#include "oxrmp/personal_profile_store.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace p=oxrmp::personal;
namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"personal profile failed at "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(false)
// Parent harness starts eight separate writers at the same observed revision.
static int worker(const p::Binding& key,const fs::path& path,unsigned id){
    p::Store store(path);
    if(id==0)return store.join(key,p::Arrival::first).status==p::Status::created?0:3;
    if(id==9){
        const auto seen=store.join(key,p::Arrival::returning);
        if(!seen.record||seen.record->revision!=2)return 3;
        std::cout<<seen.record->state.health<<'\n';return 0;
    }
    if(id>8)return 3;
    std::cout<<"ready\n"<<std::flush;std::string start;if(!std::getline(std::cin,start))return 3;
    auto change=p::starter();change.health=static_cast<std::uint16_t>(id);
    for(unsigned n=0;n<1000;++n){
        const auto result=store.update(key,1,change);
        if(result.status==p::Status::updated){std::cout<<"updated\n";return 0;}
        if(result.status==p::Status::conflict){std::cout<<"conflict\n";return 0;}
        if(result.status!=p::Status::unavailable)return 3;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return 3;
}
int main(int argc,char** argv){
 const p::Guid campaign{1,2},fox{3,4},raven{5,6};
 party_profile::World world{{7,8},{9,10}};
 Profile host{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"squad"),wire_version};
 auto a=p::bind_guest(host,campaign,fox),b=p::bind_guest(host,campaign,raven);
 if(argc==3&&a)return worker(*a,fs::path(argv[1]),static_cast<unsigned>(std::stoul(argv[2])));
 CHECK(a&&b&&!p::bind_guest(host,{},fox)&&!p::bind_guest(host,campaign,{}));
 auto free=host;free.manifest="solo";CHECK(!p::bind_guest(free,campaign,fox));
 auto wrong=host;wrong.manifest+="/other.scop";CHECK(!p::bind_guest(wrong,campaign,fox));
 fs::path root=fs::temp_directory_path()/("oxrmp_personal_test_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 CHECK(fs::create_directory(root));
 struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}} clean{root};
 {std::ofstream solo(root/"quicksave.scop");solo<<"original";}
 p::Store store(root);
 CHECK(store.join(*a,p::Arrival::returning).status==p::Status::missing);
 auto one=store.join(*a,p::Arrival::first);
 CHECK(one.status==p::Status::created&&one.record&&one.record->revision==1&&one.record->state==p::starter());
 auto two=store.join(*b,p::Arrival::first);CHECK(two.status==p::Status::created&&two.record->state==one.record->state);
 auto empty=p::State{};empty.health=0; // A legitimate dead actor with an empty bag is not new.
 CHECK(store.update(*a,1,empty).status==p::Status::updated);
 CHECK(store.update(*a,1,p::starter()).status==p::Status::conflict);
 p::Store restarted(root);
 for(auto visit:{p::Arrival::returning,p::Arrival::first}){
   auto seen=restarted.join(*a,visit);
   CHECK(seen.status==p::Status::restored&&seen.record&&seen.record->revision==2&&seen.record->state==empty);
 }
 auto rb=restarted.join(*b,p::Arrival::returning);CHECK(rb.status==p::Status::restored&&rb.record->state==p::starter());
 auto next=host;next.adapter="openxray16:jupiter";auto same=p::bind_guest(next,campaign,fox);
 CHECK(same&&restarted.join(*same,p::Arrival::returning).record->state==empty);
 auto otherCampaign=p::bind_guest(host,{100,2},fox);
 CHECK(otherCampaign&&restarted.join(*otherCampaign,p::Arrival::returning).status==p::Status::missing);
 auto different=host;world.graph[0]++;different.manifest=party_profile::manifest(world,"squad");
 auto otherWorld=p::bind_guest(different,campaign,fox);
 CHECK(otherWorld&&store.join(*otherWorld,p::Arrival::first).status==p::Status::unreadable);
 auto invalid=p::starter();invalid.health=1001;
 CHECK(store.update(*a,2,invalid).status==p::Status::invalid);
 invalid=p::starter();invalid.items.front().kind=static_cast<p::Kind>(255);CHECK(!p::valid(invalid));
 invalid=p::starter();invalid.hand=65535;CHECK(!p::valid(invalid));
 invalid=p::starter();invalid.items.push_back(invalid.items.back());CHECK(!p::valid(invalid));
 invalid=p::starter();invalid.items.front().rounds=9;CHECK(!p::valid(invalid));
 // Validate canonical full-capacity and truncated records, including semantic
 // corruption with a freshly recomputed integrity trailer.
 auto full=p::State{};for(unsigned i=1;i<=p::capacity;++i)full.items.push_back({static_cast<std::uint16_t>(i),p::Kind::bandage,64,1000,0});
 CHECK(p::valid(full));auto packed=p::encode(*b,{99,full});CHECK(p::decode(*b,packed)->state==full);
 full.items.front().count++;CHECK(!p::valid(full));full.items.front().count=1;full.items.push_back({65,p::Kind::bandage,1,1000,0});CHECK(!p::valid(full));
 const auto bytes=p::encode(*b,*two.record);CHECK(!bytes.empty());
 CHECK(!p::decode(*a,bytes)&&p::decode(*b,bytes)->state==p::starter());
 for(std::size_t n=0;n<bytes.size();++n)CHECK(!p::decode(*b,{bytes.begin(),bytes.begin()+n}));
 auto damaged=bytes;damaged[damaged.size()/2]^=1;CHECK(!p::decode(*b,damaged));
 auto extra=bytes;extra.push_back(0);CHECK(!p::decode(*b,extra));
 auto evil=bytes;evil[8+32+b->manifest().size()+4+8+2]=0xff;evil.resize(evil.size()-4);
 p::detail::put(evil,p::detail::check(evil,evil.size()),4);CHECK(!p::decode(*b,evil));
 const auto blob=store.file_for(*a);
 auto stage=blob.parent_path()/"profile.pending";
 {std::ofstream partial(stage);partial<<"interrupted staging";}
 auto changed=p::starter();changed.health=678;
 CHECK(store.update(*b,1,changed).status==p::Status::updated&&!fs::exists(stage));
 // Once the table is full, existing profiles are readable/updatable but no
 // spare account can be materialized. Keep files bounded in a private folder.
 for(unsigned i=0;i<62;++i){auto extraKey=p::bind_guest(host,campaign,{99,i});CHECK(extraKey&&store.join(*extraKey,p::Arrival::first).status==p::Status::created);}
 auto overflow=p::bind_guest(host,campaign,{99,99});CHECK(overflow&&store.join(*overflow,p::Arrival::first).status==p::Status::full);
 CHECK(store.join(*b,p::Arrival::returning).record->state==changed);

 {std::ofstream bad(blob,std::ios::binary|std::ios::trunc);bad<<"broken";}
 CHECK(store.join(*a,p::Arrival::first).status==p::Status::unreadable);
 CHECK(store.update(*a,2,p::starter()).status==p::Status::unreadable&&fs::file_size(blob)==6);
 std::string read;std::ifstream(root/"quicksave.scop")>>read;CHECK(read=="original");
#ifndef _WIN32
 fs::remove(blob);fs::create_symlink(root/"quicksave.scop",blob);
 CHECK(store.join(*a,p::Arrival::first).status==p::Status::unreadable&&fs::is_symlink(blob));
#endif
 std::cout<<"bounded private guest state, first vs returning, atomic revision, corruption and lineage checks passed\n";
}

#include "dropin_local_package.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
using namespace dropin_local;
namespace fs=std::filesystem;
#define CHECK(v) do {if(!(v)){std::cerr<<"local package failed "<<__LINE__<<": " #v "\n";return 1;}}while(false)
int main(){
    const auto temp=fs::temp_directory_path()/("oxrmp-local-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(temp);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{temp};
    const auto trusted=temp/"campaign", saves=temp/"guest", bad=temp/"not-empty";fs::create_directory(saves);
    fs::create_directory(bad);{std::ofstream f(bad/"unrelated");f<<"stock";}
    CHECK(!initialize(bad));CHECK(!initialize("relative"));CHECK(!discover(trusted));
    const auto id=initialize(trusted);CHECK(id&&initialize(trusted)==id&&marker(trusted)==id);
    const auto other=initialize(temp/"other");CHECK(other&&other!=id);
    CHECK(!seeded(trusted));CHECK(claim(trusted,*id));CHECK(!claim(trusted,*id)&&seeded(trusted));
    auto world=party_profile::World{{1,2},{3,4}};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    const checkpoint_file::Header h{UINT32_MAX,7,128};std::string bytes="actual-local-compressed-fixture";
    const auto image=party_disk::capture(h.data(),bytes.data(),bytes.size());CHECK(image);
    const bootstrap::BaselineId base{11,campaign_level_id(profile.adapter),image->receipt,image->bytes.size(),1};
    auto m=describe(profile,world,*id,base);CHECK(m);
    auto wrong=*m;wrong.world.spawn[0]++;CHECK(!publish(trusted,wrong,image));
    wrong=*m;wrong.slot="../manual";CHECK(!publish(trusted,wrong,image));
    wrong=*m;wrong.campaign=*other;CHECK(!publish(trusted,wrong,image));
    {io::PublishLock held(trusted);CHECK(held);ExportError why{};CHECK(!publish(trusted,*m,image,&why)&&why==ExportError::busy);}
    const auto full=temp/"full";auto id2=initialize(full);CHECK(id2&&claim(full,*id2));
    auto full_m=*m;full_m.campaign=*id2;
    for(std::size_t i=0;i<max_exports;++i){std::ofstream f(full/("oxrmp_cp_150_1_1_"+std::to_string(i+1)+".scop"));f<<"x";}
    ExportError why{};CHECK(!publish(full,full_m,image,&why)&&why==ExportError::quota);CHECK(!discover(full));
    CHECK(!fits(export_capacity,1,1,false,false,1024,free_reserve+8192));
    CHECK(!fits(UINT64_MAX,0,0,false,false,1024,UINT64_MAX));
    CHECK(!fits(0,0,0,false,false,1024,free_reserve));
    CHECK(fits(0,0,0,false,false,1024,free_reserve+8192));
    CHECK(!read(trusted,profile,base));CHECK(!discover(trusted));CHECK(publish(trusted,*m,image));CHECK(publish(trusted,*m,image));
    auto d=discover(trusted);CHECK(d&&same(*d,*m)&&verify_export(trusted,*d));auto r=read(trusted,profile,base);CHECK(r&&same(*r,*m));
    auto b2=base;++b2.generation;CHECK(!read(trusted,profile,b2));auto p2=profile;p2.adapter="openxray16:Jupiter";CHECK(!read(trusted,p2,base));
    CHECK(!stage(trusted,trusted,*r,77));CHECK(!stage(trusted,saves,*r,0));
    {std::ofstream f(saves/"quicksave.scop");f<<"leave me alone";}
    auto local=stage(trusted,saves,*r,77);CHECK(local&&matches(saves,*local));CHECK(local->image->bytes==image->bytes);CHECK(!fs::exists(saves/(local->slot+".scop")));
    CHECK(!stage(trusted,saves,*r,77));CHECK(stage(trusted,saves,*r,78)); // never overwrite
    {std::ifstream f(saves/"quicksave.scop");std::string a;std::getline(f,a);CHECK(a=="leave me alone");}
    {std::fstream f(trusted/(m->slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('x');}
    CHECK(!verify_export(trusted,*m));CHECK(!stage(trusted,saves,*m,79));CHECK(!publish(trusted,*m,image));CHECK(matches(saves,*local));
    CHECK(!stage(trusted,temp,*m,97));
#ifndef _WIN32
    fs::create_directory_symlink(trusted,temp/"alias");CHECK(!discover(temp/"alias"));CHECK(!stage(temp/"alias",saves,*m,77));
#endif
    std::cout<<"local host package: exact current offer, consistent metadata, one-way quarantined bytes, no stock guest slot or overwrites\n";
}

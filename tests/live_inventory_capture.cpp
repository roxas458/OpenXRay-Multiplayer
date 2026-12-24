#include "live_inventory_capture.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
namespace li=live_inventory;namespace gs=guest_story;namespace p=personal;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"live inventory line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"live-items"),wire_version};
    const auto member=p::bind_guest(profile,{9,10},{15,16}),other=p::bind_guest(profile,{9,10},{17,18});CHECK(member&&other);
    lifetime::Owner scene,actor,owner,lease,c1,c2,c3;
    int sc=0,ac=0,obj=0,io=0,inv=0,server_owner=0,o1=0,o2=0,o3=0,s1=0,s2=0,s3=0;
    const gs::Scope exact{gs::Role::host_participant,profile,world,*member,{19,20},21,2,1,71,42,scene.mark(),actor.mark(),owner.mark(),lease.mark(),&sc,&ac,&obj,&io,&inv,&server_owner};
    const li::Map mapping{actor.mark(),{{7,31,c1.mark(),&o1,&s1},{4,32,c2.mark(),&o2,&s2},{4,33,c3.mark(),&o3,&s3}}};
    const std::vector<li::Row> rows{{31,p::Kind::medkit,personal_apply::Place::ruck,1,1000,0,&o1,&s1},{32,p::Kind::bandage,personal_apply::Place::ruck,1,1000,0,&o2,&s2},{33,p::Kind::bandage,personal_apply::Place::ruck,1,1000,0,&o3,&s3}};
    const p::State state{990,0,0,0,{{4,p::Kind::bandage,2,1000,0},{7,p::Kind::medkit,1,1000,0}}};
    auto reorder=mapping;std::reverse(reorder.children.begin(),reorder.children.end());CHECK(li::same_map(mapping,reorder));
    auto replaced=mapping;replaced.children[0].birth=c2.mark();CHECK(!li::same_map(mapping,replaced));
    auto got=li::assemble(exact,mapping,rows,990);CHECK(got&&*got==state);
    auto wrong=rows;wrong[0].entity=&s2;CHECK(!li::assemble(exact,mapping,wrong,990));
    wrong=rows;wrong.pop_back();CHECK(!li::assemble(exact,mapping,wrong,990));
    wrong=rows;wrong[2].id=32;CHECK(!li::assemble(exact,mapping,wrong,990));
    wrong=rows;wrong[2].kind=p::Kind::medkit;CHECK(!li::assemble(exact,mapping,wrong,990));
    auto duplicate=mapping;duplicate.children[2].birth=c2.mark();CHECK(!li::assemble(exact,duplicate,rows,990));
    auto frontend=exact;frontend.role=gs::Role::local_frontend;CHECK(!li::assemble(frontend,mapping,rows,990));
    li::Events::Watch watched;CHECK(watched.current());li::Events::note();CHECK(!watched.current());
    li::Events::Watch next;CHECK(next.current());
    const auto root=fs::temp_directory_path()/("oxrmp-live-inventory-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    p::Store store(root);CHECK(store.join(*member,p::Arrival::first).status==p::Status::created&&store.join(*other,p::Arrival::first).status==p::Status::created);
    p::CheckpointKey saved{campaign_level_id(profile.adapter),111,500},group{saved.level,112,501},missing{saved.level,113,502};
    CHECK(store.seal_checkpoint(profile,member->campaign(),saved,{{*member,1,state}}).status==p::Status::created);
    CHECK(store.seal_checkpoint(profile,member->campaign(),group,{{*member,1,state},{*other,1,p::starter()}}).status==p::Status::created);
    const auto restore=li::load_single(store,exact,saved);CHECK(restore&&restore->state==state&&restore->expected_revision==1);
    CHECK(!li::load_single(store,exact,group)&&!li::load_single(store,exact,missing)); // never truncate full durable group
    auto alien=exact;alien.member=*other;CHECK(!li::load_single(store,alien,saved));
    CHECK(li::exact_restored(*restore,exact,*got));auto altered=*got;altered.health=980;
    CHECK(!li::exact_restored(*restore,exact,altered));
    auto capture=li::captured_single(*restore,exact,altered);CHECK(capture&&capture->members.size()==1&&capture->members.front().state==altered);
    CHECK(store.load_checkpoint(profile,member->campaign(),saved).members.front().state==state); // no individual write
    c3.retire();CHECK(!li::assemble(exact,mapping,rows,990));lease.retire();CHECK(!li::captured_single(*restore,exact,state));
    std::cout<<"LIVE_INVENTORY_CAPTURE_OK exact child identity mapping, grouped logical rows, complete durable group only, event invalidation\n";
}

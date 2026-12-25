#include "cross_shared_rejoin.hpp"
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace mr=manual_shared_rejoin;namespace hor=host_only_rollback;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"cross shared rejoin line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-cross-shared-load-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";const auto campaign=dropin_local::initialize(transfer);
    CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string nonce="00000000000000010000000000000002",player="00000000000000030000000000000004",marker=nonce+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile source{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+nonce),wire_version};
    auto target=source;target.adapter="openxray16:jupiter";
    const auto old_level=campaign_level_id(source.adapter),new_level=campaign_level_id(target.adapter);
    const auto member=dropin_member::binding(transfer,source,*campaign);CHECK(member);
    personal::Store store(root);
    CHECK(store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    const auto image=[](const char* text){const checkpoint_file::Header h{UINT32_MAX,7,128};return party_disk::capture(h.data(),text,std::strlen(text));};
    const auto old=image("source zaton checkpoint"),loaded=image("selected old jupiter checkpoint"),later=image("another jupiter checkpoint");CHECK(old&&loaded&&later);
    const personal::CheckpointKey old_key{old_level,old->receipt,old->bytes.size()},target_key{new_level,loaded->receipt,loaded->bytes.size()},later_key{new_level,later->receipt,later->bytes.size()};
    auto old_state=personal::managed_starter();old_state.money=999;old_state.items.push_back({6,personal::Kind::pm,1,537,3});
    auto target_state=old_state;target_state.money=123;target_state.health=500;target_state.hand=6;target_state.items[0].count=3;target_state.items.back().condition=341;target_state.items.back().rounds=1;
    CHECK(store.seal_checkpoint(source,*campaign,old_key,{{*member,1,old_state}}).status==personal::Status::created);
    CHECK(store.seal_checkpoint(target,*campaign,target_key,{{*member,1,target_state}}).status==personal::Status::created);
    CHECK(store.seal_checkpoint(target,*campaign,later_key,{{*member,1,old_state}}).status==personal::Status::created);
    const auto latest=dropin_local::describe(source,world,*campaign,{77,old_level,old->receipt,old->bytes.size(),9});CHECK(latest&&dropin_local::publish(transfer,*latest,old));
    int server,scene,story,actor,new_server,new_scene,new_story,new_actor;
    const hor::Context from{{&server,&scene,&story,&actor,world,77,old_level,5,0,0},source,transfer,true};
    const hor::Context to{{&new_server,&new_scene,&new_story,&new_actor,world,78,new_level,1,0,0},target,transfer,true};
    const hor::StockFacts fact{world,*campaign,target_key,0},later_fact{world,*campaign,later_key,0};
    const std::uint64_t tag=9,birth=18,destination=19;
    const char* slot="selected old jupiter";const char* options="selected old jupiter/single/alife/load";
    auto make=[&]{return mr::CrossLoad::request(from,*campaign,slot,tag,birth,100);};
    auto dispatched=[&](mr::CrossLoad& r){return r.accepted(tag,slot,from,birth,101)&&r.dispatched(tag);};
    auto depart=[&](mr::CrossLoad& r,personal::CheckpointKey key){return dispatched(r)&&r.depart(slot,options,from,target,key,birth,102);};
    auto loaded_at=[&](mr::CrossLoad& r,const hor::StockFacts& f){return depart(r,f.key)&&r.retire(birth,true)&&r.retire(birth,true)&&r.birth(destination)&&
        r.input(slot,destination,f.key.receipt,f.key.byte_count,false,105)&&r.loaded(f,destination)&&r.returned(destination);};
    CHECK(!mr::CrossLoad::request(from,*campaign,"../other",tag,birth,100));
    auto bad=make();CHECK(bad&&!bad->accepted(tag+1,slot,from,birth,101)&&!bad->dispatched(tag));
    bad=make();CHECK(bad&&bad->accepted(tag,slot,from,birth,101)&&!bad->dispatched(tag+1));
    bad=make();CHECK(bad&&dispatched(*bad)&&!bad->depart(slot,"other/single/alife/load",from,target,target_key,birth,102));
    bad=make();CHECK(bad&&dispatched(*bad)&&!bad->depart(slot,options,from,source,old_key,birth,102));
    bad=make();auto missing=target_key;missing.receipt++;
    CHECK(bad&&!depart(*bad,missing)); // no durable group for actual selected bytes
    bad=make();CHECK(bad&&depart(*bad,target_key)&&!bad->birth(destination)); // no real old scene retirement
    bad=make();CHECK(bad&&depart(*bad,target_key)&&bad->retire(birth,true)&&!bad->birth(birth));
    bad=make();CHECK(bad&&depart(*bad,target_key)&&bad->retire(birth,true)&&bad->birth(destination)&&
        !bad->input(slot,destination,target_key.receipt+1,target_key.byte_count,false,105));
    bad=make();CHECK(bad&&depart(*bad,target_key)&&bad->retire(birth,true)&&bad->birth(destination)&&
        bad->input(slot,destination,target_key.receipt,target_key.byte_count,false,105));
    auto foreign=fact;foreign.world.spawn[0]++;CHECK(!bad->loaded(foreign,destination));
    bad=make();CHECK(bad&&loaded_at(*bad,fact));auto same_session=to;same_session.owner.epoch=77;
    CHECK(!bad->adopt(same_session,fact,destination,110));
    bad=make();CHECK(bad&&loaded_at(*bad,fact)&&!bad->adopt(to,fact,birth,110));
    auto run=make();CHECK(run&&loaded_at(*run,fact)&&run->awaiting_owner());
    auto resume=run->adopt(to,fact,destination,110);CHECK(resume&&resume->ready()&&!run->adopt(to,fact,destination,111));
    auto output=resume->prepare(to,fact,10);CHECK(output&&output->find("oxrmp_cp_153_78_")==0&&*output!=slot);
    const auto capture=resume->take(to,fact);CHECK(capture&&capture->members.size()==1&&capture->members[0].state==target_state&&!(capture->members[0].state==old_state));
    CHECK(resume->enter(output->c_str(),to,fact)&&!resume->enter(output->c_str(),to,fact)&&!resume->take(to,fact));
    CHECK(dropin_local::discover(transfer)&&dropin_local::same(*dropin_local::discover(transfer),*latest)); // no previous export touched
    auto rotated=make();CHECK(rotated&&loaded_at(*rotated,fact));resume=rotated->adopt(to,fact,destination,110);CHECK(resume);output=resume->prepare(to,fact,11);CHECK(output);
    auto new_generation=to;new_generation.owner.world_epoch=3;CHECK(!resume->take(new_generation,fact)); // no new owner generation replay
    auto tampered=make();CHECK(tampered&&loaded_at(*tampered,later_fact));resume=tampered->adopt(to,later_fact,destination,110);CHECK(resume);output=resume->prepare(to,later_fact,12);CHECK(output&&resume->take(to,later_fact));
    const auto file=store.checkpoint_file(target,*campaign,later_key);
    {std::fstream f(file,std::ios::in|std::ios::out|std::ios::binary);f.seekg(-1,std::ios::end);char c{};f.get(c);f.seekp(-1,std::ios::end);f.put(static_cast<char>(c^1));}
    CHECK(!resume->enter(output->c_str(),to,later_fact));
    std::cout<<"CROSS_SHARED_REJOIN_OK actual request/scene value identities and old target group, no stale owner/slot or replay\n";
}

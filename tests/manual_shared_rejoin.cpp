#include "manual_shared_rejoin.hpp"
#include <chrono>
#include <string>
#include <cstring>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace mr=manual_shared_rejoin;namespace hor=host_only_rollback;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"manual shared rejoin line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-manual-shared-load-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";const auto campaign=dropin_local::initialize(transfer);
    CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string nonce="00000000000000010000000000000002",player="00000000000000030000000000000004",marker=nonce+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+nonce),wire_version};
    const auto level=campaign_level_id(profile.adapter);const auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    personal::Store store(root);
    CHECK(store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    const auto make_image=[](const char* text){const checkpoint_file::Header h{UINT32_MAX,7,128};return party_disk::capture(h.data(),text,std::strlen(text));};
    const auto old=make_image("old manual host checkpoint"),newer=make_image("newer host checkpoint"),third=make_image("third host checkpoint"),mixed=make_image("mixed private roster");CHECK(old&&newer&&third&&mixed);
    const auto key=[&](const party_disk::Pinned& image){return personal::CheckpointKey{level,image->receipt,image->bytes.size()};};
    auto old_state=personal::managed_starter();old_state.health=750;old_state.money=321;old_state.items[0].count=3;
    old_state.items.push_back({6,personal::Kind::pm,1,237,1});old_state.hand=6;
    auto new_state=old_state;new_state.money=998;new_state.hand=0;new_state.items[0].count=1;new_state.items.back().condition=731;new_state.items.back().rounds=5;
    CHECK(store.seal_checkpoint(profile,*campaign,key(old),{{*member,1,old_state}}).status==personal::Status::created);
    CHECK(store.seal_checkpoint(profile,*campaign,key(newer),{{*member,1,new_state}}).status==personal::Status::created);
    CHECK(store.seal_checkpoint(profile,*campaign,key(third),{{*member,1,new_state}}).status==personal::Status::created);
    auto second_member=personal::bind_guest(profile,*campaign,personal::Guid{100,101});CHECK(second_member);
    CHECK(store.join(*second_member,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    CHECK(store.seal_checkpoint(profile,*campaign,key(mixed),{{*member,1,old_state},{*second_member,1,new_state}}).status==personal::Status::created);
    const auto latest=dropin_local::describe(profile,world,*campaign,{77,level,newer->receipt,newer->bytes.size(),9});
    CHECK(latest&&dropin_local::publish(transfer,*latest,newer)); // manual load deliberately selects the OLDER stock checkpoint
    int server,scene,story,actor,new_story,new_actor,wrong_server;
    const hor::Context source{{&server,&scene,&story,&actor,world,77,level,5,0,0},profile,transfer,true};
    auto restored=source;restored.owner.story=&new_story;restored.owner.actor=&new_actor;restored.owner.world_epoch=0;
    auto opened=restored;opened.owner.world_epoch=7;
    const hor::StockFacts fact{world,*campaign,key(old),0},second{world,*campaign,key(newer),0},third_fact{world,*campaign,key(third),0};
    auto request=[&]{return mr::Run::request(source,*campaign,"manual mission",100);};
    auto input=[&](mr::Run& r){return r.input("manual mission",77,level,&scene,&server,true,false,101);};
    auto reach_restored=[&](mr::Run& r,const hor::StockFacts& f){return input(r)&&r.loaded(f)&&r.event_ended()&&r.restore(restored,f,110);};
    auto legacy=source;legacy.managed_supplies=false;CHECK(!mr::Run::request(legacy,*campaign,"manual mission",100));
    auto unrelated=source;unrelated.owner.world.spawn[0]++;
    CHECK(!mr::Run::request(unrelated,*campaign,"manual mission",100));
    auto wrong=request();CHECK(wrong&&!wrong->input("other slot",77,level,&scene,&server,true,false,101)&&!input(*wrong));
    wrong=request();CHECK(wrong&&!wrong->input("manual mission",77,level,&scene,&server,true,true,101));
    wrong=request();CHECK(wrong&&!wrong->input("manual mission",78,level,&scene,&server,true,false,101));
    wrong=request();CHECK(wrong&&!wrong->input("manual mission",77,level,&scene,&server,false,false,101));
    constexpr auto load_deadline=100+managed_rejoin_timing::native_load_ms;
    wrong=request();CHECK(wrong&&wrong->input("manual mission",77,level,&scene,&server,true,false,load_deadline-1));
    wrong=request();CHECK(wrong&&!wrong->input("manual mission",77,level,&scene,&server,true,false,load_deadline));
    wrong=request();CHECK(wrong&&!wrong->input("manual mission",77,level,&scene,&server,true,false,99)); // clock rolled back
    wrong=request();CHECK(wrong&&input(*wrong));auto foreign=fact;foreign.campaign[0]^=1;CHECK(!wrong->loaded(foreign));
    wrong=request();CHECK(wrong&&input(*wrong));foreign=fact;foreign.key.level++;CHECK(!wrong->loaded(foreign));
    wrong=request();CHECK(wrong&&input(*wrong));foreign=fact;foreign.key.receipt++;CHECK(!wrong->loaded(foreign));
    wrong=request();CHECK(wrong&&input(*wrong));foreign=fact;foreign.key=key(mixed);CHECK(!wrong->loaded(foreign));
    wrong=request();CHECK(wrong&&input(*wrong)&&wrong->loaded(fact));CHECK(!wrong->restore(restored,fact,110)); // actual stock event must finish
    CHECK(wrong->event_ended());auto swapped=restored;swapped.owner.server=&wrong_server;
    CHECK(!wrong->restore(swapped,fact,110)&&!wrong->restore(restored,fact,111));
    auto no_advance=request();CHECK(no_advance&&reach_restored(*no_advance,fact));
    auto previous_world=opened;previous_world.owner.world_epoch=5;
    CHECK(!no_advance->prepare(previous_world,fact,10));
    auto run=request();CHECK(run&&reach_restored(*run,fact));
    CHECK(run->ready()&&!run->take(opened,fact)&&!run->enter("manual mission",opened,fact));
    auto slot=run->prepare(opened,fact,10);CHECK(slot&&slot->find("oxrmp_cp_153_")==0&&*slot!="manual mission");
    CHECK(!run->prepare(opened,fact,11)&&!run->enter(slot->c_str(),opened,fact)); // native provider must capture first
    auto capture=run->take(opened,fact);CHECK(capture&&capture->members.size()==1&&capture->members[0].state==old_state&&
        !(capture->members[0].state==new_state));
    CHECK(!run->take(opened,fact)&&!run->enter("other",opened,fact));
    CHECK(run->enter(slot->c_str(),opened,fact)&&run->entered()&&!run->enter(slot->c_str(),opened,fact));
    const auto proof=store.load_checkpoint(profile,*campaign,key(old));CHECK(proof.members.size()==1&&proof.members[0].state==old_state);
    CHECK(dropin_local::discover(transfer)&&dropin_local::same(*dropin_local::discover(transfer),*latest)); // original exports not touched by coordinator
    auto moved=request();CHECK(moved&&reach_restored(*moved,second));slot=moved->prepare(opened,second,11);CHECK(slot);
    CHECK(!moved->take(opened,fact)&&!moved->enter(slot->c_str(),opened,second)); // cannot substitute a different valid group
    auto tampered=request();CHECK(tampered&&reach_restored(*tampered,third_fact));slot=tampered->prepare(opened,third_fact,12);CHECK(slot&&tampered->take(opened,third_fact));
    const auto file=store.checkpoint_file(profile,*campaign,key(third));
    {std::fstream f(file,std::ios::in|std::ios::out|std::ios::binary);f.seekg(-1,std::ios::end);char c{};f.get(c);f.seekp(-1,std::ios::end);f.put(static_cast<char>(c^1));}
    CHECK(!tampered->enter(slot->c_str(),opened,third_fact)); // recheck immutable group at actual writer
    std::cout<<"MANUAL_SHARED_REJOIN_OK one native load/one exclusive writer, older exact independent group, no starter or overwrite\n";
}

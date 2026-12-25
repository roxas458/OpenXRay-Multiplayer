#include "cold_shared_rejoin.hpp"
#include "pending_inventory_startup.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace mr=manual_shared_rejoin;namespace hor=host_only_rollback;namespace pi=pending_inventory;namespace fs=std::filesystem;
#define CHECK(v) do{if(!(v)){std::cerr<<"cold shared rejoin failed "<<__LINE__<<": " #v<<"\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-cold-shared-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer",saves=root/"stock";CHECK(dropin_local::io::make_private_leaf(saves));
    const auto campaign=dropin_local::initialize(transfer);CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto marker=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    const personal::Store store(root);
    CHECK(store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    auto older=personal::managed_starter();older.money=32;older.health=712;
    older.items.push_back({6,personal::Kind::pm,1,343,2});older.hand=6;
    auto newer=older;newer.money=91;newer.health=900;newer.hand=0;newer.items[0].count=3;newer.items.back().condition=889;newer.items.back().rounds=7;
    CHECK(pi::managed_state(older)&&pi::managed_state(newer));
    const checkpoint_file::Header header{UINT32_MAX,7,128};const std::string old_data="earlier actual stock load fixture";
    auto old_image=party_disk::capture(header.data(),old_data.data(),old_data.size());CHECK(old_image);
    const std::string new_data="latest candidate is NOT the selected stock load";
    auto new_image=party_disk::capture(header.data(),new_data.data(),new_data.size());CHECK(new_image);
    const personal::CheckpointKey old_key{level,old_image->receipt,old_image->bytes.size()},new_key{level,new_image->receipt,new_image->bytes.size()};
    CHECK(store.seal_checkpoint(profile,*campaign,old_key,{{*member,1,older}}).status==personal::Status::created);
    CHECK(store.seal_checkpoint(profile,*campaign,new_key,{{*member,1,newer}}).status==personal::Status::created);
    auto latest=dropin_local::describe(profile,world,*campaign,{777,level,new_key.receipt,new_key.byte_count,99});
    CHECK(latest&&dropin_local::publish(transfer,*latest,new_image));
    CHECK(checkpoint_file::publish(saves,"oxrmp_cp_152_7_7_7",header,old_data.data(),old_data.size()));
    const auto source_file=saves/"oxrmp_cp_152_7_7_7.scop";
    CHECK(checkpoint_file::verify(source_file,header,old_data.data(),old_data.size()));
    pi::LoadedWitness reader;
    CHECK(reader.begin("oxrmp_cp_152_7_7_7",old_image->bytes.data(),old_image->bytes.size()));
    const dropin_lineage::State marked{dropin_lineage::Kind::marked,*campaign};
    CHECK(reader.finish("oxrmp_cp_152_7_7_7",marked,world,level,0));
    const auto loaded=reader.current(marked,world,level,0);CHECK(loaded&&resident_inventory::same_checkpoint(loaded->key,old_key));
    const hor::StockFacts fact{loaded->world,loaded->campaign,loaded->key,loaded->actor};
    int server,scene,story,actor;
    const hor::Context live{{&server,&scene,&story,&actor,world,1,level,1,0,0},profile,transfer,true};
    constexpr char slot[]="oxrmp_cp_152_7_7_7";
    auto input=[&](){return mr::ColdLoad::input(slot,transfer,42,100);};
    auto completed=[&]()->std::optional<mr::ColdLoad>{
        auto run=input();if(!run||!run->loaded(slot,profile,fact,42,110)||!run->returned(42))return {};
        return run;
    };
    CHECK(!mr::ColdLoad::input("../other",transfer,42,100)&&!mr::ColdLoad::input(slot,transfer,0,100));
    auto wrong=input();CHECK(wrong&&!wrong->returned(42)); // loader did not complete
    wrong=input();CHECK(wrong&&!wrong->loaded("another slot",profile,fact,42,110));
    wrong=input();CHECK(wrong&&!wrong->loaded(slot,profile,fact,41,110));
    wrong=input();auto foreign=fact;++foreign.campaign[0];CHECK(wrong&&!wrong->loaded(slot,profile,foreign,42,110));
    wrong=input();foreign=fact;++foreign.key.receipt;CHECK(wrong&&!wrong->loaded(slot,profile,foreign,42,110)); // missing group, no starter
    wrong=input();foreign=fact;foreign.actor=3;CHECK(wrong&&!wrong->loaded(slot,profile,foreign,42,110));
    wrong=input();auto bad_profile=profile;bad_profile.adapter="openxray16:jupiter";CHECK(wrong&&!wrong->loaded(slot,bad_profile,fact,42,110));
    wrong=completed();CHECK(wrong&&!wrong->adopt(live,fact,41,120,771));
    wrong=completed();CHECK(wrong&&!wrong->adopt(live,fact,42,90100,772));
    wrong=completed();auto mixed=live;mixed.owner.ready_guests=1;CHECK(wrong&&!wrong->adopt(mixed,fact,42,120,773));
    wrong=completed();foreign=fact;foreign.key=new_key;CHECK(wrong&&!wrong->adopt(live,foreign,42,120,774)); // newest group not actual input
    wrong=completed();mixed=live;mixed.owner.world_epoch=0;CHECK(wrong&&!wrong->adopt(mixed,fact,42,120,775));
    wrong=completed();CHECK(wrong&&!wrong->adopt(live,fact,42,120,0));
    auto cold=completed();CHECK(cold&&cold->awaiting_owner());
    auto run=cold->adopt(live,fact,42,120,8801);CHECK(run&&run->ready()&&!cold->adopt(live,fact,42,120,8802));
    auto writer=run->prepare(live,fact,1);CHECK(writer&&checkpoint_file::valid_slot(*writer));
    CHECK(!run->enter(writer->c_str(),live,fact)); // capture not yet claimed
    auto rows=run->take(live,fact);CHECK(rows&&rows->members.size()==1&&rows->members.front().state==older);
    CHECK(!run->take(live,fact)&&!run->enter(slot,live,fact));
    CHECK(run->enter(writer->c_str(),live,fact)&&!run->enter(writer->c_str(),live,fact));
    CHECK(checkpoint_file::publish(saves,*writer,header,old_data.data(),old_data.size()));
    // Process-local epoch/generation may repeat at next application start.
    // A distinct local nonce yields a different exclusive native slot.
    auto again=completed();CHECK(again);
    auto contender=again->adopt(live,fact,42,120,8802);CHECK(contender);
    auto other_slot=contender->prepare(live,fact,1);CHECK(other_slot&&*other_slot!=*writer&&checkpoint_file::valid_slot(*other_slot));
    CHECK(checkpoint_file::verify(source_file,header,old_data.data(),old_data.size()));
    CHECK(store.load_checkpoint(profile,*campaign,old_key).members.front().state==older);
    CHECK(store.load_checkpoint(profile,*campaign,new_key).members.front().state==newer);
    auto tamper=completed();CHECK(tamper);
    {std::fstream f(store.checkpoint_file(profile,*campaign,old_key),std::ios::in|std::ios::out|std::ios::binary);
        f.seekg(-1,std::ios::end);char byte{};f.get(byte);f.seekp(-1,std::ios::end);f.put(static_cast<char>(byte^1));}
    CHECK(!tamper->adopt(live,fact,42,120,8803));
    std::cout<<"COLD_SHARED_REJOIN_OK selected stock group, exact new owner, unique exclusive writer, never latest/starter\n";
}

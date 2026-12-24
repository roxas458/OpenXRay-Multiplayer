#include "host_only_rollback.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace hor=host_only_rollback;namespace fs=std::filesystem;
#define CHECK(v) do{if(!(v)){std::cerr<<"host-only rollback failed "<<__LINE__<<": " #v "\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-host-only-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";auto campaign=dropin_local::initialize(transfer);
    CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto marker=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    personal::Store store(root);
    CHECK(store.join(*member,personal::Arrival::first).status==personal::Status::created);
    int server,scene,story,actor;
    hor::Owner owner{&server,&scene,&story,&actor,world,77,level,1,0,0};
    save_world_witness::Ledger ledger;
    auto package=[&](unsigned generation,bool group=true){
        const checkpoint_file::Header header{UINT32_MAX,7,128};const std::string data="actual local native fixture "+std::to_string(generation);
        const auto image=party_disk::capture(header.data(),data.data(),data.size());
        bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),generation};
        const auto m=dropin_local::describe(profile,world,*campaign,base);
        auto sample=std::make_shared<save_world_witness::Sample>();sample->party={world,owner.epoch,level,owner.actor_id,{1}};
        sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});sample->journal={1,0,8,90};sample->object_digest=91;
        const auto proof=ledger.seal(sample,sample->party,*campaign,base,1);
        if(!m||!proof||!dropin_local::publish(transfer,*m,image))throw std::runtime_error("package");
        if(group&&store.seal_checkpoint(profile,*campaign,{base.level,base.receipt,base.byte_count},{{*member,1,personal::starter()}}).status!=personal::Status::created)
            throw std::runtime_error("group");
        return hor::Candidate{*m,*proof,image,transfer};
    };
    hor::Gate gate;
    CHECK(!gate.observe(owner,hor::Life::dead)); // no positive edge
    const auto missing=package(1,false);
    CHECK(!gate.arm(owner,hor::Life::alive,missing));
    CHECK(store.seal_checkpoint(profile,*campaign,{missing.package.base.level,missing.package.base.receipt,missing.package.base.byte_count},
        {{*member,1,personal::starter()}}).status==personal::Status::created);
    CHECK(!gate.arm(owner,hor::Life::alive,missing)); // no retroactive proof after a failed writer generation
    auto saved=package(2);auto mixed=owner;mixed.ready_guests=1;
    CHECK(!gate.arm(mixed,hor::Life::alive,saved));
    CHECK(gate.arm(owner,hor::Life::alive,saved)&&!gate.observe(owner,hor::Life::alive));
    auto death=gate.observe(owner,hor::Life::dead);
    CHECK(death&&death->eligible&&death->base==saved.package.base&&!gate.observe(owner,hor::Life::dead));
    CHECK(!gate.arm(owner,hor::Life::alive,saved)); // consumed checkpoint cannot be re-armed
    auto next=package(3);CHECK(gate.arm(owner,hor::Life::alive,next));
    auto replacement=owner;int other;replacement.story=&other;
    CHECK(!gate.observe(replacement,hor::Life::dead)); // not the actor that was saved/observed
    auto gap=package(4);CHECK(gate.arm(owner,hor::Life::alive,gap));
    CHECK(!gate.observe(owner,hor::Life::unknown)&&!gate.observe(owner,hor::Life::dead));
    auto changed=package(5);CHECK(gate.arm(owner,hor::Life::alive,changed));
    {std::fstream f(transfer/(changed.package.slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('X');}
    death=gate.observe(owner,hor::Life::dead);CHECK(death&&!death->eligible&&!gate.observe(owner,hor::Life::dead));
    auto group=package(6);CHECK(gate.arm(owner,hor::Life::alive,group));
    const auto file=store.checkpoint_file(profile,*campaign,{group.package.base.level,group.package.base.receipt,group.package.base.byte_count});
    {std::fstream f(file,std::ios::in|std::ios::out|std::ios::binary);f.seekg(-1,std::ios::end);char byte{};f.get(byte);f.seekp(-1,std::ios::end);f.put(static_cast<char>(byte^1));}
    death=gate.observe(owner,hor::Life::dead);CHECK(death&&!death->eligible);
    auto fenced=package(7);CHECK(gate.arm(owner,hor::Life::alive,fenced));gate.fence();
    CHECK(!gate.observe(owner,hor::Life::dead)&&!gate.arm(owner,hor::Life::alive,fenced));
    auto wrong=package(8);auto bad=wrong;bad.proof.base.receipt++;
    CHECK(!gate.arm(owner,hor::Life::alive,bad));
    CHECK(gate.arm(owner,hor::Life::alive,wrong));
    CHECK(!gate.observe(mixed,hor::Life::dead)); // ordinary gameplay roster change clears eligibility
    auto replaced=package(9);CHECK(gate.arm(owner,hor::Life::alive,replaced));
    auto newer=package(10); // not armed through the native writer gate yet
    death=gate.observe(owner,hor::Life::dead);CHECK(death&&!death->eligible); // current export superseded
    CHECK(gate.arm(owner,hor::Life::alive,newer));
    auto rewind=owner;rewind.world_epoch+=2;
    CHECK(!gate.observe(rewind,hor::Life::dead)); // epoch/generation fence cannot become a life edge
    auto different=package(11);auto false_proof=different;
    auto wrong_roster=std::make_shared<save_world_witness::Sample>(*different.proof.data);wrong_roster->party.members={1,8};false_proof.proof.data=wrong_roster;
    CHECK(!gate.arm(owner,hor::Life::alive,false_proof)&&gate.arm(owner,hor::Life::alive,different));
    // A perfectly valid private profile with two medkits is not a restorable
    // group for the current single-medkit observer runtime. Recovery must not
    // promise a usable load and then have startup reject that exact same group.
    auto incompatible=package(12,false);auto too_many=personal::starter();too_many.items[2].count=2;
    CHECK(personal::valid(too_many));
    CHECK(store.seal_checkpoint(profile,*campaign,hor::key(incompatible.package),{{*member,1,too_many}}).status==personal::Status::created);
    CHECK(!gate.arm(owner,hor::Life::alive,incompatible));
    std::cout<<"HOST_ONLY_ROLLBACK_OK exact local save bytes, member group, owner life edge, no Ready roster or replay\n";
}

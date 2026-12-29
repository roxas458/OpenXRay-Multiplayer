#include "pending_inventory_startup.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace pi=pending_inventory;
namespace pc=personal_checkpoint_native;
#define CHECK(x) do{if(!(x)){std::cerr<<"private startup line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{1,2},{3,4}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"startup"),wire_version};
    const personal::Guid campaign{5,6};auto player=personal::bind_guest(profile,campaign,{7,8}),wrong=personal::bind_guest(profile,campaign,{9,10});CHECK(player&&wrong);
    const auto level=campaign_level_id(profile.adapter);const dropin_lineage::State lineage{dropin_lineage::Kind::marked,campaign};
    std::array<std::uint32_t,4> image{{UINT32_MAX,7,500,91}};
    pi::LoadedWitness witness;
    const pi::ReaderWorld before{41,0},after{41,1};
    static_assert(pi::follows_group_departure({41,8},{42,9}));
    static_assert(!pi::follows_group_departure({41,8},{41,9})); // old scene
    static_assert(!pi::follows_group_departure({41,8},{40,9})); // unrelated older CLevel
    static_assert(!pi::follows_group_departure({41,8},{43,9})); // intervening scene birth
    static_assert(!pi::follows_group_departure({UINT64_MAX,8},{0,9})); // exhausted scene counter
    static_assert(!pi::follows_group_departure({41,8},{42,8})); // old reader
    static_assert(!pi::follows_group_departure({41,8},{42,10})); // a different intervening load
    static_assert(!pi::follows_group_departure({0,8},{42,9})&&!pi::follows_group_departure({41,8},{0,9}));
    static_assert(!pi::follows_group_departure({41,0},{42,1}));
    static_assert(!pi::follows_group_departure({41,UINT64_MAX},{42,0}));
    static_assert(!pi::follows_group_departure({41,UINT64_MAX-1},{42,UINT64_MAX}));
    static_assert(pi::follows_stock_restore({41,8},{41,9},false)); // QuickLoad
    static_assert(pi::follows_stock_restore({41,8},{42,9},true)); // reconnect
    static_assert(!pi::follows_stock_restore({41,8},{42,9},false));
    static_assert(!pi::follows_stock_restore({41,8},{41,9},true));
    static_assert(!pi::follows_stock_restore({41,8},{41,10},false));
    static_assert(!pi::follows_stock_restore({41,8},{42,10},true));
    static_assert(!pi::follows_stock_restore({41,UINT64_MAX-1},{41,UINT64_MAX},false));
    CHECK(!witness.current(lineage,world,level,2,after));
    const std::string long_name(stock_save_request::max_basename,'q'),too_long(stock_save_request::max_basename+1,'q');
    const auto exact_stock=checkpoint_digest::sha256(image.data(),sizeof(image));
    CHECK(witness.begin(long_name.c_str(),image.data(),sizeof(image),before));
    ++image.back(); // stock reader no longer owns these bytes
    CHECK(checkpoint_digest::sha256(image.data(),sizeof(image))!=exact_stock);
    CHECK(witness.finish(long_name.c_str(),lineage,world,level,2,after)&&witness.current(lineage,world,level,2,after));
    CHECK(witness.current(lineage,world,level,2,after)->stock_image==exact_stock);
    --image.back();
    CHECK(!witness.begin(too_long.c_str(),image.data(),sizeof(image),before));
    CHECK(!witness.begin("world.scop",image.data(),sizeof(image),{0,0}));
    CHECK(witness.begin("world.scop",image.data(),sizeof(image),before)&&!witness.current(lineage,world,level,2,after)); // pre-load is not proof
    CHECK(!witness.finish("different.scop",lineage,world,level,2,after));
    CHECK(!witness.current(lineage,world,level,2,after));
    // Same actor ID/world after an unrelated scene or without exactly the
    // original reader's next stock completion cannot become a loaded group.
    CHECK(witness.begin("world.scop",image.data(),sizeof(image),before));
    CHECK(!witness.finish("world.scop",lineage,world,level,2,{42,1}));
    CHECK(!witness.current(lineage,world,level,2,after));
    CHECK(witness.begin("world.scop",image.data(),sizeof(image),before));
    CHECK(!witness.finish("world.scop",lineage,world,level,2,before));
    CHECK(witness.begin("world.scop",image.data(),sizeof(image),before));
    CHECK(!witness.finish("world.scop",lineage,world,level,2,{41,2}));
    CHECK(witness.begin("world.scop",image.data(),sizeof(image),before));
    CHECK(witness.finish("world.scop",lineage,world,level,2,after));
    CHECK(!witness.current({dropin_lineage::Kind::marked,{1,2}},world,level,2,after));
    CHECK(!witness.current(lineage,{{11,12},{31,32}},level,2,after)&&!witness.current(lineage,world,level,3,after));
    CHECK(!witness.current(lineage,world,level,2,{42,1})&&!witness.current(lineage,world,level,2,{41,2}));
    auto loaded=witness.current(lineage,world,level,2,after);CHECK(loaded&&loaded->reader==after&&loaded->key.receipt==checkpoint_file::fingerprint(image.data(),sizeof(image)));
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("oxrmp-private-startup-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    // Registration failure is not legacy success, even before a capture hook
    // was installed. No private startup barrier can disappear at save begin.
    pc::Gate gate;gate.begin(true);CHECK(!gate.seal(dir,profile,campaign,loaded->key,true));gate.finish(false);
    gate.begin();CHECK(gate.seal(dir,profile,campaign,loaded->key,true)); // legacy only without required private mode
    CHECK(pi::capture_startup(pi::Approval::first,true,std::nullopt,std::nullopt).state==pc::CaptureState::unused);
    // Returning before I must not allow the old no-provider bypass; missing
    // exact group even on an otherwise valid native source does not mint gear.
    CHECK(pi::capture_startup(pi::Approval::returning,true,std::nullopt,std::nullopt).state==pc::CaptureState::blocked);
    pi::StartupSource source{profile,campaign,loaded->key,*player,dir};
    CHECK(pi::capture_startup(pi::Approval::returning,true,source,std::nullopt).state==pc::CaptureState::blocked);
    CHECK(pi::capture_startup(pi::Approval::first,true,source,std::nullopt).state==pc::CaptureState::unused);
    auto one=store.join(*player,personal::Arrival::first);CHECK(one.status==personal::Status::created&&one.record);
    CHECK(pi::capture_startup(pi::Approval::first,false,source,std::nullopt).state==pc::CaptureState::blocked);
    CHECK(store.seal_checkpoint(profile,campaign,loaded->key,{{*player,one.record->revision,one.record->state}}).status==personal::Status::created);
    const auto captured=pi::capture_startup(pi::Approval::returning,false,source,std::nullopt);
    CHECK(captured.state==pc::CaptureState::captured&&captured.members.size()==1&&captured.members[0].state==one.record->state);
    CHECK(pi::capture_startup(pi::Approval::returning,false,source,*wrong).state==pc::CaptureState::blocked);
    auto mismatched=source;mismatched.key.receipt++;
    CHECK(pi::capture_startup(pi::Approval::returning,false,mismatched,std::nullopt).state==pc::CaptureState::blocked);
    CHECK(pi::capture_startup(pi::Approval::first,false,mismatched,std::nullopt).state==pc::CaptureState::blocked);
    witness.clear();CHECK(!witness.current(lineage,world,level,2,after)); // published/new level cannot fallback to old load
    std::cout<<"private startup: verified native load, exact offline group, first namespace and returning fail closed passed\n";
}

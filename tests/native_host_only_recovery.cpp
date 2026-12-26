// Real pinned CoP CMemoryWriter, RTC compression and stock IReader validation.
// This controlled fixture has no retail ALife, scripts, live actor or stock restart.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/Compression/rt_compressor.h"
#include "xrServerEntities/alife_space.h"
#include "xrServerEntities/xrMessages.h"
#include "xrScriptEngine/xrScriptEngine.hpp"
#include "xrScriptEngine/ScriptExporter.hpp"
#include "xrGame/saved_game_wrapper.h"
#include "host_only_recovery.hpp"
#include "host_only_auto_fixture.hpp"
#include "pending_inventory_startup.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
namespace fs=std::filesystem;namespace hor=host_only_rollback;
#define CHECK(x) do{if(!(x)){std::cerr<<"native host recovery failed "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(int argc,char** argv){
    static_assert(ALIFE_VERSION==7 && M_SPAWN==1 && M_UPDATE==0);
    Memory._initialize();struct MemoryCleanup{~MemoryCleanup(){Memory._destroy();}} memory_cleanup;
    const auto root=fs::temp_directory_path()/("oxrmp-host-only-native-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer",saves=root/"saves";
    CHECK(dropin_local::io::make_private_leaf(saves));
    const auto campaign=dropin_local::initialize(transfer);CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto member_marker=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(member_marker.begin(),member_marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto level=campaign_level_id(profile.adapter);const auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    personal::Store store(root);CHECK(store.join(*member,personal::Arrival::first).status==personal::Status::created);
    const bool managed_case=argc==2&&std::string_view(argv[1])=="--managed-edge";
    CMemoryWriter w;
    w.open_chunk(ALIFE_CHUNK_DATA);w.w_u32(ALIFE_VERSION);w.close_chunk();
    w.open_chunk(GAME_TIME_CHUNK_DATA);const u32 time_pos=w.tell();w.w_u64(0x0123456789abcdefULL);w.w_float(12.0f);w.w_float(10.0f);w.close_chunk();
    w.open_chunk(SPAWN_CHUNK_DATA);w.open_chunk(0);w.w_stringZ("all");w.w(world.spawn.data(),sizeof(world.spawn));
    w.close_chunk();w.open_chunk(1);w.w_u32(0);w.close_chunk();w.close_chunk();
    w.open_chunk(OBJECT_CHUNK_DATA);w.w_u32(1);w.w_u16(8);w.w_u16(M_SPAWN);w.w_stringZ("actor");w.w_u16(2);w.w_u16(M_UPDATE);w.close_chunk();
    w.open_chunk(REGISTRY_CHUNK_DATA);w.w_u32(0);w.close_chunk();
    auto lineage=dropin_lineage::encode(*campaign);w.w_chunk(dropin_lineage::tag,lineage.data(),lineage.size());
    const auto facts=host_save_baseline::inspect(w.pointer(),w.size());CHECK(facts&&facts->objects==1&&facts->lineage==*campaign&&facts->spawn==world.spawn);
    const auto n=static_cast<u32>(w.size());std::vector<std::uint8_t> compressed(rtc_csize(n));rtc_initialize();
    const auto size=rtc_compress(compressed.data(),compressed.size(),w.pointer(),n);CHECK(size&&size<=compressed.size());
    const checkpoint_file::Header h{u32(-1),ALIFE_VERSION,n};
    const auto image=party_disk::capture(h.data(),compressed.data(),size);CHECK(image);
    int server,scene,story,actor;hor::Owner owner{&server,&scene,&story,&actor,world,77,level,1,0,0};
    bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),1};
    const auto m=dropin_local::describe(profile,world,*campaign,base);CHECK(m&&dropin_local::publish(transfer,*m,image));
    auto personal_state=managed_case?personal::managed_starter():personal::starter();
    if(managed_case)personal_state.money=321;
    CHECK(store.seal_checkpoint(profile,*campaign,{level,image->receipt,image->bytes.size()},{{*member,1,personal_state}}).status==personal::Status::created);
    save_world_witness::Ledger ledger;auto sample=std::make_shared<save_world_witness::Sample>();
    sample->party={world,owner.epoch,level,owner.actor_id,{1}};sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});
    sample->journal={1,0,8,90};sample->object_digest=91;auto proof=ledger.seal(sample,sample->party,*campaign,base,facts->objects);CHECK(proof);
    hor::Gate gate;hor::Recovery restore;
    CHECK(gate.arm(owner,hor::Life::alive,{*m,*proof,image,transfer,managed_case}));
    const auto story_life=managed_case?hor::Life::alive:hor::Life::dead;
    if(managed_case){
        // Native RTC, exact stock reader and post-load witness below are real;
        // the managed body samples in THIS isolated writer fixture are not.
        hor::ManagedLife health;lifetime::Owner role,body;
        native_guest_role::Scope exact{{11,owner.epoch,3,7},99,owner.world_epoch,3,4,{8,9,10,member->player()}};
        native_guest_role::Frame ack{native_guest_role::Op::acknowledge,exact,4,{17,30}};
        CHECK(!health.observe(base,*member,world,exact,17,role.mark(),body.mark(),ack,31,true,1.f));
        auto edge=health.observe(base,*member,world,exact,17,role.mark(),body.mark(),ack,32,false,0.f);
        CHECK(edge&&gate.confirm_managed(owner,story_life,*edge));
    }else{
        const auto death=gate.observe(owner,hor::Life::dead);CHECK(death&&death->eligible);
    }
    auto confirmed=gate.take_death();CHECK(confirmed&&restore.offer(std::move(*confirmed)));
    const hor::Context live{owner,profile,transfer,managed_case};
    const bool auto_case=argc==2&&std::string_view(argv[1])=="--auto-fixture";
    hor::AutoFixture automatic(auto_case,std::getenv("OXRMP_DEV_FIXTURE_HOST_AUTO_RECOVERY"));
    CHECK(automatic.enabled()==auto_case);
    std::optional<hor::Command> command;std::uint64_t authorization_time=101;
    if(auto_case){
        CHECK(automatic.arm(restore,live,hor::Life::dead,100)&&fs::is_empty(saves));
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,111,3099)&&fs::is_empty(saves));
        command=automatic.poll(restore,live,hor::Life::dead,saves,111,3100);authorization_time=3101;
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,112,3101));
    }else command=restore.prepare(live,story_life,saves,111,100);
    CHECK(command&&restore.authorize(live,story_life,command->slot,111,authorization_time));
    auto pin=restore.loading(command->slot.c_str());CHECK(pin==image);
    IReader r(const_cast<std::uint8_t*>(pin->bytes.data()),pin->bytes.size());
    CHECK(CSavedGameWrapper::valid_saved_game(r)); // exact stock reader consumes the first two header fields
    CHECK(restore.input(command->slot.c_str(),r.begin(),r.length(),true));
    pending_inventory::LoadedWitness witness;CHECK(witness.begin(command->slot.c_str(),r.begin(),r.length(),{9,3}));
    const auto source_count=r.r_u32();CHECK(source_count==n);
    std::vector<std::uint8_t> raw(source_count);
    CHECK(rtc_decompress(raw.data(),source_count,r.pointer(),r.length()-3*sizeof(u32))==source_count&&!std::memcmp(raw.data(),w.pointer(),n));
    auto label=dropin_lineage::inspect(raw.data(),raw.size());CHECK(label.kind==dropin_lineage::Kind::marked&&label.id==*campaign);
    // The following graph/world and replacement actor facts are a fixture, not
    // a real stock ALife restart. Production gets them only after native load.
    CHECK(witness.finish(command->slot.c_str(),label,world,level,owner.actor_id,{9,4}));
    auto stock=witness.current(label,world,level,owner.actor_id,{9,4});CHECK(stock);
    CHECK(restore.stock_loaded(command->slot.c_str(),pin,{stock->world,stock->campaign,stock->key,stock->actor}));
    CHECK(restore.event_ended(111));
    int restored_story,restored_actor;auto replacement=live;replacement.owner.story=&restored_story;replacement.owner.actor=&restored_actor;replacement.owner.world_epoch=0;
    CHECK(restore.finish(replacement,hor::Life::alive));
    if(managed_case){
        auto resume=restore.take_resume();CHECK(resume&&!restore.take_resume());
        replacement.owner.world_epoch=3;
        const hor::StockFacts source{stock->world,stock->campaign,stock->key,stock->actor};
        CHECK(resume->current(replacement,source));
        auto slot=resume->prepare(replacement,source,2);
        CHECK(slot&&resume->enter(slot->c_str(),replacement,source)&&!resume->enter(slot->c_str(),replacement,source));
        // A second actual stock CMemoryWriter/RTC/file output, with a new
        // engine time and no guest profile/stock inventory in its byte stream.
        // The freshly witnessed live graph remains a cold fixture.
        CMemoryWriter second;second.w(w.pointer(),n);second.seek(time_pos);second.w_u64(0x0123456789abcdf0ULL);
        second.seek(n);
        const auto nextFacts=host_save_baseline::inspect(second.pointer(),n);
        CHECK(nextFacts&&nextFacts->lineage==*campaign&&nextFacts->game_time!=facts->game_time);
        std::vector<std::uint8_t> second_compressed(rtc_csize(n));
        const auto second_size=rtc_compress(second_compressed.data(),second_compressed.size(),second.pointer(),n);
        CHECK(second_size&&second_size<=second_compressed.size());
        const auto fresh=party_disk::capture(h.data(),second_compressed.data(),second_size);
        CHECK(fresh&&fresh->receipt!=pin->receipt);
        CHECK(checkpoint_file::publish(saves,*slot,h,second_compressed.data(),second_size));
        CHECK(!checkpoint_file::publish(saves,*slot,h,compressed.data(),size));
        const auto group=pending_inventory::capture_startup(pending_inventory::Approval::returning,false,
            pending_inventory::StartupSource{profile,*campaign,source.key,*member,root},{},true);
        CHECK(group.state==personal_checkpoint_native::CaptureState::captured&&group.members.size()==1&&group.members.front().state==personal_state);
        const personal::CheckpointKey fresh_key{level,fresh->receipt,fresh->bytes.size()};
        CHECK(store.seal_checkpoint(profile,*campaign,fresh_key,group.members).status==personal::Status::created);
        bootstrap::BaselineId fresh_id{owner.epoch,level,fresh->receipt,fresh->bytes.size(),2};
        const auto new_manifest=dropin_local::describe(profile,world,*campaign,fresh_id);
        CHECK(new_manifest&&dropin_local::publish(transfer,*new_manifest,fresh));
        CHECK(!resume->current(replacement,source)); // latest native export is the new image, never retry old witness
        const auto rejoin=pending_inventory::prepare(store,profile,*campaign,fresh_key,*member,pending_inventory::Approval::returning,[]{return true;},true);
        CHECK(rejoin&&rejoin->size()==1&&rejoin->front().state==personal_state);
        auto loaded_new=dropin_local::read(transfer,profile,fresh_id);CHECK(loaded_new&&dropin_local::same(*loaded_new,*new_manifest));
        std::puts("NATIVE_REJOIN_EXPORT_OK fresh RTC/stock byte publication, one-shot writer, separate durable returning group");
    }
    std::puts(managed_case?"NATIVE_MANAGED_RECOVERY_OK living host, checked stock RTC/IReader/lineage, controlled guest terminal edge; no retail restart":auto_case?"NATIVE_HOST_ONLY_AUTO_FIXTURE_OK bounded timer with native writer/RTC/IReader, controlled graph/actor observations, no retail restart":
        "NATIVE_HOST_ONLY_RECOVERY_OK stock CMemoryWriter/RTC/IReader header and exact bytes+lineage; graph/actor facts are controlled fixtures; no retail restart");
}

// Pinned xrCore writer, reader and rtc compression, with stock CoP constants.
// Explicit object packet fixture: not retail objects, script state or a guest load.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/Compression/rt_compressor.h"
#include "xrServerEntities/alife_space.h"
#include "xrServerEntities/xrMessages.h"
#include "host_save_baseline.hpp"
#include "dropin_local_package.hpp"
#include <chrono>
#include <cstdio>
namespace fs=std::filesystem;
using namespace oxrmp;
int main(){
    static_assert(ALIFE_VERSION==7 && M_SPAWN==1 && M_UPDATE==0);
    using namespace host_save_baseline;
    const auto dir=fs::temp_directory_path()/("oxrmp-native-baseline-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(dir);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
    const auto trusted=dir/"shared", guest=dir/"guest", saves=dir/"host";
    fs::create_directory(guest);fs::create_directory(saves);
    const auto campaign=dropin_local::initialize(trusted);if(!campaign||!dropin_local::claim(trusted,*campaign))return 8;
    CMemoryWriter w;
    const auto raw_guid=party_profile::Guid{0xfedcba9876543210ULL,0x76543210abcdef98ULL};
    w.open_chunk(ALIFE_CHUNK_DATA);w.w_u32(ALIFE_VERSION);w.close_chunk();
    w.open_chunk(GAME_TIME_CHUNK_DATA);w.w_u64(0x0123456789abcdefULL);w.w_float(12.0f);w.w_float(10.0f);w.close_chunk();
    w.open_chunk(SPAWN_CHUNK_DATA);w.open_chunk(0);w.w_stringZ("all");w.w(raw_guid.data(),sizeof(raw_guid));
    w.close_chunk();w.open_chunk(1);w.w_u32(0);w.close_chunk();w.close_chunk();
    w.open_chunk(OBJECT_CHUNK_DATA);const auto object_count=w.tell();w.w_u32(u32(-1));
    for(unsigned i=0;i<2;++i){
        w.w_u16(8);w.w_u16(M_SPAWN);w.w_stringZ("actor");w.w_u16(2);w.w_u16(M_UPDATE);
    }
    const auto end=w.tell();w.seek(object_count);w.w_u32(2);w.seek(end);w.close_chunk();
    w.open_chunk(REGISTRY_CHUNK_DATA);w.w_u32(0);w.close_chunk();
    auto lineage=dropin_lineage::encode(*campaign);
    w.w_chunk(dropin_lineage::tag,lineage.data(),lineage.size());
    const auto facts=inspect(w.pointer(),w.size());
    if(!facts||facts->lineage!=*campaign||facts->spawn!=raw_guid||facts->game_time!=0x0123456789abcdefULL||facts->objects!=2)return 1;
    const auto n=static_cast<u32>(w.size());std::vector<std::uint8_t> compressed(rtc_csize(n));rtc_initialize();
    auto size=rtc_compress(compressed.data(),compressed.size(),w.pointer(),n);
    if(!size||size>compressed.size())return 2;
    const checkpoint_file::Header h{u32(-1),ALIFE_VERSION,n};
    auto image=party_disk::capture(h.data(),compressed.data(),size);if(!image)return 3;
    const party_profile::World world{raw_guid,{77,88}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"native"),wire_version};
    Context host{world,101,campaign_level_id(profile.adapter)};Stage stage;if(!stage.remember(host,6,*facts,image))return 4;
    if(!stage.prepare(host,2211,saves)||!stage.prepare(host,2211,saves))return 5;
    std::optional<dropin_local::Staged> staged;
    if(!stage.publish_local(host,[&](const Metadata& meta,const party_disk::Pinned& blob){
        const bootstrap::BaselineId base{meta.epoch,meta.level,meta.receipt,meta.byte_count,meta.generation};
        const auto m=dropin_local::describe(profile,world,*campaign,base);
        if(!m||!dropin_local::publish(trusted,*m,blob))return false;
        const auto current=dropin_local::read(trusted,profile,base);
        if(!current||current->campaign!=*campaign)return false;
        staged=dropin_local::stage(trusted,guest,*current,421);return bool(staged);
    })||!dropin_local::matches(guest,*staged)||staged->image->bytes!=image->bytes||fs::exists(guest/(staged->slot+".scop")))return 9;
    // The test decompresses only its own known-good generated payload; production
    // baseline preparation never decompresses any save or opens a peer path.
    std::vector<std::uint8_t> original(n);
    if(rtc_decompress(original.data(),n,compressed.data(),size)!=n||std::memcmp(original.data(),w.pointer(),n))return 6;
    IReader r(original.data(),n);if(r.find_chunk(OBJECT_CHUNK_DATA)!=end-object_count||r.r_u32()!=2)return 7;
    const auto observed=dropin_lineage::inspect(r.begin(),r.length());if(observed.kind!=dropin_lineage::Kind::marked||observed.id!=*campaign)return 10;
    std::puts("native CoP writer + rtc, exact lineage/host offer and private guest staging; no guest stock load");
}

// Exercise the real pinned xrCore CoP writer + RTC compressor, native baseline
// disk verification, the actual host bridge, and a real remote ENet endpoint.
// This is a typed stock-layout fixture, not a retail save or a running CActor.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/Compression/rt_compressor.h"
#include "xrServerEntities/alife_space.h"
#include "xrServerEntities/xrMessages.h"
#include "host_save_baseline.hpp"
#include "bridge.hpp"
#include "ordinary_load.hpp"
#include "menu_session.hpp"
#include "environment_transport.hpp"
#include "dropin_authority_transport.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
namespace fs=std::filesystem;
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"native-bridge-preflight "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    static_assert(ALIFE_VERSION==7&&M_SPAWN==1&&M_UPDATE==0);
    using namespace host_save_baseline;
    const auto dir=fs::temp_directory_path()/("oxrmp-native-bridge-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(dir))return 1;
    struct Cleanup{fs::path d;~Cleanup(){native::stop();std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_MANIFEST","local-real-session")&&!_putenv_s("OXRMP_LOCAL_DROPIN","1")&&!_putenv_s("OXRMP_LOCAL_DROPIN_DIR",dir.string().c_str()));
#else
    CHECK(!setenv("OXRMP_MANIFEST","local-real-session",1)&&!setenv("OXRMP_LOCAL_DROPIN","1",1)&&!setenv("OXRMP_LOCAL_DROPIN_DIR",dir.string().c_str(),1));
#endif
    const party_profile::World world{{51,52},{61,62}};const party_profile::Guid campaign{71,72};
    Profile z{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-real-session"),wire_version};
    std::uint16_t port=38300;Endpoint finder;
    while(port<38400&&!finder.listen(port,z))++port;
    CHECK(port<38400);finder.close();
    menu_session::Settings config;config.shared_campaign=true;config.role=menu_session::Role::host;config.port=port;menu_session::select(config);
    const float pos[]{0.f,0.f,0.f},look[]{0.f,0.f,1.f};
    auto tick=[&]{native::tick([](const char*){},"zaton",pos,look,0,1,Motion::idle,Direction::forward,false,"actors/test",{},1.f,{},world);};
    tick();CHECK(native::is_host()&&native::shared_campaign()&&native::connection_epoch());
    CHECK(native::campaign_manifest()==z.manifest);
    CMemoryWriter w;
    w.open_chunk(ALIFE_CHUNK_DATA);w.w_u32(ALIFE_VERSION);w.close_chunk();
    w.open_chunk(SPAWN_CHUNK_DATA);w.open_chunk(0);w.w_stringZ("all");w.w(world.spawn.data(),sizeof(world.spawn));w.close_chunk();
    w.open_chunk(1);w.w_u32(0);w.close_chunk();w.close_chunk();
    w.open_chunk(GAME_TIME_CHUNK_DATA);w.w_u64(122000);w.w_float(12.f);w.w_float(10.f);w.close_chunk();
    w.open_chunk(OBJECT_CHUNK_DATA);w.w_u32(1);w.w_u16(8);w.w_u16(M_SPAWN);w.w_stringZ("actor");w.w_u16(2);w.w_u16(M_UPDATE);w.close_chunk();
    w.open_chunk(REGISTRY_CHUNK_DATA);w.w_u32(0);w.close_chunk();
    const auto data=inspect(w.pointer(),w.size());CHECK(data&&data->spawn==world.spawn);
    const auto n=static_cast<u32>(w.size());std::vector<std::uint8_t> compressed(rtc_csize(n));rtc_initialize();
    const auto nc=rtc_compress(compressed.data(),compressed.size(),w.pointer(),n);CHECK(nc&&nc<=compressed.size());
    const checkpoint_file::Header hd{u32(-1),ALIFE_VERSION,n};
    auto image=party_disk::capture(hd.data(),compressed.data(),nc);CHECK(image);
    Context context{world,native::connection_epoch(),native::campaign_level()};Stage stage;
    CHECK(stage.remember(context,1,*data,image));auto saved=stage.prepare(context,3001,dir);CHECK(saved);
    bootstrap::BaselineId base{saved->epoch,saved->level,saved->receipt,saved->byte_count,saved->generation};
    EnvironmentState sky;sky.level=context.level;sky.revision=1;sky.cycle="mist";sky.frame_key={22,29};
    CHECK(native::observe_environment(sky)&&native::publish_agent_scan(true,{})&&native::observe_journal({}));
    Endpoint guest;auto installed=z;installed.adapter="openxray16:jupiter";CHECK(guest.connect_dropin(port,installed));
    auto wait=[&](auto pred){auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        do{tick();guest.poll();if(pred())return true;std::this_thread::sleep_for(std::chrono::milliseconds(1));}while(std::chrono::steady_clock::now()<end);
        return false;
    };
    native::stage_dropin_base(z,campaign,base);
    const auto publication=native::canonical_journal_scope();CHECK(publication&&native::observe_canonical_journal(*publication,{}));
    CHECK(wait([&]{return guest.dropin_snapshot_complete();}));auto offer=guest.dropin_offer();
    CHECK(offer&&offer->base==base&&offer->campaign==campaign&&offer->basis==bootstrap::Basis::live_after_save);
    CHECK(!guest.ready()&&!guest.is_ready()&&native::visible().empty());
    native::ordinary_load_begin();CHECK(wait([&]{return !guest.dropin_offer();})&&!guest.is_ready());
    // A client process launched specifically for local preflight must not
    // silently enter an unrelated ordinary host when a local actor ticks.
    native::stop();guest.close();Endpoint ordinary;CHECK(ordinary.listen(port,z)&&ordinary.ready());
    config.role=menu_session::Role::client;menu_session::select(config);
    const auto until=std::chrono::steady_clock::now()+std::chrono::milliseconds(400);
    do{tick();ordinary.poll();CHECK(!native::session_ready()&&ordinary.sync_members().empty());
       std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }while(std::chrono::steady_clock::now()<until);
    std::cout<<"xrCore RTC native fixture -> verified immutable save -> verified canonical host observation -> ENet menu preflight; stock reload fences it, guest never admitted\n";
}

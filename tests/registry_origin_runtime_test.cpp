// The real same-PC file/reader/epoch/lifetime state machine. Only the object
// descriptors and the point where stock signals "actor registered" are fixtures.
#include "registry_origin_runtime.inc"
#include <chrono>
#include <cstdio>
namespace fs=std::filesystem;
using namespace oxrmp;
namespace o=oxrmp::origin;
namespace d=oxrmp::origin::detail;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"origin lifecycle line %d: %s\n",__LINE__,#v);return 1;}}while(false)
int main(){
#ifdef _WIN32
    _putenv_s("OXRMP_LOCAL_DROPIN","1");
#else
    setenv("OXRMP_LOCAL_DROPIN","1",1);
#endif
    const auto temp=fs::temp_directory_path()/("oxrmp-origin-life-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(temp);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{temp};
    const auto store=temp/"campaign",guest=temp/"saves";fs::create_directory(guest);
    auto guid=dropin_local::initialize(store);CHECK(guid&&dropin_local::claim(store,*guid));
    party_profile::World world{{11,12},{13,14}};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    const checkpoint_file::Header head{UINT32_MAX,7,128};std::string bytes="serialized-registry-fixture";
    auto image=party_disk::capture(head.data(),bytes.data(),bytes.size());CHECK(image);
    const bootstrap::BaselineId base{21,campaign_level_id(profile.adapter),image->receipt,image->bytes.size(),5};
    auto m=dropin_local::describe(profile,world,*guid,base);CHECK(m);
    const registry_origin::Scope scope{world,*guid,base};
    int host_registry{},guest_registry{};
    const registry_origin::Row wolf{2,24,5,AgentKind::mutant,101,"dog_weak"};
    const registry_origin::Row other{3,42,5,AgentKind::mutant,101,"dog_weak"};
    auto scan=[&](void* reg,d::Phase p,bool partial=false){
        d::start(reg,p);
        d::append(reg,0,1,p,[]{return std::optional<registry_origin::Row>{};}); // canonical actor is skipped
        d::append(reg,24,2,p,[&]{return wolf;});
        if(!partial)d::append(reg,42,3,p,[&]{return other;});
        d::finish(reg,3,p);
    };
    auto bind=[&](std::uint16_t id){return d::scene(scope,id,AgentKind::mutant,101,"dog_weak");};
    CHECK(!o::current_scope());
    {
        o::WriterPass w(true);scan(&host_registry,d::Phase::writer);
        CHECK(!o::writer_verified(world,base.epoch,base.level,base.generation,base.receipt,base.byte_count,4));
        CHECK(o::writer_verified(world,base.epoch,base.level,base.generation,base.receipt,base.byte_count,3));
    }
    CHECK(!bind(24));auto wrongbase=base;++wrongbase.generation;
    CHECK(!o::capture_verified(profile,world,*guid,wrongbase));
    CHECK(dropin_local::publish(store,*m,image));CHECK(o::capture_verified(profile,world,*guid,base));
    auto host=bind(24);CHECK(host&&bind(42));CHECK(!bind(0));
    o::removed(&guest_registry,24);CHECK(bind(24));o::removed(&host_registry,24);CHECK(!bind(24)&&bind(42));
    o::native_load_fence();CHECK(!o::current_scope());
    auto staged=dropin_local::stage(store,guest,*m,100);CHECK(staged&&!bind(24));
    auto read=[&]{o::load_input(image->bytes.data(),image->bytes.size());o::native_load_fence();};
    {
        o::ImportObservation imp(guest,*staged);
        scan(&guest_registry,d::Phase::import);o::stock_load_completed();CHECK(!bind(24)); // no actual reader
    }
    {
        o::ImportObservation imp(guest,*staged);
        auto different=image->bytes;different.back()^=1;
        o::load_input(different.data(),different.size());scan(&guest_registry,d::Phase::import);
        o::stock_load_completed();CHECK(!bind(24)); // same size, different bytes
    }
    {
        o::ImportObservation imp(guest,*staged);read();scan(&guest_registry,d::Phase::import,true);
        o::stock_load_completed();CHECK(!bind(24));
    }
    {
        o::ImportObservation imp(guest,*staged);read();scan(&guest_registry,d::Phase::import);
        CHECK(!bind(24)); // must wait for stock actor registration / final completion
        o::stock_load_completed();CHECK(bind(24)&&same_origin(*host,*bind(24)));
    }
    CHECK(bind(24)&&bind(42));auto foreign=scope;++foreign.campaign[0];
    CHECK(!d::scene(foreign,24,AgentKind::mutant,101,"dog_weak"));
    o::scene_gone(24);CHECK(!bind(24)&&bind(42));o::registry_gone(&guest_registry);CHECK(!bind(42));
    {
        o::ImportObservation imp(guest,*staged);read();scan(&guest_registry,d::Phase::import);
        o::invalidate();o::stock_load_completed();CHECK(!bind(24));
    }
    std::puts("native provenance callbacks: exact writer+export, staged bytes vs actual reader, full scan/actor fence, scoped object withdrawal");
}

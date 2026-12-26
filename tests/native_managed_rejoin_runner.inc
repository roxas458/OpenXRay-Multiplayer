#include "managed_rejoin.hpp"
#include "dropin_menu_flow.hpp"
#include "menu_session.hpp"
#include <iostream>
#include <chrono>
// Compiles the real native title-owner coordinator with controlled stock
// frontend/asset/transport observations. File metadata and group storage
// are actual production local files; no retail renderer or native spawn.
using namespace oxrmp;
namespace test {
std::uint64_t clock_ms=1000;
unsigned probes{},file_checks{},asset_checks{},queues{},queue_attempts{};
bool bytes_ready=false,assets_ready=false,map_ready=true,queue_ready=true;
std::optional<bootstrap::Offer> current_offer;
std::string queued_level;
}
namespace oxrmp::menu_session {
Settings effective()noexcept{Settings cfg;cfg.role=Role::client;cfg.shared_campaign=true;return cfg;}
}
namespace oxrmp::static_surface {
struct FakeLevel{} old_level;
FakeLevel* loading=nullptr;FakeLevel* g_pGameLevel=nullptr;
bool disconnect_requested=false;
std::optional<int> pending;
struct Events{bool Peek(const char*)const{return false;}};
struct EngineType{Events Event;} Engine;
struct Persistent{bool IsMainMenuActive()const{return true;}} persistent;
Persistent* g_pGamePersistent=&persistent;
struct DeviceType{bool b_is_Ready=true;} Device;
inline bool native_auto_rejoin_requested(){return true;}
inline void Msg(const char*){}
struct RendererLease{static bool available(){return true;}};
class Ticket{
    bootstrap::Offer live_;
public:
    explicit Ticket(bootstrap::Offer live):live_(std::move(live)){}
    party_profile::World world()const{return {{11,12},{15,16}};}
    const bootstrap::Offer& offer()const{return live_;}
    bool authorize_rejoin(managed_rejoin::Retry& retry,const dropin_local::Manifest& expected,std::uint64_t now){
        return retry.source()&&managed_rejoin::durable_returning(*retry.source(),expected)&&retry.reserve_queue(expected,live_,now);
    }
};
}
namespace oxrmp::remote_entry{
enum class Assets{missing,present};
Assets inspect_mounted(const std::string&){return test::map_ready?Assets::present:Assets::missing;}
}
namespace oxrmp::world_asset{
struct Match {bool current(const party_profile::World&,const void*)const{return true;}};
struct Job{
    std::uint64_t start(const party_profile::World&){return ++test::asset_checks;}
    std::optional<bool> result(std::uint64_t token,std::optional<Match>* match){
        if(token!=test::asset_checks)return false;
        if(!test::assets_ready)return {};
        *match=Match{};return true;
    }
};
Job& archive_job(){static Job j;return j;}
}
namespace oxrmp::dropin_menu{
std::uint64_t time_ms(){return test::clock_ms;}
class Probe{
    std::optional<dropin_local::Manifest> required_;
    std::unique_ptr<static_surface::Ticket> checked_;
public:
    using Ticket=bootstrap::Offer;
    void require_candidate(const dropin_local::Manifest& m){required_=m;}
    void clear_requirement(){required_.reset();}
    void forget_surface(){checked_.reset();}
    Result begin(std::uint16_t port){
        if(port!=29860||!required_)return Result::changed;
        ++test::probes;return Result::connecting;
    }
    void stop(){}
    bool poll(){return true;}
    std::optional<Ticket> current()const{return test::current_offer;}
    bool same(const Ticket& a,const Ticket& b)const{return bootstrap::same(a,b);}
    bool match(const Ticket& t){return required_&&required_->base==t.base&&required_->target.adapter==t.target.adapter;}
    bool complete()const{return true;}
    bool verify(const Ticket& t){if(!match(t))return false;++test::file_checks;return true;}
    std::optional<bool> verified(){
        if(!test::bytes_ready)return {};
        if(!test::current_offer||!match(*test::current_offer))return false;
        checked_=std::make_unique<static_surface::Ticket>(*test::current_offer);return true;
    }
    bool surface_current(){return checked_&&test::current_offer&&bootstrap::same(checked_->offer(),*test::current_offer);}
    std::string observed_level()const{return required_->target.adapter.substr(11);}
    party_profile::World observed_world()const{return required_->world;}
    std::unique_ptr<static_surface::Ticket> take_surface(){return std::move(checked_);}
};
}
namespace oxrmp::static_surface {
bool queue(std::unique_ptr<Ticket> ticket,const world_asset::Match&){
    if(!ticket)return false;
    ++test::queue_attempts;if(!test::queue_ready)return false; // no pending scene/event
    ++test::queues;test::queued_level=ticket->offer().target.adapter;return true;
}
/*NATIVE_RUNNER*/
}
using namespace oxrmp::static_surface;
#define CHECK(b) do{if(!(b)){std::cerr<<"native rejoin runner line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("oxrmp-rejoin-runner-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{root};
    const auto dir=root/"transfer";
#ifdef _WIN32
    CHECK(!_putenv_s("OXRMP_LOCAL_DROPIN","1")&&!_putenv_s("OXRMP_ADDRESS","127.0.0.1")&&!_wputenv_s(L"OXRMP_LOCAL_DROPIN_DIR",dir.c_str()));
#else
    CHECK(!setenv("OXRMP_LOCAL_DROPIN","1",1)&&!setenv("OXRMP_ADDRESS","127.0.0.1",1)&&!setenv("OXRMP_LOCAL_DROPIN_DIR",dir.c_str(),1));
#endif
    const auto campaign=dropin_local::initialize(dir);CHECK(campaign&&dropin_local::claim(dir,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto member_text=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(member_text.begin(),member_text.end())));
    const party_profile::World world{{11,12},{15,16}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto member=dropin_member::configured_binding(profile,*campaign);CHECK(member);
    const personal::Store store(root);const auto joined=store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies);
    CHECK(joined.status==personal::Status::created&&joined.record);
    auto saved=joined.record->state;saved.wounds=managed_wound::Snapshot{};
    saved.metabolism=managed_metabolism::capture(.65f,.002f,.7f,.9f);CHECK(saved.metabolism);
    auto publish=[&](Profile p,std::uint64_t epoch,std::uint32_t gen){
        const checkpoint_file::Header header{UINT32_MAX,7,90};
        const auto text=std::to_string(epoch)+":"+std::to_string(gen);
        const auto bytes=party_disk::capture(header.data(),text.data(),text.size());
        const auto m=*dropin_local::describe(p,world,*campaign,{epoch,campaign_level_id(p.adapter),bytes->receipt,bytes->bytes.size(),gen});
        if(store.seal_checkpoint(p,*campaign,{m.base.level,m.base.receipt,m.base.byte_count},{{*member,joined.record->revision,saved}}).status!=personal::Status::created||
           !dropin_local::publish(dir,m,bytes))throw std::runtime_error("publish");
        test::current_offer=bootstrap::Offer{{epoch==71?123u:124u,epoch,8,gen},p,m.base,0,0,15,*campaign,bootstrap::Basis::live_after_save};
        return m;
    };
    const auto old=publish(profile,71,1);(void)old;
    native_guest_role::Scope scope{test::current_offer->token,99,1,1,1,{8,9,10,member->player()}};
    const auto origin=managed_rejoin::origin(*test::current_offer,world,*member,dir,29860,{native_guest_role::Op::grant,scope,1,{17,30}});CHECK(origin);
    const auto original_offer=*test::current_offer;
    RejoinRunner runner;loading=&old_level;g_pGameLevel=&old_level;disconnect_requested=true;
    runner.arm(*origin);runner.tick();CHECK(!test::probes&&!test::queues); // native inverse not complete
    loading=nullptr;g_pGameLevel=nullptr;disconnect_requested=false;
    runner.tick();CHECK(test::probes==1&&!test::queues); // same local file only nominates a fresh probe
    runner.tick();CHECK(test::file_checks==1&&!test::queues);
    test::bytes_ready=true;runner.tick();CHECK(test::asset_checks==1&&!test::queues);
    test::assets_ready=true;runner.tick();CHECK(!test::queues); // old identical socket token rejected
    // Actual new transport peer/serial in the exact existing host session
    // with unchanged snapshot checksum and durable group can return without
    // an extra host save. The host still independently admits the member.
    auto returned=original_offer;returned.token.peer++;returned.token.serial++;
    test::current_offer=returned;runner.arm(*origin);runner.tick();CHECK(test::probes==2);
    runner.tick();runner.tick();runner.tick();CHECK(test::queues==1&&test::queued_level==profile.adapter);
    runner.tick();CHECK(test::queues==1);
    // A real host load may take longer than all attempts at the OLD
    // baseline. Retain the same automatic origin until a committed
    // successor actually appears; do not arm from a fresh title click.
    test::probes=test::file_checks=test::asset_checks=test::queues=0;
    test::current_offer=original_offer;test::bytes_ready=test::assets_ready=true;runner.arm(*origin);
    for(unsigned n=0;n<managed_rejoin::max_attempts;++n){
        test::clock_ms+=managed_rejoin::retry_ms;
        runner.tick();runner.tick();runner.tick();runner.tick();
        CHECK(test::probes==n+1&&!test::queues);
    }
    test::clock_ms+=100000;runner.tick();
    CHECK(test::probes==managed_rejoin::max_attempts&&!test::queues);
    test::probes=test::file_checks=test::asset_checks=test::queues=0;
    test::bytes_ready=test::assets_ready=false;
    publish(profile,71,2);test::clock_ms+=managed_rejoin::retry_ms;
    runner.tick();CHECK(test::probes==1&&!test::queues);
    runner.tick();runner.tick();CHECK(test::file_checks==1&&!test::asset_checks&&!test::queues);
    test::bytes_ready=true;runner.tick();CHECK(test::asset_checks==1&&!test::queues);
    test::assets_ready=true;runner.tick();CHECK(test::queues==1&&test::queued_level==profile.adapter);
    runner.tick();CHECK(test::queues==1); // consumed exactly once
    // An explicit title interaction cancels even a successfully started probe.
    runner.arm(*origin);runner.tick();CHECK(test::probes==2);
    runner.cancel();runner.tick();CHECK(test::queues==1);
    // New official host map supersedes a candidate while its asset check is
    // in progress. Never enqueue the old map; repeat the full fresh preflight.
    runner.arm(*origin);runner.tick();runner.tick();runner.tick();
    test::assets_ready=false;runner.tick();CHECK(test::asset_checks==2);
    auto next=profile;next.adapter="openxray16:jupiter";const auto dest=publish(next,72,1);
    const auto carried=store.load_checkpoint(next,*campaign,{dest.base.level,dest.base.receipt,dest.base.byte_count});
    CHECK(carried.members.size()==1&&carried.members.front().state==saved);
    test::assets_ready=true;runner.tick();CHECK(test::queues==1);
    test::clock_ms+=managed_rejoin::retry_ms;runner.tick();runner.tick();runner.tick();runner.tick();runner.tick();
    CHECK(test::queues==2&&test::queued_level==next.adapter);
    runner.tick();CHECK(test::queues==2);
    // The final actual surface queue can cleanly refuse an otherwise
    // verified Ticket because a new host save is being committed. No native
    // scene was queued: keep the current bounded auto retry, discard the
    // exact consumed Probe and wait for an independently verified successor.
    const auto previously_queued=test::queues,attempted=test::queue_attempts;
    test::queue_ready=false;runner.arm(*origin);
    for(int n=0;n<6;++n)runner.tick();
    CHECK(test::queue_attempts==attempted+1&&test::queues==previously_queued);
    test::queue_ready=true;test::clock_ms+=managed_rejoin::retry_ms;
    for(int n=0;n<6;++n)runner.tick(); // old exact Probe token still stale, even if queue wouldn't refuse now
    CHECK(test::queue_attempts==attempted+1&&test::queues==previously_queued);
    auto later_map=profile;later_map.adapter="openxray16:pripyat";const auto later=publish(later_map,73,1);
    const auto later_group=store.load_checkpoint(later_map,*campaign,{later.base.level,later.base.receipt,later.base.byte_count});
    CHECK(later_group.members.size()==1&&later_group.members.front().state==saved);
    test::clock_ms+=managed_rejoin::retry_ms;
    for(int n=0;n<6;++n)runner.tick();
    CHECK(test::queue_attempts==attempted+2&&test::queues==previously_queued+1&&test::queued_level==later_map.adapter);
    runner.tick();CHECK(test::queues==previously_queued+1);
    std::cout<<"NATIVE_MANAGED_REJOIN_RUNNER_OK actual coordinator: teardown, stale token, live same-base/cancel, fresh file+asset and same new map, no duplicate queue\n";
}

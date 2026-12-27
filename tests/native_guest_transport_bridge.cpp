// Real loopback NPSB nomination through the fixture-built native bridge.
// This fixture intentionally has no CSE/Registry: its local close callback
// records the required owner cleanup before actual Endpoint reset. The joint
// native Registry fixture separately exercises exact native row teardown.
#include "native_guest_runtime_bridge.hpp"
#include "bridge.hpp"
#include "dropin_member_binding.hpp"
#include "dropin_authority_transport.hpp"
#include "environment_transport.hpp"
#include "menu_session.hpp"
#include "pending_resident_book.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x)){std::cerr<<"native preparation bridge line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace {
struct Body{};
bool env(const char* key,const std::string& value){
#if defined(_WIN32)
    return _putenv_s(key,value.c_str())==0;
#else
    return setenv(key,value.c_str(),1)==0;
#endif
}
struct Fixture {
    lifetime::Owner life;
    std::optional<native::PreparedTransportBorrow> borrow;
    unsigned calls{};bool closed=false,simulated_registry=false,ordered=false,saw_closed=false;
    static bool retire(void* p,const void* endpoint,std::uint64_t epoch){
        auto& f=*static_cast<Fixture*>(p);++f.calls;
        if(!f.borrow||f.closed||!f.simulated_registry||!f.life.mark().alive()||
           f.borrow->endpoint!=endpoint||f.borrow->epoch!=epoch||native::connection_epoch()!=epoch)return false;
        f.saw_closed=!f.borrow->endpoint->active();
        // This is where a future native runtime owner must close its actual
        // Registry and stock lifecycle gate, before releasing the borrow.
        f.simulated_registry=false;f.ordered=true;
        f.closed=native::release_prepared_guest_transport(f.borrow->ticket,f.life.mark());return f.closed;
    }
    ~Fixture(){if(borrow&&!closed)native::stop();}
};
}
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-prepared-transport-"+std::to_string(Clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){native::stop();std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";const auto campaign=dropin_local::initialize(transfer);
    CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000050000000000000011",manifest="local-"+session;
    const auto label=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(label.begin(),label.end())));
    CHECK(env("OXRMP_MANIFEST",manifest)&&env("OXRMP_GAME","cop")&&env("OXRMP_ADDRESS","127.0.0.1")&&
          env("OXRMP_LOCAL_DROPIN","1")&&env("OXRMP_LOCAL_DROPIN_DIR",transfer.string())&&env("OXRMP_HOST_OBSERVER_WALK","1")&&
          env("OXRMP_HOST_OBSERVER_ACTIONS","1")&&env("OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE","0"));
    const party_profile::World world{{1,2},{3,4}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,manifest),wire_version};
    const auto level=campaign_level_id(profile.adapter);const auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    Endpoint guest,second;std::uint16_t port=47200;while(port<47290&&!guest.listen(port,profile))++port;
    CHECK(port<47290);guest.close();
    menu_session::Settings cfg;CHECK(menu_session::parse(menu_session::Role::host,"127.0.0.1",std::to_string(port).c_str(),cfg)==menu_session::Input::ok);
    cfg.shared_campaign=true;menu_session::select(cfg);
    int server{},scene{},story{};observer_control::Book<Body> book;
    auto tick=[&]{
        const float p[]={0.f,0.f,0.f},look[]={0.f,0.f,1.f};native::tick([](const char*){},"zaton",p,look,0,1,Motion::idle,Direction::forward,false,"actors/stalker",{},1.f,{},world);
        if(native::shared_campaign())native::publish_agent_scan(true,{});
        guest.poll();if(second.active())second.poll();if(native::is_host()){
            const auto links=native::observer_control_links();const auto authority=native::companion_authority();
            observer_control::Scope scope{&server,&scene,&story,authority.session,authority.world,level};
            book.sync(scope,links,[](const auto&){return std::make_unique<Body>();});
            for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
                native::observer_control(*l);if(native::observer_control_active(*l))native::observer_feedback(*l,{{0,0,0},0,1000},0);
                native::observer_action_binding(*l);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    auto wait=[&](auto condition){auto until=Clock::now()+std::chrono::seconds(5);do{tick();if(condition())return true;}while(Clock::now()<until);return false;};
    tick();CHECK(native::is_host()&&native::shared_campaign());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(native::observe_environment(sky)&&native::observe_journal({}));
    const auto epoch=native::connection_epoch();native::stage_dropin_base(profile,*campaign,{epoch,level,678,1024,1});
    const auto witness=native::canonical_journal_scope();CHECK(witness&&native::observe_canonical_journal(*witness,{}));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    CHECK(wait([&]{return guest.dropin_snapshot_complete();}));const auto offer=guest.dropin_offer();CHECK(offer&&guest.request_observer_control(*offer));
    CHECK(wait([&]{return bool(guest.observer_control_view(*offer));}));const auto lease=book.lease(offer->token);CHECK(lease);
    CHECK(guest.request_observer_pairing(*offer,*member)&&wait([&]{return guest.observer_pairing_ready(*offer);}));
    CHECK(!guest.is_ready()&&!guest.id());
    Fixture fixture;
    auto acquire=[&](const std::vector<observer_control::Lease>& candidates){
        return native::acquire_prepared_guest_transport(candidates,fixture.life.mark(),&fixture,&Fixture::retire);
    };
    CHECK(!acquire({*lease})&&fixture.calls==0); // explicit fixture host flag is required
    CHECK(env("OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE","1"));
    observer_control::Book<Body> other;const auto actual_links=native::observer_control_links();const auto authority=native::companion_authority();
    const observer_control::Scope scope{&server,&scene,&story,authority.session,authority.world,level};
    CHECK(other.sync(scope,actual_links,[](const auto&){return std::make_unique<Body>();})==1);
    const auto wrong=other.lease(offer->token);CHECK(wrong&&!wrong->same_lifetime(*lease));
    CHECK(!acquire({*wrong})); // same token but not actual current native body
    CHECK(!acquire({*lease,*lease})); // ambiguous nomination cannot borrow
    fixture.borrow=acquire({*wrong,*lease});CHECK(fixture.borrow&&fixture.borrow->endpoint&&fixture.borrow->epoch==epoch&&
        fixture.borrow->lease.same_lifetime(*lease)&&observer_action::same(fixture.borrow->member,*member));
    fixture.simulated_registry=true;
    CHECK(!acquire({*lease}));
    CHECK(!native::current_prepared_guest_transport(fixture.borrow->ticket,fixture.life.mark(),*wrong));
    CHECK(native::current_prepared_guest_transport(fixture.borrow->ticket,fixture.life.mark(),*lease));
    native::stop(); // actual bridge clear_connection, before real Endpoint destruction/epoch increment
    CHECK(fixture.calls==1&&fixture.ordered&&fixture.closed&&!fixture.saw_closed&&!fixture.simulated_registry&&!native::is_host()&&native::connection_epoch()!=epoch);
    CHECK(!native::release_prepared_guest_transport(fixture.borrow->ticket,fixture.life.mark()));
    CHECK(!native::current_prepared_guest_transport(fixture.borrow->ticket,fixture.life.mark(),*lease));
    native::stop();CHECK(fixture.calls==1);guest.close();
    // Retry path: endpoint may internally close its ENet state before the
    // bridge notices. The Endpoint object is still live; cleanup must not
    // require transport-ready proof to retire its borrowed native Registry.
    tick();CHECK(native::is_host()&&native::shared_campaign());
    CHECK(native::observe_environment(sky)&&native::observe_journal({}));
    const auto retry_epoch=native::connection_epoch();CHECK(retry_epoch!=epoch);
    native::stage_dropin_base(profile,*campaign,{retry_epoch,level,679,1024,2});
    const auto retry_witness=native::canonical_journal_scope();CHECK(retry_witness&&native::observe_canonical_journal(*retry_witness,{}));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    CHECK(wait([&]{return guest.dropin_snapshot_complete();}));const auto retry_offer=guest.dropin_offer();
    CHECK(retry_offer&&guest.request_observer_control(*retry_offer)&&wait([&]{return bool(guest.observer_control_view(*retry_offer));}));
    const auto retry_lease=book.lease(retry_offer->token);CHECK(retry_lease&&guest.request_observer_pairing(*retry_offer,*member)&&wait([&]{return guest.observer_pairing_ready(*retry_offer);}));
    Fixture retry;retry.borrow=native::acquire_prepared_guest_transport({*retry_lease},retry.life.mark(),&retry,&Fixture::retire);
    CHECK(retry.borrow);retry.simulated_registry=true;
    retry.borrow->endpoint->close();CHECK(!native::is_host());tick();
    CHECK(retry.calls==1&&retry.closed&&retry.saw_closed&&!retry.simulated_registry&&native::connection_epoch()!=retry_epoch);
    native::stop();guest.close();
    // Explicit, local second member. No remote claim can extend this roster.
    const std::string player2="00000000000000050000000000000012",party=session+player+player2;
    CHECK(dropin_local::io::write(root,"guest.party",dropin_local::Bytes(party.begin(),party.end())));
    const auto both=dropin_member::party_bindings(transfer,profile,*campaign);
    CHECK(both&&both->size()==2&&observer_action::same((*both)[0],*member));
    CHECK(env("OXRMP_LOCAL_MEMBER_ID",player2)&&dropin_member::configured_binding(profile,*campaign)&&
          observer_action::same(*dropin_member::configured_binding(profile,*campaign),(*both)[1]));
    CHECK(env("OXRMP_LOCAL_MEMBER_ID","ffffffffffffffffffffffffffffffff")&&!dropin_member::configured_binding(profile,*campaign));
    CHECK(env("OXRMP_LOCAL_MEMBER_ID","")&&observer_action::same(*dropin_member::configured_binding(profile,*campaign),*member));
    tick();CHECK(native::is_host()&&native::shared_campaign());
    CHECK(native::observe_environment(sky)&&native::observe_journal({}));
    const auto party_epoch=native::connection_epoch();
    native::stage_dropin_base(profile,*campaign,{party_epoch,level,680,1024,3});
    const auto party_witness=native::canonical_journal_scope();CHECK(party_witness&&native::observe_canonical_journal(*party_witness,{}));
    auto pair=[&](Endpoint& e,const personal::Binding& b)->std::optional<observer_control::Lease>{
        if(!e.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)||!wait([&]{return e.dropin_snapshot_complete();}))return {};
        const auto o=e.dropin_offer();if(!o||!e.request_observer_control(*o)||!wait([&]{return bool(e.observer_control_view(*o));}))return {};
        const auto lease=book.lease(o->token);if(!lease||!e.request_observer_pairing(*o,b)||!wait([&]{return e.observer_pairing_ready(*o);}))return {};
        return lease;
    };
    const auto first=pair(guest,*member),other_lease=pair(second,(*both)[1]);
    CHECK(first&&other_lease&&!first->same_lifetime(*other_lease)&&!guest.id()&&!second.id());
    Fixture group;
    group.borrow=native::acquire_prepared_guest_transport({*first,*other_lease},group.life.mark(),&group,&Fixture::retire);
    CHECK(group.borrow);group.simulated_registry=true;
    const auto fetch=[&](const observer_control::Lease& l){return native::current_prepared_guest_transport(group.borrow->ticket,group.life.mark(),l);};
    const auto sync=[&](const std::vector<observer_control::Lease>& leases){return native::sync_prepared_guest_transport(group.borrow->ticket,group.life.mark(),leases);};
    const auto party_member=[&](const observer_control::Lease& lease){return native::current_prepared_guest_party(group.borrow->ticket,group.life.mark(),lease);};
    const auto a=party_member(*first),b=party_member(*other_lease);
    CHECK(a&&b&&observer_action::same(a->roster.primary,*member)&&managed_guest_party::same(a->roster,b->roster)&&
          observer_action::same(a->member,*member)&&observer_action::same(b->member,(*both)[1]));
    const auto order_swap=session+player2+player;
    CHECK(dropin_local::io::write(root,"guest.party",dropin_local::Bytes(order_swap.begin(),order_swap.end()),true));
    CHECK(party_member(*first)&&party_member(*other_lease)); // same stable roster, no order authority
    CHECK(fetch(*first)&&fetch(*other_lease)&&observer_action::same(*fetch(*first),*member)&&observer_action::same(*fetch(*other_lease),(*both)[1]));
    guest.close();CHECK(wait([&]{return !book.lease(first->offer().token);}));
    const auto remaining=sync({*other_lease});CHECK(remaining&&remaining->size()==1&&!fetch(*first)&&fetch(*other_lease)&&group.calls==0);
    const auto returned=pair(guest,*member);CHECK(returned&&!first->same_lifetime(*returned));
    const auto rejoined=sync({*other_lease,*returned});CHECK(rejoined&&rejoined->size()==2&&fetch(*returned)&&fetch(*other_lease)&&!fetch(*first));
    // Even the same exact member set cannot adopt a changed primary in a
    // live native borrow. Old inverse remains available for orderly close.
    const auto swapped_primary=session+player2;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(swapped_primary.begin(),swapped_primary.end()),true));
    CHECK(!party_member(*returned)&&!fetch(*other_lease)&&!sync({*other_lease,*returned}));
    // The exclusive transport owner didn't become tied to the first retired
    // lease; actual stop still closes all its native state exactly once.
    native::stop();CHECK(group.closed&&group.calls==1&&group.ordered&&!group.saw_closed);
    guest.close();second.close();
    const auto bad_party=session+player+player;
    CHECK(dropin_local::io::write(root,"guest.party",dropin_local::Bytes(bad_party.begin(),bad_party.end()),true));
    CHECK(!dropin_member::party_bindings(transfer,profile,*campaign));
    std::cout<<"NATIVE_GUEST_PARTY_BRIDGE_OK exact two locally provisioned members, first link disconnect/rejoin, one independent Registry borrow and reset\n";
    std::cout<<"NATIVE_GUEST_TRANSPORT_BRIDGE_OK actual NPSB/paired loopback, fixture opt-in, exact endpoint borrow and reset callback, no Ready/CSE\n";
}

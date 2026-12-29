#include "oxrmp/checkpoint_state.hpp"
#include "oxrmp/cop_campaign_maps.hpp"
#include <optional>
#include <array>
#include <string>
#include <iostream>
using namespace oxrmp;
namespace oxrmp::checkpoints {
using Clock=std::chrono::steady_clock;
namespace GameGraph { using _GRAPH_ID=std::uint16_t; }
using u32=std::uint32_t;
struct Fvector {float x{},y{},z{};};
/*NATIVE_DEFS*/
State s;
// Diagnostic witness is independently tested on exact writer packets. This
// extraction fixture only supplies/counts route-owner start/retire calls.
struct ArrivalWitnessDouble{unsigned resets{};void reset(){++resets;}}arrival_pass;
unsigned witness_prepared=0;
void prepare_arrival_witness(){++witness_prepared;}
checkpoint::Departure barrier;
std::uint64_t departure_epoch=0,expected_arrival=0;
std::string expected_name;
std::uint32_t sequence=0;
bool CallOfPripyatMode=true;
namespace native {
    bool shared=true,host=true,connected=true,can_freeze=true,frozen=false;
    std::uint64_t epoch=3;
    std::vector<std::uint64_t> peers;
    bool session_ready(){return connected;}
    std::uint64_t connection_epoch(){return epoch;}
    std::uint64_t sync_self(){return 1;}
    bool shared_campaign(){return shared;}
    bool is_host(){return host;}
    std::vector<std::uint64_t> sync_members(){return peers;}
    bool sync_freeze_travel(const std::vector<std::uint64_t>& expected){if(!can_freeze||frozen||expected!=peers)return false;frozen=true;return true;}
    void sync_thaw_travel(){frozen=false;}
    void sync_expect_arrival(std::uint64_t){}
}
namespace menu_session {bool wanted=true;bool wants_campaign(){return wanted;}}
namespace dropin_local {bool opted=false;bool opt_in(){return opted;}}
namespace party_rollback {
    bool safe=true,typed_transaction=false,custody_verified=true,menu_host=false,marked=false;
    bool menu_host_package_requested(){return menu_host;}
    bool menu_host_marked(){return menu_host&&marked;}
    bool blocks_travel(){return false;}
    bool begin_travel(bool=false){return safe;}
    bool native_travel_preflight_blocked(){return typed_transaction;}
    bool native_write_blocked(){return typed_transaction;}
    bool native_custody_clear(){return !native::is_host()||!native::shared_campaign()||custody_verified;}
}
namespace pending_inventory {bool route_on=false;bool route_enabled(){return route_on;}}
namespace private_route_native {
    enum class Preparation{unused,captured,blocked};
    Preparation disposition=Preparation::unused;unsigned prepares=0,cancels=0,departures=0;bool last_success=false;
    Preparation prepare(const std::string&,std::uint32_t,std::uint32_t,const std::array<float,3>&,const std::array<float,3>&,
                        std::uint64_t,std::uint64_t,std::uint32_t){++prepares;return disposition;}
    bool menu_ok=false;unsigned menu_prepares=0;
    bool prepare_menu_host(const std::string&,std::uint64_t,std::uint64_t,std::uint32_t){++menu_prepares;return menu_ok;}
    bool remote_menu_carry(){return false;}
    void cancel_before_writer(bool=false){++cancels;}
    void departed(bool ok){++departures;last_success=ok;}
}
template<class T>const char* tr(const char* en,const T*){return en;}
void notice(const std::string&){}
void cancel(const char*){throw "unexpected host-party cancel";}
void send_all(const SyncFrame&){}
void reply(SyncVerb){}
bool begin(SyncVerb,const Exit*){throw "unexpected nonempty host roster";}
std::uint64_t nonce(){return 1234;}
struct NET_Packet{std::optional<Exit> proposed;};
std::optional<Exit> local_exit(NET_Packet& p){return p.proposed;}
/*NATIVE_FUNCS*/
}
using namespace oxrmp::checkpoints;
#define CHECK(x) do{if(!(x)){std::cerr<<"native route check line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    NET_Packet unsupported{},valid{},changed{};
    Exit x;x.level=7;x.target=12;x.key=99;x.target_name="jupiter";x.accepted=Clock::now();
    valid.proposed=x;changed.proposed=x;changed.proposed->key++;
    // No frozen roster or stock call for an invalid exit, even with no guests.
    CHECK(gate_exit(unsupported)&&!native::frozen&&!travel_slot());
    // Actual menu host cannot use an unmarked arrival or a marker-only
    // source. Neither failure freezes the transport or enters stock travel.
    party_rollback::menu_host=true;
    CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot()&&!private_route_native::menu_prepares);
    party_rollback::marked=true;
    CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot()&&private_route_native::menu_prepares==1);
    party_rollback::menu_host=false;party_rollback::marked=false;
    native::can_freeze=false;CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot());native::can_freeze=true;
    party_rollback::safe=false;CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot());party_rollback::safe=true;
    CHECK(!gate_exit(valid)&&native::frozen&&s.unaccompanied&&travel_slot());
    const std::string first=travel_slot();CHECK(first=="oxrmp_tr_1234_1_1"&&s.arrival_frame&&s.arrival_frame->tx==1&&s.arrival_frame->changer==x.key);
    CHECK(confirmed_route(valid)&&!confirmed_route(changed)&&!confirmed_route(unsupported));
    // The pinned stock callback may alter the route; recheck after it.
    CHECK(begin_native_route(valid)&&!begin_native_route(valid)&&!confirmed_route(changed)&&witness_prepared==1);
    native::epoch++;CHECK(!confirmed_route(valid));native::epoch--;
    native::peers={2};CHECK(!confirmed_route(valid));native::peers.clear();
    travel_outcome(false);CHECK(!native::frozen&&!s.unaccompanied&&!travel_slot()&&!confirmed_route(valid)&&!s.arrival_frame&&arrival_pass.resets>=2);
    CHECK(!gate_exit(valid)&&travel_slot()&&first!=travel_slot());
    CHECK(begin_native_route(valid)&&witness_prepared==2);travel_outcome(true);CHECK(!s.arrival_frame);
    // A verified arrival retains the source admission fence through teardown,
    // but no later route can reuse this transaction or the save destination.
    CHECK(native::frozen&&s.unaccompanied&&gate_exit(valid)&&!travel_slot()&&!confirmed_route(valid));
    release_fence();CHECK(!native::frozen);
    CHECK(!confirmed_route(valid)&&private_route_native::prepares==0); // default observer/off untouched
    pending_inventory::route_on=true;private_route_native::disposition=private_route_native::Preparation::blocked;
    CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot()&&private_route_native::prepares==1);
    private_route_native::disposition=private_route_native::Preparation::captured;
    // The guard must fire BEFORE an otherwise admissible private source is
    // captured, or a stock route could observe a half-finished typed effect.
    const auto untouched_prepares=private_route_native::prepares;
    const auto untouched_witness=witness_prepared;
    party_rollback::typed_transaction=true;
    CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot()&&!s.private_carry&&
          private_route_native::prepares==untouched_prepares&&witness_prepared==untouched_witness);
    party_rollback::typed_transaction=false;
    party_rollback::custody_verified=false;
    CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot()&&!s.private_carry&&
          private_route_native::prepares==untouched_prepares&&witness_prepared==untouched_witness);
    party_rollback::custody_verified=true;
    native::can_freeze=false;CHECK(gate_exit(valid)&&!native::frozen&&!s.private_carry);native::can_freeze=true;
    native::peers={2};auto tries=private_route_native::prepares;CHECK(gate_exit(valid)&&private_route_native::prepares==tries);native::peers.clear();
    CHECK(!gate_exit(valid)&&native::frozen&&s.private_carry);
    // Losing custody/transaction eligibility AFTER the route is staged must
    // still veto the actual native writer entry. No extra source or witness.
    const auto staged_prepares=private_route_native::prepares;
    const auto staged_witness=witness_prepared;
    party_rollback::typed_transaction=true;
    CHECK(!confirmed_route(valid)&&!begin_native_route(valid)&&
          private_route_native::prepares==staged_prepares&&witness_prepared==staged_witness);
    party_rollback::typed_transaction=false;
    party_rollback::custody_verified=false;
    CHECK(!confirmed_route(valid)&&!begin_native_route(valid)&&
          private_route_native::prepares==staged_prepares&&witness_prepared==staged_witness);
    party_rollback::custody_verified=true;
    CHECK(begin_native_route(valid));travel_outcome(false);
    CHECK(!native::frozen&&!s.private_carry&&private_route_native::departures==1&&!private_route_native::last_success);
    CHECK(!gate_exit(valid)&&s.private_carry&&begin_native_route(valid));travel_outcome(true);
    CHECK(private_route_native::departures==2&&private_route_native::last_success&&!s.private_carry);
    release_fence();pending_inventory::route_on=false;
    sequence=UINT32_MAX;CHECK(gate_exit(valid)&&!native::frozen&&!travel_slot());
    // Ordinary Solo and Free Play retain stock unvalidated host-alone route behavior.
    native::shared=false;menu_session::wanted=false;
    CHECK(!gate_exit(unsupported)&&!native::frozen&&!travel_slot());
    native::connected=false;CHECK(!gate_exit(unsupported));
    std::cout<<"NATIVE_SHARED_ALONE_ROUTE_GUARD_OK\n";
}

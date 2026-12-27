#include "managed_sleep_state.hpp"
#include "managed_sleep_condition.hpp"
#include "oxrmp/native_party_sleep.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace sl=managed_sleep;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed sleep state line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    // Same exact one stock sleep clock, independent durable psyche words.
    // The test uses a synthetic supported loaded rate (not retail data) so
    // both partial native recovery and upper clamp are exercised.
    namespace sc=managed_sleep_condition;namespace mw=managed_wound;
    sc::Source physiology{};physiology.metabolism=*managed_metabolism::capture(1.f,0.f,.4f,1.f);
    physiology.health=.8f;physiology.carry=50.f;physiology.satiety_critical=.5f;physiology.psy_rate=.0001f;
    physiology.psy_health_bits=mw::bits(.2f);const auto a=sc::project(physiology,sc::hour_ms);
    auto peer=physiology;peer.psy_health_bits=mw::bits(.7f);const auto b=sc::project(peer,sc::hour_ms);
    const float expected=.2f+physiology.psy_rate*3600.f;
    CHECK(a&&b&&a->psy_health_bits==mw::bits(expected)&&b->psy_health_bits==managed_metabolism::one);
    CHECK(a->health==b->health&&a->metabolism==b->metabolism&& !(*a==*b)&&!(physiology==peer));
    peer.psy_health_bits=managed_metabolism::one;const auto c=sc::project(peer,sc::hour_ms);CHECK(c&&*b==*c);
    physiology.psy_rate=0.f;const auto unchanged=sc::project(physiology,sc::hour_ms);CHECK(unchanged&&unchanged->psy_health_bits==physiology.psy_health_bits);
    physiology.psy_health_bits=0x7fc00000u;CHECK(!sc::project(physiology,sc::hour_ms));
    physiology.psy_health_bits=0;physiology.metabolism.radiation_bits=mw::bits(.01f);CHECK(!sc::project(physiology,sc::hour_ms));
    physiology.metabolism.radiation_bits=0;CHECK(!sc::project(physiology,sc::hour_ms-1));
    sl::Gate gate; lifetime::Owner lease,role,other;
    // Merely reading the independent save/travel latch must not bind its
    // owner to the first foreign reader thread.
    bool idle=false;std::thread reader([&]{idle=!gate.busy()&&!gate.faulted();});reader.join();CHECK(idle);
    const sl::Scope source{91,77,5,2,3,lease.mark(),role.mark()};
    auto replaced=source;replaced.role=other.mark();
    // Actual OV16 ballot consumed before the outer owner reborrow returns.
    // If that reborrow refused, the original Lua button never starts:
    // keep the local Gate in proposal, cancel exact executing ticket, and
    // do NOT demand the absent stock callback2 cleanup.
    native_party_sleep::Ballot vote;
    const auto at=native_party_sleep::Clock::now();
    CHECK(gate.propose(source,9,3,90)&&vote.request(9,3,at));
    CHECK(vote.answer({9,3,native_party_sleep::Vote::consented},at)&&vote.begin(9,at));
    CHECK(gate.phase()==sl::Phase::proposal&&vote.blocked());
    gate.cancel();CHECK(!gate.busy()&&vote.finish(9,false)&&!vote.blocked());
    CHECK(!vote.finish(9,true)&&vote.state().vote==native_party_sleep::Vote::cancelled);
    CHECK(gate.propose(source,10,3,100)&&gate.busy());
    CHECK(!gate.propose(source,11,3,101)&&!gate.begin(replaced,10,3,101)&&!gate.begin(source,11,3,101));
    gate.cancel();CHECK(!gate.busy()); // no accepted original button yet
    CHECK(gate.propose(source,12,3,200)&&gate.begin(source,12,3,201));
    CHECK(!gate.begin(source,12,3,202)); // cannot trigger original camera twice
    gate.cancel();CHECK(gate.phase()==sl::Phase::cancelled_ui&&!gate.faulted()); // no native clock mutation
    CHECK(!gate.propose(source,13,3,203)&&!gate.cancelled_ui_finished(6,2));
    CHECK(gate.cancelled_ui_finished(5,2)&&gate.phase()==sl::Phase::cancelled_echo);
    CHECK(!gate.cancelled_echo_drained(5,3)&&gate.cancelled_echo_drained(5,2)&&!gate.busy());
    CHECK(gate.propose(source,13,3,300)&&gate.begin(source,13,3,301)&&gate.authorize(source,13,3,302));
    CHECK(!gate.prepare_clock(source,13,3,303,3600,3600000,10000)); // different stock jump
    gate.cancel();CHECK(!gate.faulted()&&gate.cancelled_ui_finished(5,2)&&gate.cancelled_echo_drained(5,2));
    CHECK(gate.propose(source,14,3,400)&&gate.begin(source,14,3,401)&&gate.authorize(source,14,3,402));
    CHECK(gate.prepare_clock(source,14,3,403,10800,10800000,10000));
    CHECK(!gate.prepare_clock(source,14,3,404,10800,10800000,10000)&&!gate.clock_matches(source,14,3,404,10800,10800000,10000,10000));
    CHECK(!gate.clock_matches(source,14,3,404,10800,10800000,9999,10810000));
    CHECK(!gate.clock_matches(source,14,3,404,10800,10800000,10000,10815001));
    CHECK(gate.applied(source,14,3,404,10800,10800000,10000,10810000));
    CHECK(!gate.applied(source,14,3,405,10800,10800000,10000,10810000));
    CHECK(gate.end_clock(source,14,3,405)&&!gate.finish(source,14,3,406)); // stock callback2 not witnessed yet
    CHECK(gate.ui_finished(source,14,3,406)&&gate.busy());
    CHECK(gate.finish(source,14,3,407)&&!gate.busy()&&!gate.finish(source,14,3,408));
    CHECK(gate.propose(source,15,1,500)&&gate.begin(source,15,1,501)&&gate.authorize(source,15,1,502));
    CHECK(gate.prepare_clock(source,15,1,503,3600,3600000,10000));
    role.retire();CHECK(!gate.clock_matches(source,15,1,504,3600,3600000,10000,3610000));
    gate.cancel();CHECK(gate.faulted()&&gate.busy());
    CHECK(!gate.propose(replaced,16,1,505));
    std::thread real_loader([&]{gate.reset_loaded_world();});real_loader.join();CHECK(!gate.busy());
    auto rejoined=replaced;++rejoined.load;
    CHECK(gate.propose(rejoined,16,1,600)&&!gate.begin(rejoined,16,1,30600)&&gate.expired(30600));
    gate.cancel();CHECK(!gate.busy()&&!gate.applied(source,15,1,601,3600,3600000,10000,3610000));
}

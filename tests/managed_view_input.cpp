#include "managed_view_input.hpp"
#include <iostream>
using namespace oxrmp;using static_surface::ManagedViewInput;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace nm=native_guest_motion;
#define CHECK(b) do{if(!(b)){std::cerr<<"managed input line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};ng::View actor{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(actor),token,16,5,3,4,clock};
    nr::Frame role{nr::Op::grant,*nr::scope(actor,game),7,{77,22}};
    ManagedViewInput input;input.focus(true);input.key(ManagedViewInput::forward,true);input.key(ManagedViewInput::jump,true);input.key(ManagedViewInput::sprint,true);
    CHECK(!input.sample());CHECK(input.activate({actor,role}));auto zero=input.sample();
    CHECK(zero&&!zero->axes.forward&&!zero->jump&&zero->axes.yaw==9000&&zero->axes.pitch==3000&&zero->pace==nm::Pace::walk);
    input.key(ManagedViewInput::forward,true);input.key(ManagedViewInput::right,true);input.key(ManagedViewInput::run_left,true);
    input.key(ManagedViewInput::crouch_right,true);input.key(ManagedViewInput::jump,true);input.key(ManagedViewInput::precision,true);
    input.mouse(100,-100);auto active=input.sample();
    CHECK(active&&nm::valid(*active)&&active->axes.forward==70&&active->axes.side==70&&active->pace==nm::Pace::run&&active->crouch&&active->aim&&active->jump);
    CHECK(active->axes.yaw==10200&&active->axes.pitch==4200);
    input.key(ManagedViewInput::sprint,true);CHECK(input.sample()->pace==nm::Pace::sprint);
    input.key(ManagedViewInput::sprint,false);CHECK(input.sample()->pace==nm::Pace::run);
    input.suspend();input.key(ManagedViewInput::sprint,true);input.key(ManagedViewInput::jump,true);input.key(ManagedViewInput::right,false);input.mouse(10,10);
    CHECK(!input.sample());actor.sequence++;role.scope.actor_sequence++;role.sequence++;role.solved.step++;
    actor.body.yaw=9100;CHECK(input.activate({actor,role}));active=input.sample();
    CHECK(active&&active->axes.forward==100&&active->axes.side==0&&active->axes.yaw==9100&&!active->jump&&active->pace==nm::Pace::run);
    // A held jump before a receipt gap is not replayed; a new explicit
    // action after release is allowed on the same live verified role.
    input.key(ManagedViewInput::jump,false);input.key(ManagedViewInput::jump,true);CHECK(input.sample()->jump);
    input.focus(false);CHECK(!input.sample());input.focus(true);CHECK(input.activate({actor,role}));
    CHECK(input.sample()->axes.forward==0&&!input.sample()->jump&&input.sample()->pace==nm::Pace::walk);
    input.key(ManagedViewInput::forward,true);role.solved.role++;CHECK(!input.activate({actor,role})&&!input.sample());
    input.clear();CHECK(input.activate({actor,role})&&input.sample()->axes.forward==0);
    auto stale=role;--stale.scope.actor_sequence;--stale.sequence;CHECK(!input.activate({actor,stale})&&!input.sample());
    // Real focused down/up entirely between 50ms OR samples: capture one
    // tap for the next attempted movement send, never retry it or queue it
    // across a lost authority/focus interval.
    using namespace std::chrono;
    const auto at=nm::Clock::time_point{}+seconds(10);
    ManagedViewInput tap;tap.focus(true);CHECK(tap.activate({actor,role}));
    tap.key(ManagedViewInput::jump,true,at);tap.key(ManagedViewInput::jump,false,at+milliseconds(15));
    CHECK(tap.sample(at+milliseconds(30))->jump);
    CHECK(!tap.sample(at+milliseconds(40))->jump); // one attempt, even if send failed
    tap.key(ManagedViewInput::jump,true,at+milliseconds(100));
    tap.key(ManagedViewInput::jump,true,at+milliseconds(160)); // key repeat must not renew old press
    tap.key(ManagedViewInput::jump,false,at+milliseconds(165));
    CHECK(!tap.sample(at+milliseconds(200))->jump);
    tap.key(ManagedViewInput::jump,true,at+milliseconds(250));tap.key(ManagedViewInput::jump,false,at+milliseconds(255));
    tap.suspend();CHECK(tap.activate({actor,role})&&!tap.sample(at+milliseconds(260))->jump);
    tap.key(ManagedViewInput::jump,true,at+milliseconds(300));tap.key(ManagedViewInput::jump,false,at+milliseconds(305));
    tap.focus(false);tap.focus(true);CHECK(tap.activate({actor,role})&&!tap.sample(at+milliseconds(310))->jump);
    // Existing held-button semantics remain intact: no fabricated edge on
    // repeated samples, real release reaches the same server role.
    tap.key(ManagedViewInput::jump,true,at+milliseconds(400));CHECK(tap.sample(at+milliseconds(420))->jump);
    CHECK(tap.sample(at+milliseconds(425))->jump);
    tap.key(ManagedViewInput::jump,false,at+milliseconds(430));CHECK(!tap.sample(at+milliseconds(440))->jump);
    std::cout<<"managed input starts only on exact current ACK; live held axes, no pregrant/late jump or role replay\n";
}

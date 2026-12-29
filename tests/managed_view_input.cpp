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
    // Actual remote frontend mirrors CoP accel (walk modifier), edge
    // sprint, optional crouch toggle and multiple configured physical keys.
    using K=ManagedViewInput;
    ManagedViewInput stock(true);static_surface::ManagedMovementKeys<512> bindings;
    stock.focus(true);CHECK(stock.activate({actor,role}));
    CHECK(bindings.key(11,K::forward,true,stock)&&stock.sample()->pace==nm::Pace::run);
    CHECK(bindings.key(12,K::run_left,true,stock)&&stock.sample()->pace==nm::Pace::walk);
    CHECK(bindings.key(13,K::run_left,true,stock)&&bindings.release(12,stock)&&stock.sample()->pace==nm::Pace::walk);
    CHECK(bindings.release(13,stock)&&stock.sample()->pace==nm::Pace::run);
    CHECK(bindings.key(14,K::sprint,true,stock)&&stock.sample()->pace==nm::Pace::sprint);
    CHECK(bindings.key(14,K::sprint,true,stock)&&stock.sample()->pace==nm::Pace::sprint); // repeat never toggles twice
    CHECK(bindings.release(14,stock)&&stock.sample()->pace==nm::Pace::sprint); // original edge toggle
    CHECK(bindings.key(14,K::sprint,true,stock)&&stock.sample()->pace==nm::Pace::run);
    CHECK(bindings.release(14,stock)&&bindings.key(14,K::sprint,true,stock)&&stock.sample()->pace==nm::Pace::sprint);
    CHECK(bindings.key(15,K::left,true,stock)&&stock.sample()->pace==nm::Pace::run);
    CHECK(bindings.release(14,stock)&&bindings.release(15,stock)&&stock.sample()->pace==nm::Pace::run); // no phantom restart
    CHECK(bindings.key(21,K::crouch_toggle,true,stock)&&bindings.release(21,stock)&&stock.sample()->crouch);
    CHECK(bindings.key(21,K::crouch_toggle,true,stock)&&bindings.release(21,stock)&&!stock.sample()->crouch);
    CHECK(bindings.key(31,K::forward,true,stock)&&bindings.key(11,K::right,false,stock)&&stock.sample()->axes.forward==100);
    CHECK(bindings.release(31,stock)&&stock.sample()->axes.forward==0); // rebinding did not misrelease
    CHECK(bindings.key(40,K::forward,true,stock)&&bindings.key(41,K::sprint,true,stock)&&stock.sample()->pace==nm::Pace::sprint);
    stock.focus(false);CHECK(!stock.sample());stock.focus(true);CHECK(stock.activate({actor,role}));
    CHECK(bindings.key(40,K::forward,true,stock)&&bindings.key(41,K::sprint,true,stock)&&stock.sample()->axes.forward==0);
    CHECK(bindings.release(40,stock)&&bindings.release(41,stock)&&stock.sample()->pace==nm::Pace::run);
    CHECK(bindings.key(40,K::forward,true,stock)&&stock.sample()->axes.forward==100);
    CHECK(!bindings.key(-1,K::forward,true,stock)&&!bindings.key(512,K::forward,true,stock));

    // Actual local movement/crouch must not withdraw the detached held
    // presentation, but unverified jump/aim/sprint and loss of focus must.
    ManagedViewInput presented(true);presented.focus(true);CHECK(presented.activate({actor,role}));
    CHECK(presented.held_hud_presentation()&&presented.ordinary_hud_presentation()&&presented.idle_presentation());
    presented.key(K::forward,true,at);CHECK(presented.ordinary_hud_presentation()&&!presented.idle_presentation());
    presented.key(K::crouch_left,true,at);CHECK(presented.ordinary_hud_presentation());presented.key(K::crouch_left,false,at);
    presented.key(K::precision,true,at);CHECK(presented.held_hud_presentation()&&!presented.ordinary_hud_presentation());presented.key(K::precision,false,at);
    presented.key(K::sprint,true,at);presented.key(K::sprint,false,at+milliseconds(10));CHECK(!presented.ordinary_hud_presentation());
    CHECK(!presented.held_hud_presentation()&&presented.held_hud_presentation(true)); // only an exact signed locomotion sample may override this local edge
    presented.key(K::sprint,true,at+milliseconds(20));presented.key(K::sprint,false,at+milliseconds(30));CHECK(presented.ordinary_hud_presentation());
    presented.key(K::jump,true,at+milliseconds(40));presented.key(K::jump,false,at+milliseconds(50));CHECK(!presented.ordinary_hud_presentation());
    CHECK(!presented.held_hud_presentation()&&presented.held_hud_presentation(true));
    CHECK(presented.sample(at+milliseconds(60))->jump&&presented.ordinary_hud_presentation()); // body gate still requires grounded/no jump
    presented.focus(false);CHECK(!presented.held_hud_presentation()&&!presented.ordinary_hud_presentation());

    std::cout<<"managed input starts only on exact current ACK; live held axes, no pregrant/late jump or role replay\n";
}

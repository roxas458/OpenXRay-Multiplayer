#include "native_guest_motion.hpp"
#include "native_guest_body_shape.hpp"
#include "managed_avatar.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <limits>
#include <string>
namespace m=oxrmp::guest_motion;
using oxrmp::companion_input::Move;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("guest motion line ")+std::to_string(__LINE__)+": " #x);}while(false)
bool close_enough(float a,float b){return std::abs(a-b)<.0001f;}
int main()try{
    using oxrmp::guest_motion::living_health;
    CHECK(living_health(.0001f)==1&&living_health(.31f)==310&&living_health(1.f)==1000);
    CHECK(!living_health(0.f)&&!living_health(-1.f)&&!living_health(1.01f)&&!living_health(std::numeric_limits<float>::quiet_NaN()));
    // Three native movement controllers can own independent exact bodies.
    // These are ownership/identity fixtures, not a native physics playtest.
    m::ControllerOwners<3> owners;oxrmp::lifetime::Owner l1,l2,l3,l4;
    int scene{},another_scene{},owner1{},owner2{},owner3{},owner4{};
    int aa{},ab{},ac{},ad{},ma{},mb{},mc{},md{},ba{},bb{},bc{},bd{};
    const m::ControllerSource a{{51,2,7,9,91,l1.mark()},&scene,&aa,&ma,&ba,11,101},
        b{{51,3,7,10,92,l2.mark()},&scene,&ab,&mb,&bb,12,102},
        c{{51,4,7,11,93,l3.mark()},&scene,&ac,&mc,&bc,13,103},
        d{{51,5,7,12,94,l4.mark()},&scene,&ad,&md,&bd,14,104};
    CHECK(owners.claim(&owner1,a)&&owners.owns_exact(&owner1,a));
    CHECK(!owners.claim(&owner1,b));
    auto collision=b;collision.key.peer=a.key.peer;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.key.actor=a.key.actor;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.key.client=a.key.client;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.key.lease=a.key.lease;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.actor=a.actor;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.movement=a.movement;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.body=a.body;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.birth=a.birth;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.role=a.role;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.scene=&another_scene;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.key.session++;CHECK(!owners.claim(&owner2,collision));
    collision=b;collision.key.world+=2;CHECK(!owners.claim(&owner2,collision));
    CHECK(owners.claim(&owner2,b)&&owners.claim(&owner3,c)&&!owners.claim(&owner4,d));
    CHECK(!owners.owns_exact(&owner1,b)&&!owners.owns_exact(&owner2,a));
    // Nothing on another thread can submit or release these retained slots.
    bool wrong_thread=false;
    std::thread intrusive([&]{wrong_thread=owners.owns(&owner1)||owners.owns_exact(&owner1,a)||owners.release(&owner1)||owners.claim(&owner4,d);});intrusive.join();
    CHECK(!wrong_thread&&owners.owns_exact(&owner1,a));
    // A vanished socket/lease revokes exact operations but does not permit
    // reuse of the body slot before actual original controller/body inverse.
    l1.retire();
    CHECK(owners.contains(&owner1)&&!owners.owns_exact(&owner1,a)&&!owners.claim(&owner4,d));
    CHECK(owners.release(&owner1)&&!owners.contains(&owner1)&&!owners.release(&owner1));
    CHECK(owners.claim(&owner4,d)&&owners.owns_exact(&owner4,d)&&owners.owns_exact(&owner2,b)&&owners.owns_exact(&owner3,c));
    CHECK(owners.release(&owner2)&&owners.release(&owner3)&&owners.release(&owner4));
    m::ControllerSource next_world=d;next_world.scene=&another_scene;next_world.key.session++;
    CHECK(owners.claim(&owner4,next_world)&&owners.owns_exact(&owner4,next_world)&&owners.release(&owner4));

    oxrmp::lifetime::Owner lease,other;
    const m::Key key{51,3,7,9,91,lease.mark()},wrong{51,3,7,9,91,other.mark()};
    m::Inbox box;CHECK(box.bind(key));CHECK(!box.bind(key));
    const m::Wish forward{{100,0,9000,-500},m::Pace::run,false,false,false};
    auto held=forward;held.jump=true;
    CHECK(!box.push(wrong,1,held,100));CHECK(box.push(key,1,held,100));
    auto take=box.take(key,100);CHECK(take&&take->jump&&take->wish.axes==forward.axes);
    take=box.take(key,120);CHECK(take&&!take->jump);
    CHECK(!box.push(key,1,held,120));CHECK(box.push(key,2,held,120));CHECK(!box.take(key,120)->jump);
    CHECK(box.push(key,3,forward,140));CHECK(!box.push(key,4,held,141)); // rate-rejected jump is never delayed or replayed
    CHECK(!box.push(key,4,held,190));CHECK(box.push(key,5,held,190));CHECK(!box.take(key,190)->jump);
    CHECK(box.push(key,6,forward,210));CHECK(box.push(key,7,held,230));CHECK(box.take(key,230)->jump);
    CHECK(!box.take(key,450));CHECK(!box.take(wrong,240));CHECK(!box.push(key,8,held,229));
    CHECK(box.push(key,9,forward,450));CHECK(box.take(key,451));lease.retire();CHECK(!box.take(key,451));
    CHECK(!box.push(key,10,held,470)&&!box.bind(wrong));box.retire();CHECK(!box.bind(wrong));
    // Continuing fresh movement samples MUST NOT keep an unconsumed ancient
    // jump edge alive, nor resurrect it after the held input has expired.
    m::Inbox stale;CHECK(stale.bind(wrong));CHECK(stale.push(wrong,1,held,100));
    CHECK(stale.push(wrong,2,forward,200));CHECK(stale.push(wrong,3,forward,300));
    const auto aged=stale.take(wrong,320);CHECK(aged&&!aged->jump);
    m::Inbox stale2;CHECK(stale2.bind(wrong));CHECK(stale2.push(wrong,1,held,100));
    CHECK(stale2.push(wrong,2,forward,400));const auto late=stale2.take(wrong,400);CHECK(late&&!late->jump);


    // A native controller sees a host Endpoint receipt, not a local clock
    // reset. Even a fresh move cannot carry an old edge past its own TTL.
    m::Inbox received;CHECK(received.bind(wrong));
    const oxrmp::native_guest_role::Scope own{{44,71,2,7},16,5,3,4,{17,91,3,{5,17}}};
    const oxrmp::native_guest_motion::Frame in{own,1,{77,12},1,forward};
    const oxrmp::native_guest_motion::Sample sample{in,100,90};
    CHECK(received.push_received(wrong,sample,290));CHECK(received.take(wrong,309)->jump);CHECK(!received.take(wrong,320));
    auto in2=in;in2.ordinal=2;CHECK(!received.push_received(wrong,{in2,100,{}},320));
    CHECK(received.push_received(wrong,{in2,300,90},310));CHECK(!received.take(wrong,320)->jump);
    CHECK(!received.push_received(wrong,{in2,300,{}},321));

    // Native publication or an issued ACK can briefly expire while the
    // exact role is still live. The solver must become neutral, then accept
    // only genuinely new receipt times, never old sequence/held jump data.
    m::Inbox gap;CHECK(gap.bind(wrong));
    CHECK(gap.push_received(wrong,{in,100,100},100));
    gap.suspend(140);CHECK(!gap.take(wrong,141));CHECK(!gap.bind(wrong));
    auto fresh=in;fresh.ordinal=2;
    CHECK(!gap.push_received(wrong,{fresh,140,140},141)); // same-millisecond boundary is conservative
    CHECK(!gap.push_received(wrong,{fresh,130,130},142)); // queued pre-gap move
    CHECK(gap.push_received(wrong,{fresh,150,139},150)); // fresh move, but pre-gap jump
    auto resumed=gap.take(wrong,150);CHECK(resumed&&resumed->wish==forward&&!resumed->jump);
    CHECK(!gap.push_received(wrong,{fresh,151,151},151)); // ordinal retained across recovery
    gap.suspend(170);gap.suspend(165); // clock/order regression cannot shorten the fence
    fresh.ordinal=3;
    CHECK(!gap.take(wrong,180)&&!gap.push_received(wrong,{fresh,169,169},180));
    oxrmp::lifetime::Owner alternate;auto wrong_live=wrong;wrong_live.lease=alternate.mark();
    CHECK(!gap.push_received(wrong_live,{fresh,181,181},181)); // different live native lifetime
    CHECK(!gap.push_received(key,{fresh,181,181},181)); // different retired native lifetime
    CHECK(gap.push_received(wrong,{fresh,181,181},181));
    CHECK(gap.take(wrong,181)->jump&&!gap.take(wrong,182)->jump);
    gap.retire();gap.suspend(183);fresh.ordinal=4;
    CHECK(!gap.bind(wrong)&&!gap.push_received(wrong,{fresh,190,190},190)&&!gap.take(wrong,190));
    // Direct closed-input hold history also cannot turn an old held button
    // into a new edge merely because publication was interrupted.
    m::Inbox direct_gap;CHECK(direct_gap.bind(wrong));
    CHECK(direct_gap.push(wrong,1,held,100));direct_gap.suspend(140);
    CHECK(!direct_gap.take(wrong,141));CHECK(direct_gap.push(wrong,2,held,150));
    CHECK(!direct_gap.take(wrong,150)->jump);CHECK(direct_gap.push(wrong,3,forward,170));
    CHECK(direct_gap.push(wrong,4,held,190));CHECK(direct_gap.take(wrong,190)->jump);

    const m::Factors f{10.f,2.f,1.5f,.5f,.25f,.8f,.9f,5.f,1.f,1.f};
    m::Restrictions r{true,true,true,true,false}; // can move/run/jump, grounded, actual weapon not aiming
    auto plan=m::plan({forward,false},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_x,0)&&close_enough(plan->local_z,20.f)&&plan->accelerated);
    auto fast=forward;fast.pace=m::Pace::sprint;auto sprint_f=f;sprint_f.sprint=2.5f;
    auto sprint_r=r;sprint_r.sprint=true;
    auto burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&burst->sprinting&&burst->accelerated&&close_enough(burst->local_z,50));
    auto excessive=sprint_f;excessive.sprint=16;excessive.backpack_walk=2;
    burst=m::plan({fast,false},excessive,sprint_r,m::Box::standing);CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,40));
    burst=m::plan({fast,false},f,sprint_r,m::Box::standing);CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,20)); // absent stock sprint config
    sprint_r.sprint=false;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,20));sprint_r.sprint=true;
    fast.axes.forward=70;fast.axes.side=70;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&!burst->sprinting&&close_enough(std::hypot(burst->local_x,burst->local_z),18));
    fast.axes.forward=-100;fast.axes.side=0;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,-15));
    fast.axes.forward=100;fast.crouch=true;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::crouch_run);
    CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,5));fast.crouch=false;
    fast.aim=true;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,10));fast.aim=false;
    burst=m::plan({fast,true},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&burst->jump&&!burst->sprinting&&close_enough(burst->local_z,20));
    sprint_r.grounded=false;burst=m::plan({fast,false},sprint_f,sprint_r,m::Box::standing);
    CHECK(burst&&!burst->sprinting&&close_enough(burst->local_z,1));

    auto walk=forward;walk.pace=m::Pace::walk;walk.axes.side=100;walk.axes.forward=0;
    plan=m::plan({walk,false},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_x,8)&&close_enough(plan->local_z,0)&&!plan->accelerated);
    auto diagonal=forward;diagonal.axes.forward=70;diagonal.axes.side=70;
    plan=m::plan({diagonal,false},f,r,m::Box::standing);CHECK(plan&&close_enough(std::hypot(plan->local_x,plan->local_z),18.f));
    auto back=forward;back.axes.forward=-100;plan=m::plan({back,false},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_z,-15.f));
    back.pace=m::Pace::walk;plan=m::plan({back,false},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_z,-5.f));
    auto crouch=forward;crouch.crouch=true;CHECK(m::wanted_box(crouch,r)==m::Box::crouch_run);
    plan=m::plan({crouch,true},f,r,m::Box::crouch_run);CHECK(plan&&close_enough(plan->local_z,5.f)&&plan->jump&&plan->actual_box==m::Box::crouch_run);
    plan=m::plan({crouch,true},f,r,m::Box::crouch_walk);CHECK(plan&&plan->jump&&plan->actual_box==m::Box::crouch_walk);
    // Air, no new edge, or either precision lock cannot exploit crouched jumps.
    for(const auto stance:{m::Box::crouch_walk,m::Box::crouch_run}){
        auto v=crouch;auto limits=r;
        CHECK(!m::plan({v,false},f,limits,stance)->jump);
        v.aim=true;CHECK(!m::plan({v,true},f,limits,stance)->jump);v.aim=false;
        limits.actual_aim=true;CHECK(!m::plan({v,true},f,limits,stance)->jump);limits.actual_aim=false;
        limits.grounded=false;CHECK(!m::plan({v,true},f,limits,stance)->jump);limits.grounded=true;
        limits.jump=false;CHECK(!m::plan({v,true},f,limits,stance)->jump);
    }
    // Failed standing/accelerated crouch transition uses actual collider, never a fake stance.
    plan=m::plan({forward,false},f,r,m::Box::crouch_walk);CHECK(plan&&close_enough(plan->local_z,2.5f)&&!plan->accelerated);
    auto aim=forward;aim.aim=true;plan=m::plan({aim,true},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_z,10.f)&&!plan->jump&&!plan->accelerated);
    plan=m::plan({held,true},f,r,m::Box::standing);CHECK(plan&&plan->jump&&close_enough(plan->jump_speed,5.f));
    r.grounded=false;plan=m::plan({held,true},f,r,m::Box::standing);CHECK(plan&&!plan->jump&&close_enough(plan->local_z,1.f));r.grounded=true;
    r.move=false;plan=m::plan({held,true},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_z,0)&&!plan->jump);r.move=true;
    r.actual_aim=true;plan=m::plan({held,true},f,r,m::Box::standing);CHECK(plan&&close_enough(plan->local_z,10.f)&&!plan->jump);
    auto invalid=forward;invalid.axes.forward=100;invalid.axes.side=100;CHECK(!m::plan({invalid,false},f,r,m::Box::standing));
    invalid=forward;invalid.pace=static_cast<m::Pace>(99);CHECK(!m::plan({invalid,false},f,r,m::Box::standing));
    auto malformed=f;malformed.walk=0;CHECK(!m::plan({forward,false},malformed,r,m::Box::standing));
    const auto standing=m::shape::expected({.6f,1.8f,.8f});CHECK(standing&&close_enough(standing->wheel,.3f)&&close_enough(standing->cylinder,1.2f)&&close_enough(standing->shell_radius,.25f)&&close_enough(standing->cap,.6f));
    const auto crouched=m::shape::expected({.8f,.5f,.6f});CHECK(crouched&&close_enough(crouched->wheel,.3f)&&close_enough(crouched->cylinder,.01f)&&crouched->shell_height>crouched->cylinder);
    const auto flat=m::shape::expected({.6f,.6f,.6f});CHECK(flat&&close_enough(flat->cylinder,0.f)); // exact stock clamp is <0, not <=0
    CHECK(!m::shape::expected({0,1.8f,.6f})&&!m::shape::expected({.6f,4.f,.6f})&&!m::shape::expected({.6f,NAN,.6f}));
    // A broadphase sphere may be close while the player spaces are disjoint.
    // Vertical separation alone cannot authorize a taller collider.
    const std::array<float,6> self{-1,1,0,2,-1,1};
    auto other_bounds=self;other_bounds[0]=1.05f;other_bounds[1]=2;
    CHECK(m::shape::separate_xz(self,other_bounds)&&m::shape::separate_xz(other_bounds,self));
    other_bounds[0]=1.005f;CHECK(!m::shape::separate_xz(self,other_bounds));
    other_bounds[0]=1;CHECK(!m::shape::separate_xz(self,other_bounds));
    other_bounds=self;other_bounds[2]=3;other_bounds[3]=5;CHECK(!m::shape::separate_xz(self,other_bounds));
    other_bounds=self;other_bounds[4]=-3;other_bounds[5]=-1.05f;CHECK(m::shape::separate_xz(self,other_bounds));
    other_bounds[2]=NAN;CHECK(!m::shape::separate_xz(self,other_bounds));
    other_bounds=self;other_bounds[0]=5;other_bounds[1]=3;CHECK(!m::shape::separate_xz(self,other_bounds));
    // Animation follows solved velocity and collider, never a requested
    // direction, blocked stand, or a run intent that did not actually move.
    namespace av=oxrmp::managed_avatar;
    auto sprint_pose=av::solved(m::Box::standing,0,{0,0,4},true,false,true,true,true);
    CHECK(sprint_pose&&sprint_pose->gait==av::Gait::sprint&&av::cycles(*sprint_pose)[0]=="norm_escape_00");
    sprint_pose=av::solved(m::Box::standing,0,{4,0,0},true,false,true,true,true);
    CHECK(sprint_pose&&sprint_pose->gait==av::Gait::run); // solved lateral motion cannot claim sprint
    sprint_pose=av::solved(m::Box::crouch_run,0,{0,0,4},true,false,true,true,true);
    CHECK(sprint_pose&&sprint_pose->gait==av::Gait::run); // actual crouch cannot claim standing sprint

    auto pose=av::solved(m::Box::standing,9000,{0,0,-1},true,false,true,true);
    CHECK(pose&&pose->gait==av::Gait::run&&pose->direction==oxrmp::Direction::right&&av::cycles(*pose)[0]=="norm_run_rs_0");
    pose=av::solved(m::Box::crouch_walk,0,{0,0,1},true,false,true,true);
    CHECK(pose&&pose->crouch&&pose->gait==av::Gait::walk&&av::cycles(*pose)[0]=="cr_walk_fwd_0");
    pose=av::solved(m::Box::crouch_run,0,{0,-1,0},false,false,false,true);
    CHECK(pose&&pose->gait==av::Gait::air&&av::cycles(*pose)[0]=="cr_jump_idle");
    pose=av::solved(m::Box::standing,0,{0,0,0},true,false,false,true);
    CHECK(pose&&pose->gait==av::Gait::idle&&av::cycles(*pose)[0]=="norm_idle_0");
    CHECK(!av::solved(m::Box::standing,0,{0,0,0},true,false,true,true));
    CHECK(!av::solved(m::Box::standing,0,{0,NAN,0},true,false,false,false));
    // Actual landing pose cue needs observed air + real same-step support,
    // contact latch, and selected physical impact (never just a move label).
    av::LandingTrack touchdown;
    CHECK(!touchdown.observe(1,1.,m::Box::standing,false,false,false,false,{},.2f));
    CHECK(!touchdown.observe(2,1.21,m::Box::standing,false,false,false,false,{},.2f));
    auto contact=av::LandingContact{3,5.f,av::LandingKind::light};
    auto land=touchdown.observe(3,1.30,m::Box::standing,true,false,true,true,contact,.2f);
    CHECK(land&&land->step==3&&av::landing_name(*land)=="norm_jump_end");
    CHECK(!touchdown.observe(3,1.31,m::Box::standing,true,false,true,true,contact,.2f)); // no replay at duplicate solve
    land=touchdown.observe(4,1.35,m::Box::standing,true,false,true,false,{},.2f);
    CHECK(land&&land->step==3);
    CHECK(!touchdown.observe(5,1.41,m::Box::standing,true,false,true,false,{},.2f));
    CHECK(!touchdown.observe(6,1.50,m::Box::crouch_walk,false,false,false,false,{},.2f));
    contact={7,18.f,av::LandingKind::hard};
    land=touchdown.observe(7,1.81,m::Box::crouch_walk,true,false,true,true,contact,.2f);
    CHECK(land&&land->step==7&&av::landing_name(*land)=="cr_jump_end_1");
    CHECK(!touchdown.observe(8,1.9,m::Box::standing,true,false,true,false,{},.2f)); // stance changed, do not replay old clip
    CHECK(!touchdown.observe(9,2.,m::Box::standing,false,false,false,false,{},.2f));
    contact={9,10.f,av::LandingKind::hard};
    CHECK(!touchdown.observe(10,2.4,m::Box::standing,true,false,true,true,contact,.2f)); // old impact step
    CHECK(!touchdown.observe(11,2.5,m::Box::standing,false,false,false,false,{},.2f));
    contact={12,10.f,av::LandingKind::hard};
    CHECK(!touchdown.observe(12,2.8,m::Box::standing,true,false,false,true,contact,.2f)); // no actual support
    CHECK(!touchdown.observe(13,2.9,m::Box::standing,false,false,false,false,{},.2f));
    contact={14,10.f,av::LandingKind::hard};
    CHECK(!touchdown.observe(14,3.3,m::Box::standing,true,false,true,false,contact,.2f)); // no contact latch
    CHECK(!touchdown.observe(15,3.4,m::Box::standing,false,false,false,false,{},.2f));
    CHECK(!touchdown.observe(16,3.7,m::Box::standing,false,true,false,true,{},.2f)); // wall is not landing
    contact={17,10.f,av::LandingKind::hard};
    CHECK(!touchdown.observe(17,4.,m::Box::standing,true,false,true,true,contact,.2f));
    // Stock contact resets jump recovery even after a long free fall. Only
    // real later grounded solver intervals count down (not wall/ping time).
    m::JumpWindow jumps(.3f);CHECK(!jumps.ready()&&!jumps.jump());
    CHECK(jumps.observe(1,1.,true,false)&&jumps.ready());
    CHECK(jumps.jump()&&!jumps.ready()&&!jumps.jump());
    CHECK(jumps.observe(2,1.02,false,false)&&!jumps.ready());
    CHECK(jumps.observe(3,3.,false,false)&&!jumps.ready()); // long flight doesn't bank ground time
    CHECK(jumps.observe(4,3.02,true,true)&&!jumps.ready()); // actual stock ContactWas latch
    CHECK(!jumps.observe(4,4.,true,false)&&!jumps.ready()); // duplicate step cannot spend delay
    CHECK(!jumps.observe(5,3.01,true,false)&&!jumps.ready()); // regressed time
    CHECK(jumps.observe(5,3.20,true,false)&&!jumps.ready());
    CHECK(jumps.observe(6,3.35,true,false)&&jumps.ready());
    CHECK(jumps.jump()&&!jumps.ready());
    CHECK(jumps.observe(7,3.40,true,false)&&!jumps.ready()); // short hop/first ground interval
    CHECK(jumps.observe(8,3.60,true,true)&&!jumps.ready()); // later real contact rearms whole delay
    CHECK(jumps.observe(9,3.85,true,false)&&!jumps.ready());
    CHECK(jumps.observe(10,3.94,true,false)&&jumps.ready());
    m::JumpWindow fell(.3f);CHECK(fell.observe(1,1.,false,false)&&!fell.ready()); // walk off a ledge, no jump input
    CHECK(fell.observe(2,2.,true,true)&&!fell.ready());
    CHECK(fell.observe(3,2.31,true,false)&&fell.ready());
    m::JumpWindow invalid_clock(NAN);CHECK(!invalid_clock.observe(1,1.,true,false)&&!invalid_clock.jump());
    m::StepFence steps;CHECK(!steps.observe(9));CHECK(steps.apply(11,10));CHECK(!steps.apply(11,10));CHECK(!steps.observe(10));CHECK(steps.observe(11));CHECK(!steps.observe(11));CHECK(!steps.apply(10,11));CHECK(steps.apply(12,11));CHECK(!steps.observe(11));CHECK(steps.observe(12));steps.retire();CHECK(!steps.apply(13,12)&&!steps.observe(13));
    std::cout<<"typed exact-role motion held deadline, one-shot jump, stock acceleration/actual collider policy and solved-step fence\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

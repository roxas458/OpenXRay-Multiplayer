#include "prepared_guest_solved_pose.hpp"
#include <iostream>
using namespace oxrmp;
namespace s=guest_actor::solved_pose;namespace ns=native_solved_body;namespace ng=native_guest_actor;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x)){std::cerr<<"solved pose line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    guest_actor::body_config::Config config{};
    config.boxes[0].maximum={.7f,1.6f,.7f};config.boxes[1].maximum={.7f,1.f,.7f};config.boxes[2].maximum={.5f,.5f,.5f};
    const bootstrap::Token token{44,71,2,7};ng::View actor{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(actor),token,16,5,3,4,clock};
    ns::Frame f{ns::Op::snapshot,*nr::scope(actor,game),1,{77,22},ns::Sample{actor.body,actor.pitch,{.7f,1.6f,.7f},.35f,{0,0,0},22,.02f,.44,ns::Stance::standing,false,false,true,false,true}};
    CHECK(s::transition(actor,{},actor,f,config)==s::Transition::advance);
    CHECK(s::transition(actor,f,actor,f,config)==s::Transition::repeat);
    auto next=actor;next.sequence++;next.body.position[1]+=35;
    auto n=f;n.sequence++;n.scope.actor_sequence++;n.solved.step+=10;n.sample->body_step=n.solved.step;n.sample->body=next.body;n.sample->velocity={0,3,0};
    n.sample->elapsed_seconds+=.2;n.sample->support_contact=false;n.sample->grounded=false;n.sample->jumping=true;n.sample->stance=ns::Stance::crouch;n.sample->dimensions={.7f,1.f,.7f};
    CHECK(s::transition(actor,f,next,n,config)==s::Transition::advance);
    auto bad=n;bad.sample->dimensions[1]=1.01f;CHECK(s::transition(actor,f,next,bad,config)==s::Transition::reject);
    bad=n;bad.solved.role++;CHECK(s::transition(actor,f,next,bad,config)==s::Transition::reject);
    bad=n;bad.scope.actor_sequence++;CHECK(s::transition(actor,f,next,bad,config)==s::Transition::reject);
    auto distant_pose=next;distant_pose.body.position[0]+=500;bad=n;bad.sample->body=distant_pose.body;CHECK(s::transition(actor,f,distant_pose,bad,config)==s::Transition::reject);
    bad=n;bad.sample->elapsed_seconds=f.sample->elapsed_seconds;CHECK(s::transition(actor,f,next,bad,config)==s::Transition::reject);
    // Actual stock path may curve or come to a dead stop between snapshots;
    // instantaneous endpoint speeds are not a displacement proof.
    auto start=f;auto stop=n;start.sample->path_distance=10.;stop.sample->path_distance=10.36;
    stop.sample->velocity={0,0,0};stop.sample->elapsed_seconds=start.sample->elapsed_seconds+.05;
    CHECK(s::transition(actor,start,next,stop,config)==s::Transition::advance);
    stop.sample->path_distance=10.05;CHECK(s::transition(actor,start,next,stop,config)==s::Transition::reject);
    stop.sample->path_distance=9.9;CHECK(s::transition(actor,start,next,stop,config)==s::Transition::reject);
    stop.sample->path_distance.reset();CHECK(s::transition(actor,start,next,stop,config)==s::Transition::reject);
    s::Envelope old{.35f,1.6f},lower_box{.35f,1.f},wide{.40f,1.f};
    const s::Point a{0,0,0},b{0,.4f,1};
    auto ceiling=[](const s::Point&,const s::Point&,s::Envelope e){return e.height<=1.1f;};
    CHECK(s::sweep(a,b,old,lower_box,ceiling));CHECK(!s::sweep(a,b,lower_box,old,ceiling));
    CHECK(!s::sweep(a,b,old,wide,ceiling)); // mixed expansion needs conservative maximum
    unsigned calls=0;CHECK(s::sweep(a,b,old,lower_box,[&](const auto&,const auto&,auto){++calls;return true;}));CHECK(calls>=40);
    CHECK(!s::sweep(a,b,old,lower_box,[](const auto&,const auto& y,auto){return y[2]<.5f;}));
    std::cout<<"exact solved stance, in-air measured displacement and conservative shape sweep\n";
}

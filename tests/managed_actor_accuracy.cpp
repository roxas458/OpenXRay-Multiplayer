#include "oxrmp/managed_actor_accuracy.hpp"
#include <iostream>
#include <limits>
using namespace oxrmp::managed_actor_accuracy;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed actor accuracy "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    AngularTrack a;const Direction forward{0,0,1},right{1,0,0};
    CHECK(!a.observe(1,1.,forward)&&a.current(1,forward));
    auto idle=a.observe(2,1.05,forward);CHECK(idle&&*idle==0.f);
    auto moved=a.observe(4,1.1,right);CHECK(moved&&std::abs(*moved-float(std::sqrt(2.)/.05))<.001f&&a.current(4,right));
    CHECK(!a.current(4,forward)&&!a.current(3,right));
    CHECK(!a.observe(4,1.2,right)&&!a.current(4,right)); // same-step reentry invalidates
    CHECK(!a.observe(5,1.3,forward)); // new baseline only
    CHECK(!a.observe(6,1.7,right)); // gap: no averaged catch-up authority
    auto resumed=a.observe(7,1.75,right);CHECK(resumed&&*resumed==0.f);
    CHECK(!a.observe(8,1.75,right)&&!a.current(8,right)); // nonmonotone native time
    CHECK(!a.observe(9,1.8,{0,0,0})&&!a.observe(10,1.9,{0,0,std::numeric_limits<float>::quiet_NaN()}));
    CHECK(!a.observe(11,2.,forward));a.reset();CHECK(!a.current(11,forward));
    std::cout<<"MANAGED_ACTOR_ACCURACY_OK exact native camera derivative with no stale/gapped/invalid authority\n";
}

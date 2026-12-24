#include "prepared_guest_pose.hpp"
#include "prepared_guest_sweep.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace pose=oxrmp::guest_actor::pose;
namespace sweep=oxrmp::guest_actor::sweep;
using oxrmp::native_guest_actor::View;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("prepared pose line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    const oxrmp::bootstrap::Token token{44,71,2,7};
    const View before{{17,91,{{100,200,-300},9000,750},3000,3,token,{5,17},5},16,1};
    using T=pose::Transition;
    CHECK(pose::transition(before,before)==T::repeat);
    auto later=before;later.sequence=2;later.body.position[0]+=30;later.body.position[2]+=40;later.body.yaw=-9000;later.pitch=-3000;later.body.health=700;
    CHECK(pose::transition(before,later)==T::advance);
    auto stationary=before;stationary.sequence=2;CHECK(pose::transition(before,stationary)==T::advance);
    auto altered=before;altered.pitch--;CHECK(pose::transition(before,altered)==T::reject);
    altered=before;altered.body.position[0]++;CHECK(pose::transition(before,altered)==T::reject);
    altered=before;altered.body.health--;CHECK(pose::transition(before,altered)==T::reject);
    CHECK(pose::transition(later,before)==T::reject);
    auto denied=[&](auto change){auto x=later;change(x);CHECK(pose::transition(before,x)==T::reject);};
    denied([](auto& x){x.id++;});denied([](auto& x){x.native_client++;});denied([](auto& x){x.birth++;});
    denied([](auto& x){x.offer.serial++;});denied([](auto& x){x.member[0]++;});denied([](auto& x){x.world+=2;});
    denied([](auto& x){x.grant++;});denied([](auto& x){x.sequence=0;});denied([](auto& x){x.body.health=0;});
    denied([](auto& x){x.pitch=9000;});denied([](auto& x){x.body.position[0]+=300;});
    denied([](auto& x){x.body.position[1]+=101;});
    auto max=before;max.sequence=2;max.body.position[0]+=200;CHECK(pose::transition(before,max)==T::advance);
    max.body.position[2]+=1;CHECK(pose::transition(before,max)==T::reject);
    CHECK(pose::transition(View{},later)==T::reject);

    const sweep::Point a{1.f,2.f,-3.f},b{1.4f,2.025f,-3.3f};
    unsigned points=0,segments=0;float traveled=0;
    auto floor=[&](const sweep::Point& v){++points;return v[0]>=a[0]&&v[0]<=b[0]+1e-5f&&v[1]>=a[1]&&v[1]<=b[1]+1e-5f;};
    auto clear=[&](const sweep::Point& u,const sweep::Point& v){++segments;const auto d=sweep::distance(u,v);traveled+=d;return d<=.1001f&&std::abs(v[1]-u[1])<=.0101f;};
    CHECK(sweep::check(a,b,floor,clear)&&segments>=5&&points==segments+1&&std::abs(traveled-sweep::distance(a,b))<1e-4f);
    points=segments=0;CHECK(sweep::check(a,a,floor,clear)&&points==1&&segments==0);
    auto ground_gap=[&](const sweep::Point& v){return v[0]<1.15f||v[0]>1.24f;};
    CHECK(!sweep::check(a,b,ground_gap,[](auto,auto){return true;}));
    auto wall=[](const sweep::Point& u,const sweep::Point& v){return !(u[0]<=1.2f&&v[0]>=1.2f);};
    CHECK(!sweep::check(a,b,[](auto){return true;},wall));
    unsigned calls=0;auto call=[&](auto...){++calls;return true;};
    CHECK(!sweep::check(a,{100.f,2.f,-3.f},call,call)&&calls==0);
    CHECK(!sweep::check(a,{1.f,3.01f,-3.f},call,call)&&calls==0);
    CHECK(!sweep::check(a,{std::numeric_limits<float>::quiet_NaN(),2.f,-3.f},call,call)&&calls==0);
    std::cout<<"exact own OV1 pose transition, bounded native snapshot path and supported swept segment refusal\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

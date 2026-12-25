#include "oxrmp/managed_ai_attention.hpp"
#include <iostream>
using namespace oxrmp::managed_ai_attention;
#define CHECK(x) do{if(!(x)){std::cerr<<"attention line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const IdleFacts idle{true,true,true,true,true,true,true,true};
    const View view{{0,1.5,0},{0,0,1},110,25};const Vec center{0,1,6};
    int rays=0,blocks=0;
    auto target=[&](const Ray& r)->std::optional<double>{++rays;return r.distance-.15;};
    auto open=[&](const Ray&,double){++blocks;return false;};
    CHECK(observe(idle,view,center,.8,target,open)&&rays==1&&blocks==1);
    auto deny=idle;deny.no_enemy=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.no_script=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.hostile=false;CHECK(!observe(deny,view,center,.8,target,open));
    deny=idle;deny.exact_body=false;CHECK(!observe(deny,view,center,.8,target,open));
    CHECK(!observe(idle,view,{0,1,-6},.8,target,open)); // behind real eye
    CHECK(!observe(idle,view,{40,1,6},.8,target,open)&&rays==1&&blocks==1);
    CHECK(!observe(idle,view,center,.8,[](const Ray&)->std::optional<double>{return {};},open));
    CHECK(!observe(idle,view,center,.8,target,[](const Ray&,double){return true;}));
    CHECK(!observe(idle,view,center,.8,[](const Ray& r)->std::optional<double>{return r.distance+10;},open));
    auto broken=view;broken.forward={0,0,0};CHECK(!observe(idle,broken,center,.8,target,open));
    broken=view;broken.forward={0,0,std::numeric_limits<double>::quiet_NaN()};CHECK(!observe(idle,broken,center,.8,target,open));
    std::cout<<"managed stock attention requires current idle/hostile role, true eye cone, actual body intersection and unobstructed space\n";
}

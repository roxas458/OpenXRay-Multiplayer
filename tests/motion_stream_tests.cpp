#include "oxrmp/motion_stream.hpp"
#include "oxrmp/protocol.hpp"
#include <iostream>
#include <cmath>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"motion stream failed "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    CHECK(wire_version==18 && wire_channel(Kind::pose)==1 && wire_channel(Kind::agent_motion)==2);
    CHECK(wire_channel(Kind::quest_batch)==0 && wire_channel(Kind::agent_batch)==0 && wire_channel(Kind::ready)==0);
    MotionStream s;MotionPoint p{};
    p.look={0,0,1};p.yaw=179*pi/180.;CHECK(s.push(p,1,1000,1.0));
    p.p[0]=1;p.look={0,0,-1};p.yaw=-179*pi/180.;CHECK(s.push(p,2,1100,1.18));
    auto v=s.sample(1.19,.14);CHECK(v && v->p[0]>.4 && v->p[0]<.6);
    CHECK(std::abs(std::abs(v->yaw)-pi)<.01 && std::abs(v->look[0])>.95);
    CHECK(!s.push(p,2,1150,1.2) && !s.push(p,3,1090,1.2));
    p.p[0]=85;CHECK(s.push(p,3,1200,1.25));CHECK(s.sample(1.25,.1)->p[0]==85);
    CHECK(!s.sample(3.26,.1));s.clear();CHECK(!s.sample(3.26,.1));
    CHECK(s.push(p,1,0xfffffff0u,4.0));p.p[0]=86;CHECK(s.push(p,2,34,4.05)); // 32-bit capture time wraps
    // A joining guest can receive the cached host pose and then a current live
    // pose just 20ms apart even though they were captured 450ms apart.
    s.clear();p.p[0]=0.;CHECK(s.push(p,40,100,10.));
    p.p[0]=4.5;CHECK(s.push(p,49,550,10.02));
    const auto joined=s.sample(10.121,.100);
    CHECK(joined && std::abs(joined->p[0]-4.5)<.001); // no extra catch-up lag from the old cache
    CHECK(!s.push(p,48,500,10.15)); // no replay across the clock correction
    Message q{Kind::agent_motion,1};q.motions.push_back({18,9,7,40,{120,0,-120},-5400});
    auto b=encode(q);CHECK(!b.empty());auto decoded=decode(b.data(),b.size());CHECK(decoded && encode(*decoded)==b);
    for(std::size_t n=0;n<b.size();++n) CHECK(!decode(b.data(),n));
    q.id=3;CHECK(encode(q).empty());q.id=1;q.motions[0].baseline=10;CHECK(encode(q).empty());
    AgentState a;a.id=7;a.section=5;a.level=42;a.revision=1;a.health=1000;a.name="Host Chosen Name";
    Message meta{Kind::agent_batch,1};meta.agents={a};b=encode(meta);decoded=decode(b.data(),b.size());
    CHECK(decoded && decoded->agents.size()==1 && decoded->agents[0].name==a.name);
    meta.agents[0].name="%c[red]fake";CHECK(encode(meta).empty());meta.agents[0].name=std::string(65,'A');CHECK(encode(meta).empty());
    std::cout<<"motion streams, separate channels and v14 bounds OK\n";
}

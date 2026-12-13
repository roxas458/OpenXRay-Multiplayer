#include "oxrmp/replica.hpp"
#include <cmath>
using namespace oxrmp;
int main() {
    Replicas r;
    Message m{Kind::pose,2}; m.pose={1,{0,0,0},{0,0,1000},0};
    if(r.apply(m,0)) return 1;
    if(!r.apply({Kind::joined,2},0) || !r.apply({Kind::ready,2},0) || !r.apply(m,0)) return 2;
    m.pose.sequence=2; m.pose.position[0]=1000; m.pose.moving=1;
    if(!r.apply(m,0.1) || r.apply(m,0.1)) return 3;
    auto s=r.sample(2,0.15); if(!s || std::abs(s->position[0]-5)>0.01 || !s->moving) return 4;
    m.pose.sequence=3; m.pose.position[0]=1500;
    if(!r.apply(m,0.15)) return 7;
    s=r.sample(2,0.15); if(!s || std::abs(s->position[0]-5)>0.01) return 8;
    s=r.sample(2,0.21); if(!s || std::abs(s->position[0]-15)>0.01) return 9;
    m.pose.sequence=4; m.pose.position[0]=10000;
    if(!r.apply(m,0.25)) return 10;
    s=r.sample(2,0.25); if(!s || std::abs(s->position[0]-100)>0.01) return 11;
    if(r.visible(0.25).size()!=1 || !r.visible(4).empty()) return 6;
    m.pose.sequence=5; m.pose.position[0]=10100;
    if(!r.apply(m,4)) return 12;
    s=r.sample(2,4); if(!s || std::abs(s->position[0]-101)>0.01) return 13;
    if(!r.apply({Kind::left,2},4) || r.size()) return 5;
    return 0;
}

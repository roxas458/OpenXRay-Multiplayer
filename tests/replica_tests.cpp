#include "oxrmp/replica.hpp"
#include <cmath>
using namespace oxrmp;
int main() {
    Replicas r;
    Message m{Kind::pose,2}; m.pose={1,{0,0,0},{0,0,1000},0};
    if(r.apply(m,0)) return 1;
    if(!r.apply({Kind::joined,2},0) || !r.apply({Kind::ready,2},0) || !r.apply(m,0)) return 2;
    m.pose.sequence=2; m.pose.position[0]=1000; m.pose.moving=1;
    if(!r.apply(m,1) || r.apply(m,1)) return 3;
    auto s=r.sample(2,1.05); if(!s || std::abs(s->position[0]-5)>0.01 || !s->moving) return 4;
    if(r.visible(1.05).size()!=1 || !r.visible(4).empty()) return 6;
    if(r.sample(2,4) || !r.apply({Kind::left,2},4) || r.size()) return 5;
    return 0;
}

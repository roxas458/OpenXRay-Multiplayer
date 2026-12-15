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
    Replicas turn;
    Message rot{Kind::pose,3}; rot.pose={1,{0,0,0},{0,0,1000},0,17900,Motion::idle,Direction::forward};
    if(!turn.apply({Kind::joined,3},0) || !turn.apply({Kind::ready,3},0) || !turn.apply(rot,0)) return 14;
    rot.pose.sequence=2; rot.pose.body_yaw=-17900; rot.pose.motion=Motion::crouch_walk; rot.pose.direction=Direction::left;
    if(!turn.apply(rot,0.1)) return 15;
    auto mid=turn.sample(3,0.15);
    if(!mid || std::abs(std::abs(mid->body_yaw)-pi)>0.01 || mid->motion!=Motion::crouch_walk || mid->direction!=Direction::left) return 16;
    auto end=turn.sample(3,0.21);
    if(!end || std::abs(end->body_yaw+179*pi/180)>0.01) return 17;
    rot.pose.sequence=3; rot.pose.appearance=987; rot.pose.equipment={101,0,303}; rot.pose.health=320; if(!turn.apply(rot,0.22)) return 18;
    Message action{Kind::action,3}; action.action={1,Motion::jump};
    if(!turn.apply(action,0.23) || turn.apply(action,0.24)) return 19;
    auto active=turn.sample(3,0.24);
    if(!active || active->appearance!=987 || active->equipment!=rot.pose.equipment || active->health!=320 || active->action.motion!=Motion::jump || active->action.sequence!=1) return 20;
    auto expired=turn.sample(3,0.6); if(!expired || expired->action.sequence) return 21;
    action.action={2,Motion::landing}; if(!turn.apply(action,0.61)) return 22;
    if(!turn.apply({Kind::left,3},0.62) || turn.sample(3,0.62)) return 23;
    return 0;
}

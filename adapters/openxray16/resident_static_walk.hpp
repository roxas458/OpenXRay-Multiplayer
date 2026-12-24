#pragma once
#include "oxrmp/companion_input.hpp"
#include "xrCDB/xrCDB.h"
#include <algorithm>
#include <cmath>

namespace oxrmp::resident {
// A deliberately conservative kinematic walk in verified stock collision
// geometry. This is not a stock physics character, a navmesh or an AI agent.
// No dynamic objects can be interacted with through this seam.
namespace static_walk {
constexpr float radius=.32f,height=1.65f,speed=2.f,max_dt=.05f;
constexpr float rad=3.14159265358979323846f/18000.f;
inline bool finite(const Fvector& v){
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
}
inline bool bounded(const Fbox& b,const Fvector& p){
    return finite(b.vMin)&&finite(b.vMax)&&finite(p)&&std::abs(p.x)<100000.f&&std::abs(p.y)<100000.f&&std::abs(p.z)<100000.f&&
        p.x-radius>=b.vMin.x&&p.x+radius<=b.vMax.x&&p.z-radius>=b.vMin.z&&p.z+radius<=b.vMax.z&&
        p.y>=b.vMin.y-.01f&&p.y+height<=b.vMax.y+.01f;
}
inline bool ready(const CDB::MODEL& mesh){return mesh.get_tris_count()>=2&&mesh.get_verts_count()>=4&&mesh.get_tris()&&mesh.get_verts();}
inline bool ground(CDB::COLLIDER& q,const CDB::MODEL& mesh,Fvector& p,float up,float down){
    Fvector start=p,dir;start.y+=up;dir.set(0,-1,0);
    // No back-face culling: thin or reversed local collision triangles are
    // still obstacles. A vertical/too-steep triangle is not a floor.
    q.ray_query(CDB::OPT_ONLYNEAREST,&mesh,start,dir,up+down);
    if(!q.r_count())return false;
    const auto& hit=*q.r_begin();
    Fvector a,b,n;a.sub(hit.verts[1],hit.verts[0]);b.sub(hit.verts[2],hit.verts[0]);n.crossproduct(a,b);
    const auto norm=n.magnitude();
    if(!finite(n)||!std::isfinite(norm)||norm<.00001f||std::abs(n.y)<.85f*norm||
       !std::isfinite(hit.range)||hit.range<0||hit.range>up+down)return false;
    p.y=start.y-hit.range;return true;
}
inline bool foothold(CDB::COLLIDER& q,const CDB::MODEL& mesh,const Fbox& b,Fvector& p,float up,float down){
    // All four corners and the center must stand on contiguous approximately
    // level ground. Stairs, steep slopes and unsupported ledges stop movement.
    if(!finite(p)||!ground(q,mesh,p,up,down)||!bounded(b,p))return false;
    for(float x:{-radius,radius})for(float z:{-radius,radius}){
        Fvector s=p;s.x+=x;s.z+=z;
        if(!ground(q,mesh,s,.061f,.09f)||std::abs(s.y-p.y)>.061f)return false;
    }
    return true;
}
inline bool clear_sweep(CDB::COLLIDER& q,const CDB::MODEL& mesh,const Fvector& from,const Fvector& to){
    const auto lo=std::min(from.y,to.y)+.07f,hi=std::max(from.y,to.y)+height;
    Fvector center,half;
    center.set((from.x+to.x)/2,(lo+hi)/2,(from.z+to.z)/2);
    half.set(radius+std::abs(to.x-from.x)/2,(hi-lo)/2,radius+std::abs(to.z-from.z)/2);
    // OPT_FULL_TEST does exact triangle-vs-box checks across the complete swept
    // volume, not just rays through the center, and catches either face.
    q.box_query(CDB::OPT_FULL_TEST|CDB::OPT_ONLYFIRST,&mesh,center,half);
    return !q.r_count();
}
inline bool initialize(const CDB::MODEL& mesh,const Fbox& b,Fvector& anchor){
    if(!ready(mesh))return false;
    CDB::COLLIDER q;
    return foothold(q,mesh,b,anchor,.22f,.65f)&&clear_sweep(q,mesh,anchor,anchor);
}
struct Step{Fvector foot;bool moved{};};
inline std::optional<Step> advance(const CDB::MODEL& mesh,const Fbox& bounds,const Fvector& from,
                                   const companion_input::Move& m,float dt){
    if(!ready(mesh)||!bounded(bounds,from)||!companion_input::valid(m)||!std::isfinite(dt)||dt<0||dt>max_dt)return {};
    CDB::COLLIDER q;
    Fvector old=from;
    if(!foothold(q,mesh,bounds,old,.06f,.06f)||std::abs(old.y-from.y)>.01f||!clear_sweep(q,mesh,old,old))return {};
    const auto yaw=m.yaw*rad;const float travel=dt*speed/100.f;
    Fvector next=old;
    next.x+=travel*(std::sin(yaw)*m.forward+std::cos(yaw)*m.side);
    next.z+=travel*(std::cos(yaw)*m.forward-std::sin(yaw)*m.side);
    if(!finite(next))return {};
    if(!foothold(q,mesh,bounds,next,.06f,.06f)||!clear_sweep(q,mesh,old,next))return Step{from,false};
    // Foot y is part of the bounded step as well.
    if(std::abs(next.y-from.y)>.061f)return Step{from,false};
    return Step{next,next.distance_to_sqr(from)>1.e-8f};
}
} // namespace static_walk
} // namespace oxrmp::resident

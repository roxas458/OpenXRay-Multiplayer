#pragma once
#include "resident_static_walk.hpp"
#include <cstdint>
#include <optional>

// Ground rules for a waiting guest only. The walking rules in
// resident_static_walk.hpp need almost flat ground, which open terrain seldom
// has. A waiting guest never walks: it only marks where the real native
// character will start, and the stock physics controller takes over from
// there. So real ground, room for a body and a clear line to the host are
// enough. `solid(material)` tells which static triangles a character collides
// with: grass, bushes and water surfaces do not count.
namespace oxrmp::resident::placement {
constexpr float min_normal=.7f; // about 45 degrees
constexpr float step=.5f;       // room is checked above steps and slopes
constexpr float ledge=.5f;      // every corner needs ground this close
constexpr float rise=.9f;       // allowed height difference from the host

template<class Solid>bool ground(CDB::COLLIDER& q,const CDB::MODEL& mesh,Fvector& p,float up,float down,Solid solid){
    Fvector start=p,dir;start.y+=up;dir.set(0,-1,0);
    q.ray_query(0,&mesh,start,dir,up+down);
    const CDB::RESULT* hit=nullptr;
    for(std::size_t i=0;i<q.r_count();++i){
        const auto& r=q.r_begin()[i];
        if(solid(r.material)&&(!hit||r.range<hit->range))hit=&r;
    }
    if(!hit)return false;
    Fvector a,b,n;a.sub(hit->verts[1],hit->verts[0]);b.sub(hit->verts[2],hit->verts[0]);n.crossproduct(a,b);
    const auto norm=n.magnitude();
    if(!static_walk::finite(n)||!std::isfinite(norm)||norm<.00001f||std::abs(n.y)<min_normal*norm||
       !std::isfinite(hit->range)||hit->range<0||hit->range>up+down)return false;
    p.y=start.y-hit->range;return true;
}
template<class Solid>bool standable(const CDB::MODEL& mesh,const Fbox& bounds,const Fvector& p,Solid solid){
    using static_walk::radius;using static_walk::height;
    if(!static_walk::ready(mesh)||!static_walk::bounded(bounds,p))return false;
    CDB::COLLIDER q;
    Fvector under=p;
    if(!ground(q,mesh,under,.1f,.1f,solid)||std::abs(under.y-p.y)>.05f)return false;
    for(float x:{-radius,radius})for(float z:{-radius,radius}){
        Fvector corner=p;corner.x+=x;corner.z+=z;
        if(!ground(q,mesh,corner,ledge,ledge,solid))return false;
    }
    Fvector center=p,half;center.y+=(step+height)/2;half.set(radius,(height-step)/2,radius);
    q.box_query(CDB::OPT_FULL_TEST,&mesh,center,half);
    for(std::size_t i=0;i<q.r_count();++i)if(solid(q.r_begin()[i].material))return false;
    return true;
}
// No wall, fence or floor between the host and the spot.
template<class Solid>bool reachable(CDB::COLLIDER& q,const CDB::MODEL& mesh,const Fvector& host,const Fvector& at,Solid solid){
    for(float above:{.7f,1.4f}){
        Fvector from=host,dir;from.y+=above;dir.sub(at,host);
        const float length=dir.magnitude();
        if(!std::isfinite(length)||length<.01f)return false;
        dir.mul(1.f/length);
        q.ray_query(0,&mesh,from,dir,length);
        for(std::size_t i=0;i<q.r_count();++i)if(solid(q.r_begin()[i].material))return false;
    }
    return true;
}
// How many candidates each rule turned down, for the join log.
struct Refused{unsigned ground{},room{},wall{},taken{};};
// Nearest ring first; in one ring, the height closest to the host's.
template<class Solid,class Free>std::optional<Fvector> nearby(const CDB::MODEL& mesh,const Fbox& bounds,const Fvector& host,
                                                              Solid solid,Free free,Refused& why){
    if(!static_walk::ready(mesh)||!static_walk::finite(host))return {};
    CDB::COLLIDER q;
    constexpr unsigned turns=16;
    constexpr float turn=6.28318530718f/turns;
    for(float distance:{1.2f,1.8f,2.4f,3.f,3.8f}){
        std::optional<Fvector> best;
        for(unsigned i=0;i<turns;++i){
            Fvector at=host;at.x+=distance*std::cos(turn*i);at.z+=distance*std::sin(turn*i);
            if(!ground(q,mesh,at,rise,rise,solid)){++why.ground;continue;}
            if(best&&std::abs(at.y-host.y)>=std::abs(best->y-host.y))continue;
            if(!standable(mesh,bounds,at,solid)){++why.room;continue;}
            if(!reachable(q,mesh,host,at,solid)){++why.wall;continue;}
            if(!free(at)){++why.taken;continue;}
            best=at;
        }
        if(best)return best;
    }
    return {};
}
}

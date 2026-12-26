#pragma once
#include "resident_static_walk.hpp"
#include "xrCDB/ISpatial.h"
#include "xrEngine/xr_collide_form.h"
#include "xrEngine/xr_object.h"
#include "xrEngine/IGame_Persistent.h"
#include <array>
namespace oxrmp::resident::dynamic_walk {
// The registered stock spatial sphere is an actual engine bounding volume,
// not a made-up NPC hitbox. It is conservative (especially for doors and
// large irregular objects). Never call _RayQuery (bone updates), a physics
// collision getter (may allocate a body), or any gameplay callback.
constexpr float skin=.08f;
inline Fbox swept(const Fvector& a,const Fvector& b,float padding=skin){
    Fbox box;const auto r=static_walk::radius+padding;
    box.set(std::min(a.x,b.x)-r,std::min(a.y,b.y)-padding,std::min(a.z,b.z)-r,
        std::max(a.x,b.x)+r,std::max(a.y,b.y)+static_walk::height+padding,std::max(a.z,b.z)+r);
    return box;
}
inline double distance_sq(const Fbox& b,const Fvector& p){
    const auto x=double(p.x)-std::clamp(p.x,b.vMin.x,b.vMax.x);
    const auto y=double(p.y)-std::clamp(p.y,b.vMin.y,b.vMax.y);
    const auto z=double(p.z)-std::clamp(p.z,b.vMin.z,b.vMax.z);
    return x*x+y*y+z*z;
}
inline bool bounded_point(const Fvector& p){
    return static_walk::finite(p)&&std::abs(p.x)<100000.f&&std::abs(p.y)<100000.f&&std::abs(p.z)<100000.f;
}
inline bool retreat(const Fvector& a,const Fvector& b,const Fsphere& obstacle){
    const auto old=swept(a,a),next=swept(b,b);const auto r2=double(obstacle.R)*obstacle.R;
    const auto d0=distance_sq(old,obstacle.P),d1=distance_sq(next,obstacle.P);
    if(d0>r2)return false; // no pre-existing collision: never enter the swept blocker
    if(d1>d0+1.e-7)return true;
    if(d0>1.e-7||d1>1.e-7)return false;
    // When the center is already inside the body box, separation is zero.
    // Permit only a short outward step, not movement farther into the obstacle.
    Fvector c0,c1;old.getcenter(c0);next.getcenter(c1);
    return c1.distance_to_sqr(obstacle.P)>c0.distance_to_sqr(obstacle.P)+1.e-7f;
}
template<class Filter>bool allows(ISpatial_DB& space,const Fvector& from,const Fvector& to,Filter use){
    if(!space.m_root||!bounded_point(from)||!bounded_point(to))return false;
    const auto volume=swept(from,to);Fvector center,half;volume.get_CD(center,half);
    xr_vector<ISpatial*> rows;space.q_box(rows,0,STYPE_COLLIDEABLE,center,half);
    for(auto* row:rows){
        if(!row||!use(*row))continue;
        const auto& d=row->GetSpatialData();const auto& s=d.sphere;
        if(!d.node_ptr||d.space!=&space||!bounded_point(s.P)||!std::isfinite(s.R)||s.R<=0.f)return false;
        if(distance_sq(volume,s.P)<=double(s.R)*s.R&&!retreat(from,to,s))return false;
    }
    return true;
}
inline bool stock_blocker(ISpatial& row){
    // Query only already registered, enabled, live stock object collision
    // forms. Ignore trigger/event shapes, attached inventory and render-only
    // remote proxies. The source of the object is the host spatial tree, not
    // an ID, object section or target supplied by a peer.
    auto* o=row.dcast_GameObject();
    if(!o||o->getDestroy()||!o->getReady()||!o->getEnabled()||o->H_Parent())return false;
    const auto* form=o->GetCForm();return form&&form->Owner()==o&&form->Type()==cftObject;
}
inline bool host_allows(const Fvector& from,const Fvector& to){
    return g_pGamePersistent&&allows(g_pGamePersistent->SpatialSpace,from,to,stock_blocker);
}
struct Reservations {
    std::array<Fvector,7> position{};
    std::size_t count{};
    bool complete_=true;
    void invalidate()noexcept{complete_=false;}
    bool complete()const noexcept{return complete_;}
    bool add(const Fvector& p){
        if(!complete_||count>=position.size()||!bounded_point(p)){invalidate();return false;}
        position[count++]=p;return true;
    }
    // A real managed solver can move into an approximate pending body
    // between owner frames. Do not trap that pending body forever: an
    // existing overlap permits only a monotonically outward horizontal
    // step. New starts or motion through a different body stay blocked.
    static bool retreat_peer(const Fvector& from,const Fvector& to,const Fvector& peer){
        if(!swept(from,from).intersect(swept(peer,peer,0.f)))return false;
        const double x=double(from.x)-peer.x,z=double(from.z)-peer.z;
        const double dx=double(to.x)-from.x,dz=double(to.z)-from.z;
        const double radial=x*dx+z*dz;
        return radial>=0.&&2.*radial+dx*dx+dz*dz>1.e-7;
    }
    bool allows(const Fvector& from,const Fvector& to)const{
        if(!complete_||!bounded_point(from)||!bounded_point(to))return false;
        const auto path=swept(from,to);
        for(std::size_t i=0;i<count;++i)
            if(path.intersect(swept(position[i],position[i],0.f))&&!retreat_peer(from,to,position[i]))return false;
        return true;
    }
};
template<class Free>std::optional<Fvector> nearby_spawn(const CDB::MODEL& mesh,const Fbox& bounds,Fvector host,Free free){
    if(!static_walk::initialize(mesh,bounds,host))return {};
    CDB::COLLIDER q;
    // Start next to (not inside) the actual host's registered body. Keep
    // candidates on the same small static walkable region: no through-wall
    // spawn or arbitrary peer coordinate. Each candidate gets a fresh check.
    constexpr float diagonal=.70710678118f;
    constexpr float dirs[][2]={{1,0},{diagonal,diagonal},{0,1},{-diagonal,diagonal},{-1,0},{-diagonal,-diagonal},{0,-1},{diagonal,-diagonal}};
    for(float distance:{1.2f,1.8f,2.4f,3.f})for(const auto& dir:dirs){
        Fvector at=host;at.x+=distance*dir[0];at.z+=distance*dir[1];
        if(static_walk::initialize(mesh,bounds,at)&&std::abs(at.y-host.y)<=.12f&&
           static_walk::clear_sweep(q,mesh,host,at)&&free(at))return at;
    }
    return {};
}
}

#pragma once
#include "resident_actor.hpp"
#include <algorithm>
#include <cmath>

namespace oxrmp::resident {
namespace reach_geometry {
// The private body's eye is derived from its host-owned upright collision
// volume and accepted typed yaw/pitch. No input ray, target, ID or position
// from a guest participates in this test.
struct Eye{Fvector foot,origin,direction;};
inline std::optional<Eye> from_body(const Body& body){
    const auto at=body.walk_position();if(!at)return {};
    const auto yaw=body.walk_yaw()*static_walk::rad,pitch=body.walk_pitch()*static_walk::rad;
    Eye out;out.foot=out.origin=*at;out.origin.y+=static_walk::height-.1f;
    const auto h=std::cos(pitch);out.direction.set(std::sin(yaw)*h,std::sin(pitch),std::cos(yaw)*h);
    return dynamic_walk::bounded_point(out.origin)&&static_walk::finite(out.direction)?std::optional<Eye>(out):std::nullopt;
}
constexpr float reach_metres=2.f,aim_cosine=.65f;
inline bool in_range(const Eye& eye,const Fvector& target_foot){
    return dynamic_walk::bounded_point(eye.foot)&&dynamic_walk::bounded_point(target_foot)&&
        eye.foot.distance_to_sqr(target_foot)<=reach_metres*reach_metres;
}
inline bool sphere_hits(const Fsphere& sphere,const Fvector& start,const Fvector& direction,float length){
    Fvector relative;relative.sub(sphere.P,start);
    const auto along=std::clamp(relative.dotproduct(direction),0.f,length);
    Fvector nearest;nearest.mad(start,direction,along);
    return nearest.distance_to_sqr(sphere.P)<=sphere.R*sphere.R;
}
template<class Filter>bool visible(const CDB::MODEL& mesh,const Fbox& bounds,ISpatial_DB& space,const Eye& eye,
                                   const Fvector& foot,const Fvector& target,Filter filter){
    if(!static_walk::ready(mesh)||!space.m_root||!in_range(eye,foot)||!dynamic_walk::bounded_point(target)||
       !dynamic_walk::bounded_point(eye.origin)||!static_walk::finite(eye.direction)||
       !bounds.contains(eye.origin)||!bounds.contains(target))return false;
    Fvector delta;delta.sub(target,eye.origin);const float distance=delta.magnitude();
    if(!std::isfinite(distance)||distance<.025f||distance>3.f)return false;
    delta.mul(1.f/distance);
    if(delta.dotproduct(eye.direction)<aim_cosine)return false;
    // Query genuine local static collision, including back faces. A target
    // on the native floor is allowed; only an intervening triangle blocks.
    CDB::COLLIDER ray;ray.ray_query(CDB::OPT_ONLYNEAREST,&mesh,eye.origin,delta,distance-.015f);
    if(ray.r_count())return false;
    // Dynamic obstruction is deliberately conservative, using registered
    // stock spheres through the real spatial DB; never ray-query bones or
    // call physics/get-animation-collision/AI/event handlers.
    Fvector center,half;center.add(eye.origin,target).mul(.5f);half.sub(target,eye.origin);
    half.set(std::abs(half.x)*.5f+.02f,std::abs(half.y)*.5f+.02f,std::abs(half.z)*.5f+.02f);
    xr_vector<ISpatial*> rows;space.q_box(rows,0,STYPE_COLLIDEABLE,center,half);
    for(auto* row:rows)if(row&&filter(*row)){
        const auto& d=row->GetSpatialData();const auto& s=d.sphere;
        if(!d.node_ptr||d.space!=&space||!dynamic_walk::bounded_point(s.P)||!std::isfinite(s.R)||s.R<=0.f)return false;
        if(sphere_hits(s,eye.origin,delta,distance))return false;
    }
    return true;
}
inline bool native_visible(const Eye& eye,const Fvector& feet,const Fvector& target,const IGameObject* actual=nullptr){
    if(!g_pGamePersistent||!g_pGameLevel)return false;
    const auto* mesh=Level().ObjectSpace.GetStaticModel();
    if(!mesh)return false;
    return visible(*mesh,Level().ObjectSpace.GetBoundingVolume(),g_pGamePersistent->SpatialSpace,eye,feet,target,
        [actual](ISpatial& row){return (!actual||row.dcast_GameObject()!=actual)&&dynamic_walk::stock_blocker(row);});
}
}
}

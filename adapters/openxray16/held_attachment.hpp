#pragma once
#include "xrCore/_matrix.h"
#include <cmath>
namespace oxrmp::held {
inline bool finite_vector(const Fvector& v) { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z); }
inline bool finite_matrix(const Fmatrix& m) {return finite_vector(m.i)&&finite_vector(m.j)&&finite_vector(m.k)&&finite_vector(m.c);}
// CWeapon::UpdateXForm / UpdatePosition, on a standalone third-person model.
// Never fall back to a model-space hand position as if it were a world position.
inline bool attach_frame(const Fmatrix& body,const Fmatrix& right,const Fmatrix& other,const Fmatrix& offset,Fmatrix& world) {
    if(!finite_matrix(body)||!finite_matrix(right)||!finite_matrix(other)||!finite_matrix(offset)) return false;
    Fvector forward,lateral,up; forward.sub(other.c,right.c);
    if(forward.square_magnitude()<1.e-8f) return false;
    forward.normalize(); lateral.crossproduct(right.j,forward);
    if(lateral.square_magnitude()<1.e-8f) return false;
    lateral.normalize(); up.crossproduct(forward,lateral);up.normalize();
    Fmatrix grip,world_grip; grip.set(lateral,up,forward,right.c);
    world_grip.mul_43(body,grip); world.mul_43(world_grip,offset); return finite_matrix(world);
}
// Exact stock_mount uses the original CWeapon::UpdateXForm basis (the
// stock lateral vector is NOT normalized a second time). Degenerate
// native fallback is deliberately not represented as a proven mount.
inline bool attach_stock_frame(const Fmatrix& body,const Fmatrix& right,const Fmatrix& other,const Fmatrix& offset,Fmatrix& world) {
    if(!finite_matrix(body)||!finite_matrix(right)||!finite_matrix(other)||!finite_matrix(offset))return false;
    Fvector forward,lateral,up;forward.sub(other.c,right.c);
    if(forward.square_magnitude()<1.e-8f)return false;
    forward.normalize();lateral.crossproduct(right.j,forward);
    if(lateral.square_magnitude()<1.e-8f)return false;
    up.crossproduct(forward,lateral);up.normalize();
    Fmatrix grip,world_grip;grip.set(lateral,up,forward,right.c);
    world_grip.mul_43(body,grip);world.mul(world_grip,offset);return finite_matrix(world);
}

}

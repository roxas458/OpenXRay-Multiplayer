#pragma once
#include "xrCDB/ISpatial.h"
#include "xrCore/_matrix.h"
#include "xrCore/_fbox.h"
#include <cmath>

namespace oxrmp::visual {
// A newly spawned or reposed skeleton can momentarily have empty render bounds.
// The portal frustum uses the sphere; HOM uses the box. Repair the instance's
// own pair together rather than advertising a proxy that still fails occlusion.
inline void prepare_actor_bounds(Fbox& box,Fsphere& sphere) {
    const auto finite=[](const Fvector& v){ return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); };
    const bool box_ok=finite(box.vMin) && finite(box.vMax) && box.is_valid() &&
        (box.vMax.x>box.vMin.x || box.vMax.y>box.vMin.y || box.vMax.z>box.vMin.z);
    if(!finite(sphere.P) || !std::isfinite(sphere.R) || sphere.R<=0.f) {
        if(box_ok) box.getsphere(sphere.P,sphere.R);
        else { sphere.P.set(0.f,0.9f,0.f); sphere.R=2.f; }
    }
    if(!box_ok) {
        box.vMin.set(sphere.P.x-sphere.R,sphere.P.y-sphere.R,sphere.P.z-sphere.R);
        box.vMax.set(sphere.P.x+sphere.R,sphere.P.y+sphere.R,sphere.P.z+sphere.R);
    }
}
// Match CGameObject::Center/Radius, using the *animated* mesh bounds. The
// octree and sector lookup must describe the same pose that the renderer draws.
inline void sync_actor_spatial(SpatialBase& object,const Fmatrix& transform,const Fsphere& model) {
    auto& spatial=object.spatial;
    transform.transform_tiny(spatial.sphere.P,model.P);
    spatial.sphere.R=model.R;
    if(!spatial.node_ptr) object.spatial_register(); else object.spatial_move();
    if(spatial.sector_id==IRender_Sector::INVALID_SECTOR_ID)
        spatial.type|=STYPEFLAG_INVALIDSECTOR;
}
}

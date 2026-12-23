#pragma once
#include "actor_spatial.hpp"
#include <cmath>

namespace oxrmp::ground_render {
// The ground model's own box and sphere drive XR's render octree. Using a
// player-sized fallback would incorrectly keep small supplies inside portals.
inline bool place_bounds(SpatialBase& item,const Fmatrix& transform,const Fbox& box,Fsphere model) {
    const auto finite=[](const Fvector& v){return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);};
    if(!finite(transform.c) || !finite(box.vMin) || !finite(box.vMax) || !box.is_valid()) {
        item.spatial_unregister();return false;
    }
    if(!finite(model.P) || !std::isfinite(model.R) || model.R<=0.f) box.getsphere(model.P,model.R);
    if(!finite(model.P) || !std::isfinite(model.R) || model.R<=0.f || model.R>5.f) {
        item.spatial_unregister();return false;
    }
    visual::sync_actor_spatial(item,transform,model);
    return true;
}
}

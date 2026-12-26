#pragma once
#include "actor_spatial.hpp"
#include "ground_target.hpp"
#include <cmath>

namespace oxrmp::ground_render {
enum class BoundsKind {small_item,physical_prop};
// The ground model's own box and sphere drive XR's render octree. Using a
// player-sized fallback would incorrectly keep small supplies inside portals.
inline bool place_bounds(SpatialBase& item,const Fmatrix& transform,const Fbox& box,Fsphere model,BoundsKind kind=BoundsKind::small_item) {
    const auto finite=[](const Fvector& v){return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);};
    if(!finite(transform.c) || !finite(box.vMin) || !finite(box.vMax) || !box.is_valid()) {
        item.spatial_unregister();return false;
    }
    if(!finite(model.P) || !std::isfinite(model.R) || model.R<=0.f) box.getsphere(model.P,model.R);
    // A verified installed physical skeletal gate/prop may have a much
    // larger native sphere than a ground medkit. Never enlarge small loot.
    const float limit=kind==BoundsKind::physical_prop?50.f:5.f;
    if(!finite(model.P) || !std::isfinite(model.R) || model.R<=0.f || model.R>limit) {
        item.spatial_unregister();return false;
    }
    visual::sync_actor_spatial(item,transform,model);
    return true;
}
// Use the visual's own translated world bounds, not its origin or a fixed label
// radius. A failed/unregistered item may never describe a HUD target.
inline bool target_bounds(const SpatialBase& item,const Fmatrix& transform,const Fbox& local,ground_target::Row& row){
    if(!item.spatial.node_ptr||!local.is_valid())return false;
    Fbox b;b.xform(local,transform);
    row.low={b.vMin.x,b.vMin.y,b.vMin.z};row.high={b.vMax.x,b.vMax.y,b.vMax.z};
    return true;
}

}

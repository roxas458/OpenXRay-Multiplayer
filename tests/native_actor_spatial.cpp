// No renderer, saves or retail assets. Exercise the exact broad-phase query
// used by the pinned main render pass and the production proxy bounds update.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/_fbox.h"
#include "xrCDB/ISpatial.h"
#include "xrCDB/Frustum.h"
#include "actor_spatial.hpp"
#include <cstdio>
#include <limits>

namespace {
bool check() {
    ISpatial_DB world("OXRMP test");
    Fbox level; level.set(-128.f,-128.f,-128.f,128.f,128.f,128.f);
    world.initialize(level);
    // Slice x=[19.5,20.5]. The origin of the rig is outside; its model is inside.
    Fplane planes[2];
    planes[0].n.set(1.f,0.f,0.f); planes[0].d=-20.5f;
    planes[1].n.set(-1.f,0.f,0.f); planes[1].d=19.5f;
    CFrustum frustum; frustum.CreateFromPlanes(planes,2);
    xr_vector<ISpatial*> result;
    auto in_view=[&](ISpatial* expected) {
        world.q_frustum(result,0,STYPE_RENDERABLE,frustum);
        return expected ? result.size()==1 && result.front()==expected : result.empty();
    };
    {
        SpatialBase proxy(world); proxy.spatial.type=STYPE_RENDERABLE;
        Fmatrix transform; transform.identity(); transform.c.set(16.f,2.f,8.f);
        Fsphere mesh; mesh.P.set(4.f,1.f,0.f); mesh.R=0.25f;
        oxrmp::visual::sync_actor_spatial(proxy,transform,mesh);
        if(!in_view(&proxy) || world.Stats.ObjectCount!=1) return false;
        // Unsuccessful sector lookup must be scheduled again even if stationary.
        proxy.spatial_updatesector(IRender_Sector::INVALID_SECTOR_ID);
        oxrmp::visual::sync_actor_spatial(proxy,transform,mesh);
        if(!(proxy.spatial.type&STYPEFLAG_INVALIDSECTOR) || !in_view(&proxy)) return false;
        transform.c.x=-32.f;
        oxrmp::visual::sync_actor_spatial(proxy,transform,mesh);
        if(!in_view(nullptr) || world.Stats.ObjectCount!=1) return false;
        // An uninitialized rig should still have finite broad-phase bounds.
        Fbox render_box; render_box.invalidate();
        oxrmp::visual::prepare_actor_bounds(render_box,mesh);
        if(!render_box.contains(mesh.P) || mesh.P.x!=4.f || mesh.R!=0.25f) return false;
        mesh.R=std::numeric_limits<float>::quiet_NaN();
        oxrmp::visual::prepare_actor_bounds(render_box,mesh);
        if(!(mesh.R>0.f) || mesh.P.x!=4.f) return false;
        mesh.R=0.f; render_box.invalidate(); transform.c.x=20.f;
        oxrmp::visual::prepare_actor_bounds(render_box,mesh);
        if(!render_box.is_valid() || !render_box.contains(mesh.P)) return false;
        oxrmp::visual::sync_actor_spatial(proxy,transform,mesh);
        if(!in_view(&proxy) || !(proxy.spatial.sphere.R>0.f)) return false;
    }
    return world.Stats.ObjectCount==0 && in_view(nullptr);
}
}
int main() {
    if(!check()) { std::fputs("native actor spatial test FAILED\n",stderr); return 1; }
    std::puts("native actor spatial: frustum entry/move, retry, fallback and unregister passed");
    return 0;
}

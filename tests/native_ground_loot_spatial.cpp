// Actual pinned renderer's broad-phase ISpatial_DB, without an installed retail
// asset or a graphics driver. This is not a GPU draw / retail playthrough.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCDB/ISpatial.h"
#include "xrCDB/Frustum.h"
#include "ground_loot_spatial.hpp"
#include <cstdio>
#include <limits>
int main() {
    ISpatial_DB db("OXRMP ground items");
    Fbox level;level.set(-128.f,-128.f,-128.f,128.f,128.f,128.f);db.initialize(level);
    Fplane planes[2];planes[0].n.set(1.f,0.f,0.f); planes[0].d=-10.55f;
    planes[1].n.set(-1.f,0.f,0.f);planes[1].d=10.30f;
    CFrustum frustum;frustum.CreateFromPlanes(planes,2);
    xr_vector<ISpatial*> result;
    auto visible=[&](ISpatial* expected){
        db.q_frustum(result,0,STYPE_RENDERABLE,frustum);
        return expected ? result.size()==1 && result.front()==expected : result.empty();
    };
    {
        SpatialBase drop(db);drop.spatial.type=STYPE_RENDERABLE;
        Fmatrix world;world.identity();world.c.set(10,0,0);
        Fbox box;box.set(.31f,-.1f,-.1f,.49f,.1f,.1f);
        Fsphere small;small.P.set(.4f,0.f,0.f);small.R=.19f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,small) || !visible(&drop))return 1;
        if(drop.spatial.sphere.R!=small.R || drop.spatial.sphere.R>=1.f)return 2;
        world.c.x=-30.f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,small) || !visible(nullptr))return 3;
        small.R=std::numeric_limits<float>::quiet_NaN();world.c.x=10.f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,small) || !visible(&drop) ||
           !(drop.spatial.sphere.R>0.f && drop.spatial.sphere.R<.2f))return 4;
        box.invalidate();
        if(oxrmp::ground_render::place_bounds(drop,world,box,small) || !visible(nullptr) || db.Stats.ObjectCount)return 5;
    }
    std::puts("native ground meshes: narrow real frustum, move, own fallback bounds, unregister passed");
    return 0;
}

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
        Fsphere drop_sphere;drop_sphere.P.set(.4f,0.f,0.f);drop_sphere.R=.19f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,drop_sphere) || !visible(&drop))return 1;
        if(drop.spatial.sphere.R!=drop_sphere.R || drop.spatial.sphere.R>=1.f)return 2;
        oxrmp::ground_target::Row row;row.owner=2;row.token=42;
        if(!oxrmp::ground_render::target_bounds(drop,world,box,row))return 6;
        std::vector<oxrmp::ground_target::Row> rows{row};
        if(!oxrmp::ground_target::nearest(rows,{9.f,0.f,0.f},{1.f,0.f,0.f},3.f)||
           oxrmp::ground_target::nearest(rows,{9.f,0.f,0.f},{1.f,0.f,0.f},1.f))return 7;
        world.c.x=-30.f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,drop_sphere) || !visible(nullptr))return 3;
        if(!oxrmp::ground_render::target_bounds(drop,world,box,rows[0])||
           oxrmp::ground_target::nearest(rows,{9.f,0.f,0.f},{1.f,0.f,0.f},3.f))return 8;
        drop_sphere.R=std::numeric_limits<float>::quiet_NaN();world.c.x=10.f;
        if(!oxrmp::ground_render::place_bounds(drop,world,box,drop_sphere) || !visible(&drop) ||
           !(drop.spatial.sphere.R>0.f && drop.spatial.sphere.R<.2f))return 4;
        box.invalidate();
        if(oxrmp::ground_render::place_bounds(drop,world,box,drop_sphere) || !visible(nullptr) || db.Stats.ObjectCount)return 5;
        if(oxrmp::ground_render::target_bounds(drop,world,box,row))return 9;
    }
    {
        // Ordinary ground supplies remain small. A real installed skeletal
        // physical gate can be >5m; use its own bounding sphere rather than
        // wrongly omitting it with the ground-supply admission ceiling.
        SpatialBase prop(db);prop.spatial.type=STYPE_RENDERABLE;
        Fmatrix world;world.identity();world.c.set(10,0,0);
        Fbox box;box.set(-6.f,-.2f,-.2f,6.f,.2f,.2f);
        Fsphere sphere;sphere.P.set(0,0,0);sphere.R=6.01f;
        using Kind=oxrmp::ground_render::BoundsKind;
        if(oxrmp::ground_render::place_bounds(prop,world,box,sphere)||db.Stats.ObjectCount)return 10;
        if(!oxrmp::ground_render::place_bounds(prop,world,box,sphere,Kind::physical_prop)||!visible(&prop)||prop.spatial.sphere.R!=sphere.R)return 11;
        sphere.R=51.f;
        if(oxrmp::ground_render::place_bounds(prop,world,box,sphere,Kind::physical_prop)||db.Stats.ObjectCount)return 12;
    }
    std::puts("native ground meshes: narrow real frustum, move, own fallback bounds, unregister passed");
    return 0;
}

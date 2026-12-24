// Actual stock CSE constructors, local synthetic INI, no playable frontend.
#include "StdAfx.h"
#include "resident_actor.hpp"
#include "xrServerEntities/clsid_game.h"
#include <cstdio>
#include <type_traits>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
namespace {
constexpr auto fixture_class=xray::make_clsid("OX_RESID");
struct NoSpawn final:CObjectItemAbstract{
    NoSpawn():CObjectItemAbstract(fixture_class,"resident_test_actor"){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{std::abort();}
    CSE_Abstract* server_object(LPCSTR)const override{std::abort();}
};
struct Catalog final:CObjectFactory {void enable(){add(xr_new<NoSpawn>());}};
}
int main(){
    using namespace oxrmp;
    static_assert(!std::is_convertible_v<resident::Body*,CSE_Abstract*>);
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    int rc=0;{
        // If constructor accidentally follows the optional normal `custom_data`
        // path it would access the nonexistent ALife/FS in this test process.
        static char config[]="[actor]\nclass=OX_RESID\nef_creature_type=1\nmax_item_mass=35\ncustom_data=not-mounted-in-this-fixture\n";
        IReader reader(config,sizeof(config)-1);CInifile settings(&reader);pSettings=&settings;
        auto* cat=xr_new<Catalog>();g_object_factory=cat;cat->enable();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        Fvector spawn;spawn.set(1,2,3);
        if(resident::Body::at_host(spawn,xray::make_clsid("WRONG   ")))rc=1;
        auto first=resident::Body::at_host(spawn,fixture_class),second=resident::Body::at_host(spawn,fixture_class);
        if(!first||!second||first==second||!first->detached()||!second->detached())rc=2;
        if(!rc){
            native::RemoteView view{};view.id=22;view.health=1000;view.position={4,5,6};view.body_yaw=1.5f;view.pose_age_s=.1;
            if(!first->present(view)||first->position().x!=4||second->position().x!=1)rc=3;
            view.position[0]=45;view.pose_age_s=3.;if(first->present(view)||first->position().x!=4)rc=4;
            view.pose_age_s=0.;view.health=0;if(first->present(view)||g_actor||g_pGameLevel||g_ai_space||pSettings!=&settings)rc=5;
        }
        // Native CDB: floor ending at x=3 and a thin vertical wall at x=1.
        // Triangles have arbitrary orientation and are never stock scene entities.
        Fvector v[8];v[0].set(-3,0,-3);v[1].set(3,0,-3);v[2].set(3,0,3);v[3].set(-3,0,3);
        v[4].set(1,0,-3);v[5].set(1,3,-3);v[6].set(1,3,0);v[7].set(1,0,0);
        CDB::TRI tri[4]{};const unsigned faces[4][3]={{0,1,2},{0,2,3},{4,5,6},{4,6,7}};
        for(unsigned i=0;i<4;++i)for(unsigned j=0;j<3;++j)tri[i].verts[j]=faces[i][j];
        CDB::MODEL mesh;mesh.build(v,8,tri,4);
        Fbox bounds;bounds.vMin.set(-3,-.1f,-3);bounds.vMax.set(3,3,3);
        Fvector foot;foot.set(0,.1f,-1);
        auto walker=resident::Body::at_host(foot,fixture_class);
        auto walker2=resident::Body::at_host(foot,fixture_class);
        if(!rc){
            // Deliberately poison the legacy presentation; first native input must
            // begin at the host-provided anchor rather than the guest report.
            native::RemoteView remote{};remote.id=5;remote.health=1;remote.position={2,0,2};remote.pose_age_s=.1;
            if(!walker||!walker2||!walker->present(remote))rc=7;
            companion_input::Move east{100,0,9000,0};
            if(!walker->drive(mesh,bounds,east,.05f)||!walker->walk_position()||
                std::abs(walker->position().x-.1f)>.005f||std::abs(walker->position().y)>.005f||
                walker2->walk_position())rc=8;
            for(int i=0;i<25&&!rc;++i)if(!walker->drive(mesh,bounds,east,.05f))rc=9;
            if(!rc&&(walker->position().x>=.69f||walker->position().x<.58f))rc=10;
            const auto prior=walker->position();
            if(walker->drive(mesh,bounds,east,10.f)||walker->drive(mesh,bounds,{101,0,0,0},.05f)||
                walker->position().distance_to(prior)>.001f)rc=11;
            remote.position={99,99,99};remote.health=1;if(!walker->present(remote)||
                remote.position[0]!=walker->position().x||remote.health!=1000)rc=12;
            // Another independent body in the open region cannot walk off the floor.
            foot.set(2.4f,0,1);auto cliff=resident::Body::at_host(foot,fixture_class);
            for(int i=0;i<25&&!rc;++i)if(!cliff||!cliff->drive(mesh,bounds,east,.05f))rc=13;
            if(!rc&&(cliff->position().x>2.69f||cliff->position().x<2.5f))rc=14;
        }
        first.reset();second.reset();if(g_actor||g_pGameLevel||g_ai_space)rc=6;
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_HOST_RESIDENT_OK: distinct non-saving CSEs, stock swept geometry blocks wall/ledge, host pose replaces peer report");
    else std::fprintf(stderr,"NATIVE_HOST_RESIDENT_FAILED: check %d\n",rc);
    return rc;
}

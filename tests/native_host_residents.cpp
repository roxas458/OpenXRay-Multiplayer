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
        first.reset();second.reset();if(g_actor||g_pGameLevel||g_ai_space)rc=6;
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_HOST_RESIDENT_OK: two distinct non-saving CSEs, verified presentation, no stock actor factory/IDs/AI access");
    return rc;
}

// Real stock detached condition/camera, Game/PlayerState, character-controller,
// material/step/empty sound resource constructors. No ODE world or body.
#include "StdAfx.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/defines.h"
#include "xrPhysics/IPHWorld.h"
#include "prepared_guest_actor.hpp"
#include "prepared_guest_game_context.hpp"
#include <cstdio>
IGame_Persistent::IGame_Persistent() : pEnvironment(nullptr), m_pGShaderConstants(nullptr) {}
IGame_Persistent::~IGame_Persistent() = default;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native prepared physics line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int run(){
    using ActorResource=oxrmp::guest_actor::Prepared;
    using GameResource=oxrmp::guest_game::Prepared;
    using oxrmp::guest_game::Seed;
    const Seed seed{17,0x60000001u,{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false}};
    static char config[]=
        "[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n"
        "[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n"
        "[actor_firsteye_cam]\nrot_speed=1,1,1\nlim_yaw=0,0\nlim_pitch=-1.5,1.5\n";
    IReader reader(config,sizeof(config)-1);CInifile settings(&reader);
    IGame_Persistent persistent;
    // Prove the explicit detached single actor role does not read or mutate
    // the persistent game's type. The actual engine no-game globals stay absent.
    persistent.m_game_params.m_e_game_type=eGameIDDeathmatch;
    xr_strcpy(persistent.m_game_params.m_game_type,"fixture_no_story");
    g_pGamePersistent=&persistent;pSettings=&settings;CallOfPripyatMode=true;
    const auto global_flags=psActorFlags.get();
    CHECK(!g_pGameLevel&&!g_actor&&!g_ai_space&&!physics_world()&&!GEnv.Render&&!GEnv.Sound);
    auto untouched=[&](){return !g_pGameLevel&&!g_actor&&!g_ai_space&&!physics_world()&&!GEnv.Render&&!GEnv.Sound&&
        persistent.GameType()==eGameIDDeathmatch&&!xr_strcmp(persistent.m_game_params.m_game_type,"fixture_no_story")&&
        psActorFlags.get()==global_flags&&persistent.SpatialSpace.Stats.ObjectCount==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0;};
    CHECK(untouched());
    {
        auto game=GameResource::allocate(seed);CHECK(game);
        auto actor=ActorResource::allocate();CHECK(actor&&actor->unregistered()&&!actor->physics_prepared());
        const auto birth=actor->witness();CHECK(birth);
        CHECK(actor->prepare_physics(*game,seed));
        CHECK(untouched()&&actor->physics_prepared()&&actor->matches(*birth));
        // Same actor/camera/condition/resource birth, no extra allocations on
        // repeated transition. A replacement Game cannot inherit the old proof.
        CHECK(!actor->prepare_physics(*game,seed));
        CHECK(actor->physics_prepared()&&actor->matches(*birth));
        auto replacement=GameResource::allocate(seed);CHECK(replacement);
        CHECK(!actor->prepare_physics(*replacement,seed));
        CHECK(!actor->physics_prepared()&&!actor->matches(*birth));
        actor->clear();actor->clear();CHECK(untouched());
        auto second=ActorResource::allocate();CHECK(second&&second->prepare_physics(*replacement,seed));
        CHECK(second->physics_prepared()&&untouched());
        replacement->clear();CHECK(!second->physics_prepared());
        second.reset();CHECK(untouched());
        auto wrong=seed;wrong.actor++;
        auto invalid=ActorResource::allocate();CHECK(invalid&&!invalid->prepare_physics(*game,wrong));
        CHECK(!invalid->physics_prepared());invalid.reset();
        game.reset();CHECK(untouched());
    }
    pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;
    std::puts("native dormant physics: real single actor controller/material/step/empty sound resources, no body/world, exact unchanged condition/camera and Game lifetime");
    return 0;
}
int main(){Memory._initialize();const auto rc=run();Memory._destroy();return rc;}

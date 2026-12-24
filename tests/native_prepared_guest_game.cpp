// Real pinned stock game_cl_Single/game_cl_GameState/game_PlayerState and
// ScheduledBase constructors/destructors; no retail map, profile, ALife,
// engine game factory, actor admission, native connection, or stock UI.
#include "StdAfx.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/defines.h"
#include "xrEngine/ISheduled.h"
#include "prepared_guest_game_context.hpp"
#include <cstdio>

IGame_Persistent::IGame_Persistent() : pEnvironment(nullptr), m_pGShaderConstants(nullptr) {}
IGame_Persistent::~IGame_Persistent() = default;
static_assert(sizeof(SchedulerData)==
#ifdef DEBUG
    12
#else
    4
#endif
    ,"Prepared role uses one previously reserved bit without growing SchedulerData");
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native Game seed line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int run(){
    using namespace oxrmp::guest_game;
    static char config[]="[fixture]\nvalue=1\n";
    IReader reader(config,sizeof(config)-1);
    CInifile settings(&reader);
    IGame_Persistent persistent;
    persistent.m_game_params.m_e_game_type=eGameIDDeathmatch;
    xr_strcpy(persistent.m_game_params.m_game_type,"fixture_no_story");
    g_pGamePersistent=&persistent;pSettings=&settings;
    CallOfPripyatMode=true;
    CHECK(!g_pGameLevel&&!g_actor&&!g_ai_space);
    const ClockSample clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const Seed seed{17,0x60000001u,clock};
    const Seed other{18,0x60000002u,clock};
    {
        auto first=Prepared::allocate(seed);
        CHECK(first&&first->matches(seed));
        auto actual=first->observe();
        CHECK(actual&&actual->local_actor==UINT16_MAX&&actual->local_client==0&&actual->clock==clock);
        CHECK(!g_pGameLevel&&!g_actor&&!g_ai_space);
        CHECK(persistent.GameType()==eGameIDDeathmatch&&!xr_strcmp(persistent.m_game_params.m_game_type,"fixture_no_story"));
        auto second=Prepared::allocate(other);
        CHECK(second&&second->matches(other)&&first->matches(seed));
        // A different local expected owner is not a relabel/rebind of the
        // same dormant native context. Clock remains exact calendar ms.
        CHECK(!first->matches(other)&&!first->observe());
        CHECK(second->observe()&&second->observe()->clock==clock);
        pSettings=nullptr;CHECK(!second->observe());
        pSettings=&settings;CHECK(!second->matches(other));
        second->clear();second->clear();CHECK(!second->observe());
        first.reset();second.reset(); // actual stock C++ destruction
    }
    auto bad=seed;bad.clock.environment_factor=0;CHECK(!Prepared::allocate(bad));
    bad=seed;bad.clock.campaign_start_ms=0;CHECK(!Prepared::allocate(bad));
    GEnv.isDedicatedServer=true;CHECK(!Prepared::allocate(seed));GEnv.isDedicatedServer=false;
    pSettings=nullptr;CHECK(!Prepared::allocate(seed));pSettings=&settings;
    CHECK(!g_pGameLevel&&!g_actor&&!g_ai_space&&persistent.GameType()==eGameIDDeathmatch);
    pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;
    CHECK(!Prepared::allocate(seed));
    std::puts("native dormant Game: actual stock single-type, offline local player invalid IDs, exact full clock and no scheduler/profile/world callbacks");
    return 0;
}
int main(){Memory._initialize();const auto rc=run();Memory._destroy();return rc;}

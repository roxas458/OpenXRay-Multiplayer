// Genuine pinned CActor/base/condition/camera allocation and teardown; no
// retail level, renderer, sound, Lua, ALife or physics world is installed.
// The synthetic persistent owner gives stock CGameObject its real spatial DB;
// its own GPU/device constructor is not part of this test.
#include "StdAfx.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/CameraBase.h"
#include "xrEngine/defines.h"
#include "prepared_guest_actor.hpp"
#include <cstdio>

IGame_Persistent::IGame_Persistent() : pEnvironment(nullptr), m_pGShaderConstants(nullptr) {}
IGame_Persistent::~IGame_Persistent() = default;

#define CHECK(v) do { if(!(v)) { std::fprintf(stderr,"prepared native actor line %d: %s\n", __LINE__, #v); return 1; } } while(false)

int run(){
    using oxrmp::guest_actor::Prepared;
    static char config[] =
        "[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n"
        "[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n"
        "[actor_firsteye_cam]\nrot_speed=1,1,1\nlim_yaw=0,0\nlim_pitch=-1.5,1.5\n";
    IReader reader(config,sizeof(config)-1);
    CInifile settings(&reader);
    IGame_Persistent persistent;
    g_pGamePersistent=&persistent;
    CallOfPripyatMode=true;
    pSettings=&settings;
    const auto old_flags=psActorFlags;
    // The usual constructor parses -psp and rewrites this global. Preparation
    // must not; neither memory vision nor DEBUG render callbacks may run.
    psActorFlags.set(AF_PSP,TRUE);
    const auto flags=psActorFlags.get();
    CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space&&!GEnv.Render);
    CHECK(persistent.SpatialSpace.Stats.ObjectCount==0);
    {
        auto prepared=Prepared::allocate();
        CHECK(prepared&&prepared->unregistered());
        auto proof=prepared->witness();CHECK(proof&&prepared->matches(*proof));
        // Real object remains inert: no native visual, Game, registry or actor.
        CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space&&persistent.SpatialSpace.Stats.ObjectCount==0);
        CHECK(psActorFlags.get()==flags);
        // If a DEBUG stock actor callback was registered, debug rendering
        // would attempt actor/level access in this no-Level fixture.
#ifdef DEBUG
        const bool old_debug=bDebug;bDebug=true;Device.seqRender.Process();bDebug=old_debug;
#else
        // The pinned Release engine defines bDebug to 0; still exercise its
        // actual render callback sequence without fabricating a Debug ABI.
        Device.seqRender.Process();
#endif
        prepared->clear();prepared->clear();
        CHECK(!prepared->matches(*proof)&&!prepared->unregistered());
        auto second=Prepared::allocate();
        CHECK(second&&second->unregistered()&&!second->matches(*proof));
        auto fresh=second->witness();CHECK(fresh&&second->matches(*fresh));
        // Drop config readiness: evidence must stop, even if resource not yet retired.
        pSettings=nullptr;
        CHECK(!second->matches(*fresh));
        pSettings=&settings; CHECK(!second->matches(*fresh));
        second.reset(); // actual stock destructors, no renderer ever allocated
        pSettings=nullptr;CHECK(!Prepared::allocate());
        pSettings=&settings;
    }
    CHECK(psActorFlags.get()==flags&&!g_actor&&!g_ai_space&&persistent.SpatialSpace.Stats.ObjectCount==0);
    // Missing stock prereqs must decline before allocation, not assert inside CInventory.
    static char incomplete[]="[inventory]\nmax_weight=50\n";
    IReader bad_reader(incomplete,sizeof(incomplete)-1);
    CInifile bad(&bad_reader);pSettings=&bad;
    CHECK(!Prepared::allocate());
    auto malformed=[&](std::string_view original,std::string_view replacement){
        std::string text(config);const auto at=text.find(original);
        if(at==std::string::npos)return false;
        text.replace(at,original.size(),replacement);
        IReader source(text.data(),text.size());
        CInifile local(&source);pSettings=&local;
        auto candidate=Prepared::allocate();
        pSettings=&settings;
        return !candidate;
    };
    CHECK(malformed("rot_speed=1,1,1","rot_speed=broken"));
    CHECK(malformed("lim_pitch=-1.5,1.5","lim_pitch="));
    CHECK(malformed("max_weight=50","max_weight="));
    CHECK(malformed("slots_count=1","slots_count=65537"));
    CHECK(malformed("slot_persistent_1=true","slot_persistent_1=not_a_boolean"));
    CHECK(malformed("pistols=fixture",std::string("pistols=")+std::string(256,'x')));
    pSettings=&settings;GEnv.isDedicatedServer=true;CHECK(!Prepared::allocate());GEnv.isDedicatedServer=false;
    pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;
    psActorFlags=old_flags;
    CHECK(!Prepared::allocate());
    std::puts("native detached CActor: actual camera+condition construction, no registration, stale/failed proof, genuine teardown; not scene admission");
    return 0;
}
int main(){Memory._initialize();const auto rc=run();Memory._destroy();return rc;}

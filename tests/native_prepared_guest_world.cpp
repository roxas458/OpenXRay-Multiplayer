// Actual pinned native CFORM/CDB, stock GMLib loader, empty CObjectList,
// quiescent stock CPHWorld, prepared actor/controller and Game resources.
// This creates only synthetic local collision/material fixture data, no
// retail map, stock native Game attach, ODE body, solver step or Ready.
#include "StdAfx.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/defines.h"
#include "xrEngine/xr_object_list.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "xrPhysics/IPHWorld.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrCDB/xr_area.h"
#include "prepared_guest_actor.hpp"
#include "prepared_guest_game_context.hpp"
#include "prepared_guest_world_order.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
IGame_Persistent::IGame_Persistent() : pEnvironment(nullptr), m_pGShaderConstants(nullptr) {}
IGame_Persistent::~IGame_Persistent() = default;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native prepared world line %d: %s\n",__LINE__,#x);return 1;}}while(false)
namespace {
void material_file(const std::filesystem::path& path){
    CMemoryWriter w;
    w.open_chunk(GAMEMTLS_CHUNK_VERSION);w.w_u16(GAMEMTL_VERSION_COP);w.close_chunk();
    w.open_chunk(GAMEMTLS_CHUNK_AUTOINC);w.w_u32(1);w.w_u32(0);w.close_chunk();
    w.open_chunk(GAMEMTLS_CHUNK_MTLS);w.open_chunk(0);
    w.open_chunk(GAMEMTL_CHUNK_MAIN);w.w_u32(0);w.w_stringZ("default");w.close_chunk();
    w.open_chunk(GAMEMTL_CHUNK_FLAGS);w.w_u32(0);w.close_chunk();
    w.open_chunk(GAMEMTL_CHUNK_PHYSICS);for(int i=0;i<5;++i)w.w_float(1.f);w.close_chunk();
    w.open_chunk(GAMEMTL_CHUNK_FACTORS);for(int i=0;i<4;++i)w.w_float(1.f);w.close_chunk();
    w.open_chunk(GAMEMTL_CHUNK_FACTORS_MP);w.w_float(1.f);w.close_chunk();
    w.close_chunk();w.close_chunk();
    std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(w.pointer()),static_cast<std::streamsize>(w.size()));
}
struct NativeLease {
    CObjectSpace& space;CObjectList& list;u64 serial{};
    bool open(){serial=oxrmp_prepare_physics_world(&space,&list);return serial!=0;}
    bool current(){return serial&&oxrmp_prepared_world_exact(serial,&space,&list);}
    bool close()noexcept{const bool done=oxrmp_destroy_prepared_world(serial,&space,&list);serial=0;return done;}
};
}
int run(){
    using ActorResource=oxrmp::guest_actor::Prepared;using GameResource=oxrmp::guest_game::Prepared;
    using oxrmp::guest_game::Seed;
    const Seed seed{17,0x60000001u,{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false}};
    static char config[]=
        "[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n"
        "[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n"
        "[actor_firsteye_cam]\nrot_speed=1,1,1\nlim_yaw=0,0\nlim_pitch=-1.5,1.5\n"
        "[physics]\nobject_damage_factor=1\n";
    static char params[]="-no_cdb_cache";Core.Params=params;
    IReader reader(config,sizeof(config)-1);CInifile settings(&reader);
    IGame_Persistent persistent;g_pGamePersistent=&persistent;pSettings=&settings;CallOfPripyatMode=true;
    persistent.m_game_params.m_e_game_type=eGameIDDeathmatch;
    TaskScheduler=xr_make_unique<TaskManager>();
    const auto dir=std::filesystem::current_path()/"prepared-world-fixture";
    std::filesystem::create_directories(dir/"map");material_file(dir/"gamemtl.xr");
    xr_FS=xr_make_unique<CLocatorAPI>();FS.append_path("$game_data$",dir.string().c_str(),nullptr,true);
    FS.append_path("$app_data_root$",dir.string().c_str(),nullptr,true);
    FS.append_path("$level$",dir.string().c_str(),"map",true);
    GMLib.Load();CHECK(GMLib.CountMaterial()==1&&GMLib.GetLibraryCrc32());
    {
        CObjectList list;
        CObjectSpace space(&persistent.SpatialSpace);
        Fvector v[4];v[0].set(-3,0,-3);v[1].set(3,0,-3);v[2].set(-3,0,3);v[3].set(0,3,0);
        CDB::TRI tri[2]{};tri[0].verts[0]=0;tri[0].verts[1]=1;tri[0].verts[2]=2;tri[1].verts[0]=0;tri[1].verts[1]=2;tri[1].verts[2]=3;
        hdrCFORM h{};h.version=CFORM_CURRENT_VERSION;h.vertcount=4;h.facecount=2;h.aabb.vMin.set(-3,-.1f,-3);h.aabb.vMax.set(3,3,3);
        space.Create(v,tri,h,nullptr,nullptr,nullptr,nullptr);
        persistent.SpatialSpace.initialize(space.GetBoundingVolume());persistent.SpatialSpacePhysic.initialize(space.GetBoundingVolume());
        CHECK(space.GetStaticModel()->get_tris_count()==2&&!physics_world());
        space.GetStaticTris()[0].material=7;CHECK(!oxrmp_prepare_physics_world(&space,&list)&&!physics_world());space.GetStaticTris()[0].material=0;
        auto actor=ActorResource::allocate();auto game=GameResource::allocate(seed);CHECK(actor&&game&&actor->prepare_physics(*game,seed));
        NativeLease lease{space,list};
        u64 first_serial{};
        CHECK(oxrmp::guest_world::prove(lease,*actor,*game,[&]{
            first_serial=lease.serial;
            if(!physics_world()||physics_world()->Processing()||physics_world()->StepsNum()!=0||
               !lease.current()||oxrmp_prepare_physics_world(&space,&list)||
               oxrmp_prepared_world_exact(first_serial+1,&space,&list)||oxrmp_destroy_prepared_world(first_serial+1,&space,&list))return false;
#ifdef DEBUG
            if(physics_world()->ObjectsNumber()||physics_world()->UpdateObjectsNumber())return false;
#endif
            return persistent.SpatialSpace.Stats.ObjectCount==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0;
        }));
        CHECK(first_serial&&!physics_world()&&!actor->unregistered()&&!game->observe()&&!oxrmp_prepared_world_exact(first_serial,&space,&list));
        // Recreate actual core after exact previous destruction; false fresh
        // receipt still destroys resources in owner order, never steps.
        actor=ActorResource::allocate();game=GameResource::allocate(seed);CHECK(actor&&game&&actor->prepare_physics(*game,seed));
        CHECK(!oxrmp::guest_world::prove(lease,*actor,*game,[&]{return false;}));
        CHECK(!physics_world()&&!actor->unregistered()&&!game->observe());
        actor.reset();game.reset();CHECK(persistent.SpatialSpace.Stats.ObjectCount==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0);
    }
    GMLib.Unload();FS._destroy();xr_FS=nullptr;TaskScheduler.reset();
    pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;
    std::filesystem::remove(dir/"gamemtl.xr");std::filesystem::remove(dir/"map");std::filesystem::remove(dir);
    std::puts("native quiescent world: actual stock CDB/material/solver, no body/frame/step; exact singleton and actor-first retirement");return 0;
}
int main(){Memory._initialize();const auto rc=run();Memory._destroy();return rc;}

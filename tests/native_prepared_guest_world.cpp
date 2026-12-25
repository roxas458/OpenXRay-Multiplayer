// Actual pinned native CFORM/CDB, stock GMLib loader, empty CObjectList,
// quiescent stock CPHWorld, prepared actor/controller and Game resources.
// This creates only synthetic local collision/material fixture data, no
// retail map, stock native Game attach, solver step or Ready. Optional
// matched body role adds one genuine private ODE body and removes it.
#include "StdAfx.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/defines.h"
#include "xrEngine/Render.h"
#include "xrEngine/xr_object_list.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "xrPhysics/IPHWorld.h"
#include "xrPhysics/PHIsland.h"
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
// The scene index uses actual SpatialBase registration; the light interface
// is a cold test double only (no renderer is installed in this fixture).
struct SceneLight final : SpatialBase,IRender_Light {
    SceneLight(ISpatial_DB& space):SpatialBase(space){spatial.type=STYPE_LIGHTSOURCE;spatial.sphere.P.set(0,1,0);spatial.sphere.R=.2f;}
    IRender_Light* dcast_Light()override{return this;}
    void set_type(LT)override{} void set_active(bool)override{} bool get_active()override{return true;}
    void set_shadow(bool)override{} void set_volumetric(bool)override{} void set_volumetric_quality(float)override{}
    void set_volumetric_intensity(float)override{} void set_volumetric_distance(float)override{}
    void set_position(const Fvector&)override{} void set_rotation(const Fvector&,const Fvector&)override{}
    void set_cone(float)override{} void set_range(float)override{} void set_virtual_size(float)override{}
    void set_texture(pcstr)override{} void set_color(const Fcolor&)override{} void set_color(float,float,float)override{}
    void set_hud_mode(bool)override{} bool get_hud_mode()override{return false;}
};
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
        "[physics]\nobject_damage_factor=1\n"
#if defined(OXRMP_PREPARED_GUEST_BODY)
        "[actor]\nclass=O_ACTOR\nph_box0_center=0,.8,0\nph_box0_size=.35,.8,.35\n"
        "ph_box1_center=0,.5,0\nph_box1_size=.35,.5,.35\nph_box2_center=0,.3,0\nph_box2_size=.35,.3,.35\n"
        "ph_mass=89\nph_crash_speed_min=12\nph_crash_speed_max=25\nair_control_param=.2\njump_speed=6\n"
        "stalker_restrictor_radius=.42\nmedium_monster_restrictor_radius=.75\nph_collision_damage_factor=.8\nmaterial=default\ncamera_height_factor=.83\n"
#endif
        ;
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
        // Genuine independent spatial rows (no CObjectList NETID) must deny
        // admission in either native scene index.
        for(auto* index:{&persistent.SpatialSpace,&persistent.SpatialSpacePhysic}){
            SpatialBase foreign(*index);foreign.spatial.sphere.P.set(0,1,0);foreign.spatial.sphere.R=.2f;
            foreign.spatial_register();
            CHECK(index->Stats.ObjectCount==1&&!oxrmp_prepare_physics_world(&space,&list)&&!physics_world());
            foreign.spatial_unregister();CHECK(index->Stats.ObjectCount==0);
        }
        // Deliberately non-stock actual ODE statics, not only the xrPhysics
        // mirror values. Both normal success and failed receipt must restore.
        const dOXRMPWorldGlobals initial{{.25f,-3.25f,.75f,.125f},.3f,.0003f,21};
        dWorldOXRMPSetStaticSettings(&initial);
        dWorldSetAutoEnableDepthSF1(nullptr,7);
        const auto inverse=[](){
            dOXRMPWorldGlobals actual{};dWorldOXRMPGetStaticSettings(&actual);
            return actual.gravity[0]==.25f&&actual.gravity[1]==-3.25f&&actual.gravity[2]==.75f&&actual.gravity[3]==.125f&&
                actual.erp==.3f&&actual.cfm==.0003f&&actual.iterations==21&&dWorldGetAutoEnableDepthSF1(nullptr)==7;
        };
        space.GetStaticTris()[0].material=7;CHECK(!oxrmp_prepare_physics_world(&space,&list)&&!physics_world());space.GetStaticTris()[0].material=0;
        SceneLight light(persistent.SpatialSpace);light.spatial_register();CHECK(persistent.SpatialSpace.Stats.ObjectCount==1);
        auto actor=ActorResource::allocate();auto game=GameResource::allocate(seed);CHECK(actor&&game&&actor->prepare_physics(*game,seed));
        NativeLease lease{space,list};
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
        CHECK(!OXRMP_host_resource_world_exact(nullptr,&space,&list));
#endif
        u64 first_serial{};
        CHECK(oxrmp::guest_world::prove(lease,*actor,*game,[&]{
            first_serial=lease.serial;
            if(inverse()||!physics_world()||physics_world()->Processing()||physics_world()->StepsNum()!=0||
               !lease.current()||oxrmp_prepare_physics_world(&space,&list)||
               oxrmp_prepared_world_exact(first_serial+1,&space,&list)||oxrmp_destroy_prepared_world(first_serial+1,&space,&list))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
            if(OXRMP_host_resource_world_exact(physics_world(),&space,&list))return false;
#endif
#ifdef DEBUG
            if(physics_world()->ObjectsNumber()||physics_world()->UpdateObjectsNumber())return false;
#endif
            return persistent.SpatialSpace.Stats.ObjectCount==1&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0;
        }));
        CHECK(inverse()&&first_serial&&!physics_world()&&!actor->unregistered()&&!game->observe()&&!oxrmp_prepared_world_exact(first_serial,&space,&list));
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
        std::puts("native host resource world proof refused absent and actual quiescent guest world");
#endif
        // Recreate actual core after exact previous destruction; false fresh
        // receipt still destroys resources in owner order, never steps.
        actor=ActorResource::allocate();game=GameResource::allocate(seed);CHECK(actor&&game&&actor->prepare_physics(*game,seed));
        CHECK(!oxrmp::guest_world::prove(lease,*actor,*game,[&]{
            // A legitimate scene-only light can retire while no gameplay
            // object/solver row exists. Exact proof expires, inverse stays safe.
            light.spatial_unregister();return !lease.current();
        }));
        CHECK(inverse()&&!physics_world()&&!actor->unregistered()&&!game->observe());
        light.spatial_register();CHECK(persistent.SpatialSpace.Stats.ObjectCount==1);
#if defined(OXRMP_PREPARED_GUEST_BODY)
        // Explicit cold local fixture descriptor only (no transport, retail
        // game/actor install, or new local population). Upper live owner
        // supplies independently checked OV1/OV2 and current scene identity.
        const oxrmp::native_guest_actor::View host{{seed.actor,seed.client,{{100,0,-200},9000,750},3000,3,
            {44,71,2,7},{5,17},5},16,1};
        actor=ActorResource::allocate();game=GameResource::allocate(seed);CHECK(actor&&game&&actor->prepare_physics(*game,seed));
        const auto birth=actor->witness(),game_birth=game->witness(seed);CHECK(birth&&game_birth&&lease.open()&&lease.current());
        auto bad=host;bad.body.position[0]=10000;
        CHECK(!actor->open_body(lease.serial,space,list,*birth,*game_birth,seed,bad)&&lease.current());
        auto altered_seed=seed;altered_seed.clock.difficulty=0;
        CHECK(!actor->open_body(lease.serial,space,list,*birth,*game_birth,altered_seed,host)&&lease.current());
        auto wrong=host;wrong.native_client++;
        CHECK(!actor->open_body(lease.serial,space,list,*birth,*game_birth,seed,wrong)&&lease.current());
        CHECK(!actor->open_body(lease.serial+1,space,list,*birth,*game_birth,seed,host)&&lease.current());
        CHECK(actor->open_body(lease.serial,space,list,*birth,*game_birth,seed,host));
        CHECK(!lease.current()&&physics_world()&&physics_world()->StepsNum()==0&&!physics_world()->Processing()&&
              list.OXRMP_EmptyRegistration()&&persistent.SpatialSpace.Stats.ObjectCount==1&&persistent.SpatialSpacePhysic.Stats.ObjectCount==1);
        CHECK(!oxrmp_destroy_prepared_world(lease.serial,&space,&list));
        const auto body=actor->body_snapshot(host);CHECK(body&&std::abs(body->foot[0]-1.f)<.0005f&&
            std::abs(body->foot[1])<.0005f&&std::abs(body->foot[2]+2.f)<.0005f&&
            std::abs(body->model_forward[0]-1.f)<.0005f&&std::abs(body->view_direction[0]-.8660254f)<.0005f&&
            std::abs(body->view_direction[1]-.5f)<.0005f&&std::abs(body->view_direction[2])<.0005f&&std::abs(body->health-.75f)<.0005f);
        auto moved=host;moved.sequence++;moved.body.position[0]++;
        CHECK(!actor->body_snapshot(moved)&&actor->body_snapshot(host));
        CHECK(!actor->open_body(lease.serial,space,list,*birth,*game_birth,seed,host));
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        // Actual native CActor/physical body enters one exact protected
        // stock NETID row, with its own real empty CInventoryOwner binding.
        CHECK(actor->register_body(host)&&actor->registered()&&!list.OXRMP_EmptyRegistration());
        CHECK(list.OXRMP_HasPreparedGuestRow()&&!list.net_Find(host.id)&&list.o_count()==0&&
              persistent.SpatialSpacePhysic.Stats.ObjectCount==1&&!actor->register_body(host));
        CHECK(!actor->close_body()&&!oxrmp_destroy_prepared_world(lease.serial,&space,&list));
        const auto camera=actor->sample_cold_camera(host);
        CHECK(camera&&std::abs(camera->position[0]-1.f)<.0005f&&std::abs(camera->position[1]-1.328f)<.0005f&&
              std::abs(camera->direction[0]-.8660254f)<.0005f&&std::abs(camera->direction[1]-.5f)<.0005f);
        CHECK(oxrmp_publish_prepared_scene_rows(lease.serial,&space,&list,nullptr,0));
        { SpatialBase foreign(persistent.SpatialSpace);foreign.spatial.type=STYPE_RENDERABLE;foreign.spatial.sphere.P.set(0,1,0);foreign.spatial.sphere.R=.2f;
          foreign.spatial_register();CHECK(!oxrmp_publish_prepared_scene_rows(lease.serial,&space,&list,nullptr,0));
          const ISpatial* refused=&foreign;CHECK(!oxrmp_publish_prepared_scene_rows(lease.serial,&space,&list,&refused,1));foreign.spatial_unregister(); }
        CHECK(oxrmp_retire_prepared_scene_rows(lease.serial,&space,&list));
        auto next=host;++next.sequence;next.body.position[0]+=20;next.body.yaw=-9000;next.pitch=-3000;next.body.health=700;
        CHECK(actor->refresh_registered_pose(next)&&actor->registered()&&physics_world()->StepsNum()==0);
        const auto shifted=actor->body_snapshot(next);CHECK(shifted&&std::abs(shifted->foot[0]-1.2f)<.0005f&&
            std::abs(shifted->model_forward[0]+1.f)<.0005f&&std::abs(shifted->view_direction[1]+.5f)<.0005f&&std::abs(shifted->health-.7f)<.0005f);
        CHECK(actor->refresh_registered_pose(next)); // exact repeated sample is idempotent
        auto bad_step=next;++bad_step.sequence;bad_step.body.position[0]=280; // unsupported local CDB foot
        CHECK(!actor->refresh_registered_pose(bad_step)&&actor->body_snapshot(next)&&!actor->body_snapshot(host));
        bad_step=next;++bad_step.sequence;++bad_step.grant;CHECK(!actor->refresh_registered_pose(bad_step)&&actor->registered());
        CHECK(physics_world()->StepsNum()==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==1);
        // Actual native body shape/eye and in-air placement through exact
        // typed fixture receipts. The transport/native host solver proofs
        // are separate tests; this cold guest never starts its own solver.
        namespace ns=oxrmp::native_solved_body;namespace ng=oxrmp::native_guest_actor;
        auto crouched=next;++crouched.sequence;
        auto dims=shifted->shape;dims[1]-=.6f;const auto radius=std::min(dims[0],dims[2])*.5f;
        const ng::GameView clock{ng::game_identity(crouched),crouched.offer,crouched.grant,crouched.world,crouched.sequence,1,seed.clock};
        ns::Frame solved{ns::Op::snapshot,*oxrmp::native_guest_role::scope(crouched,clock),1,{77,22},
            ns::Sample{crouched.body,crouched.pitch,dims,radius,{0,0,0},22,.02f,.44,ns::Stance::crouch,false,false,true,false,true}};
        CHECK(actor->refresh_solved_pose(crouched,solved)&&actor->registered());
        const auto lower=actor->body_snapshot(crouched);const auto low_cam=actor->sample_cold_camera(crouched);
        CHECK(lower&&lower->stance==1&&std::abs(lower->shape[1]-dims[1])<.0005f&&low_cam&&std::abs(low_cam->position[1]-.83f)<.0005f);
        CHECK(!actor->refresh_registered_pose(crouched)&&actor->refresh_solved_pose(crouched,solved));
        auto air=crouched;++air.sequence;air.body.position[1]+=35;
        auto jumped=solved;++jumped.sequence;++jumped.scope.actor_sequence;jumped.solved.step+=10;
        jumped.sample->body_step=jumped.solved.step;jumped.sample->body=air.body;jumped.sample->velocity={0,3,0};
        jumped.sample->elapsed_seconds+=.2;jumped.sample->grounded=false;jumped.sample->support_contact=false;jumped.sample->jumping=true;
        auto false_shape=jumped;false_shape.sample->dimensions[1]+=.02f;
        CHECK(!actor->refresh_solved_pose(air,false_shape)&&actor->body_snapshot(crouched));
        CHECK(actor->refresh_solved_pose(air,jumped)&&actor->registered());
        const auto airborne=actor->body_snapshot(air);const auto air_cam=actor->sample_cold_camera(air);
        CHECK(airborne&&airborne->stance==1&&std::abs(airborne->foot[1]-.35f)<.0005f&&air_cam&&
            std::abs(air_cam->position[1]-1.18f)<.0005f&&physics_world()->StepsNum()==0);
        auto standing=air;++standing.sequence;auto raised=jumped;++raised.sequence;++raised.scope.actor_sequence;++raised.solved.step;
        raised.sample->body_step=raised.solved.step;raised.sample->body=standing.body;raised.sample->dimensions=shifted->shape;
        raised.sample->stance=ns::Stance::standing;raised.sample->elapsed_seconds+=.02;
        CHECK(actor->refresh_solved_pose(standing,raised)&&actor->registered());
        const auto tall=actor->body_snapshot(standing);CHECK(tall&&tall->stance==0&&tall->shape==shifted->shape&&
            physics_world()->StepsNum()==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==1);
        CHECK(!actor->refresh_solved_pose(air,jumped)&&actor->body_snapshot(standing));
        std::puts("native persistent quarantined CActor/NETID/empty inventory + actual crouch/air/stand capsule and eye, zero solver tick");
#endif
        // Host withdrawal invalidates local evidence but does not strand a
        // real active body or require frozen/processing or stock net_Destroy.
        actor->invalidate();CHECK(!actor->body_snapshot(host));actor->clear();
        CHECK(lease.current()&&list.OXRMP_EmptyRegistration()&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0);
        game->clear();CHECK(lease.close()&&inverse()&&!physics_world());
        CHECK(!actor->body_snapshot(host)&&!actor->unregistered()&&!game->observe());
        std::puts("native actual prepared private actor body: host foot/orientation, real geoms, zero solver tick, exact unregister/inverse");
#endif
        actor.reset();game.reset();light.spatial_unregister();CHECK(persistent.SpatialSpace.Stats.ObjectCount==0&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0);
    }
    GMLib.Unload();FS._destroy();xr_FS=nullptr;TaskScheduler.reset();
    pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;
    std::filesystem::remove(dir/"gamemtl.xr");std::filesystem::remove(dir/"map");std::filesystem::remove(dir);
    std::puts("native quiescent world: actual stock CDB/material/solver, no body/frame/step; exact singleton and actor-first retirement");return 0;
}
int main(){Memory._initialize();const auto rc=run();Memory._destroy();return rc;}

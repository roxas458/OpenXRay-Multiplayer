// Real pinned stock ordinary native CPHWorld + CActor/controller + ODE
// body/index, driven by its actually registered Device.seqFrame. Synthetic
// local floor/material data ONLY, no retail renderer/Level/ALife/script or
// production role. The production body entry must reject this model-less
// fixture; a private test-only friend exercises exactly its native core.
#include "StdAfx.h"
#include "Actor.h"
#include "ActorCondition.h"
#include "xrPhysics/IPHWorld.h"
#include "native_host_foot_path.hpp"
#include "ai_space.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "material_manager.h"
#include "Inventory.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/defines.h"
#include "xrEngine/xr_object_list.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "xrPhysics/PHWorld.h"
#include "xrPhysics/PHCharacter.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrCDB/xr_area.h"
#include "prepared_guest_body_config_native.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
IGame_Persistent::IGame_Persistent():pEnvironment(nullptr),m_pGShaderConstants(nullptr){}
IGame_Persistent::~IGame_Persistent()=default;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native ordinary host solver:%d: %s\n",__LINE__,#x);return 1;}}while(false)
// Cold Linux-only executable: the stock condition itself calls OnServer()
// both at its permission check and at its HP accumulation site. No CLevel
// exists in this isolated real solver; supply only that single mode query
// during the scoped condition operation. Never manufacture HP or a hit.
static bool condition_phase=false;
static unsigned condition_queries=0;
bool OnServer() noexcept{
    if(!condition_phase)return false;
    if(g_pGameLevel||g_actor||g_ai_space||!g_pGamePersistent||!physics_world())std::abort();
    ++condition_queries;return true;
}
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
}
namespace oxrmp::native_guest {
class HostBodyColdFixture final {
    CObjectSpace& space_;CObjectList& list_;CActor* actor_{};CPHCharacter* body_{};bool registered_{},world_{},held_{};
public:
    HostBodyColdFixture(CObjectSpace& space,CObjectList& list):space_(space),list_(list){}
    ~HostBodyColdFixture(){
        if(held_&&!oxrmp_destroy_host_participant_body(&space_,&list_,body_,actor_))std::abort();
        if(registered_&&!list_.OXRMP_UnregisterHostParticipant(actor_))std::abort();
        if(actor_){actor_->setID(u16(-1));delete actor_;}
        if(world_)destroy_physics_world();
    }
    int run(const Fvector& foot){
        using namespace guest_actor::body_config;
        const auto cfg=capture_local();CHECK(cfg&&!physics_world());
        actor_=new CActor(true);auto& a=*actor_;
        a.CLS_ID=CLSID_OBJECT_ACTOR;a.setID(24);a.cName_set("native_host_cold_actor");a.cNameSect_set("actor");a.XFORM().translate(foot);
        CHECK(a.CEntity::_construct()==static_cast<IFactoryObject*>(&a)&&!a.is_spawned()&&!a.getReady());
        // Actual ordinary non-MT stock physics world; not PrepareWorld.
        create_physics_world(false,&space_,&list_);world_=true;
        auto* world=dynamic_cast<CPHWorld*>(physics_world());CHECK(world&&OXRMP_host_resource_world_exact(world,&space_,&list_));
        a.m_pPhysics_support=CCharacterPhysicsSupport::prepare_host_single(&a);
        CHECK(a.m_pPhysics_support&&a.prepare_detached_material());auto* movement=a.character_physics_support()->movement();
        CHECK(movement&&movement->configure_prepared_body(&a,cfg->value,foot)&&movement->host_resource_dormant(&a,foot));
        a.material().Load("actor");a.material().reinit();a.CPhysicsShellHolder::init();
        CHECK(a.material().prepared_loaded_for(&a,movement,cfg->actor_material,cfg->default_material));
        body_=movement->PHCharacter();CHECK(body_&&!body_->b_exist&&!body_->get_body());
        registered_=list_.OXRMP_RegisterHostParticipant(&a);CHECK(registered_&&list_.OXRMP_ExactHostParticipant(&a)&&!list_.net_Find(a.ID()));
        const auto& c=cfg->value;const auto size=c.standing_size();
        const OXRMPPreparedBodyParams p{foot,Fvector().set(size[0],size[1],size[2]),Fvector().set(c.restrictor_radius[0].value_or(.1f),
            c.restrictor_radius[1].value_or(.1f),c.restrictor_radius[2].value_or(.1f)),cfg->actor_material,c.mass,c.air_control,
            movement->prepared_collision_factor(),c.jump_speed};
        // Renderer-less cold actor cannot enter the production resource gate.
        CHECK(!oxrmp_prepare_host_participant_body(&space_,&list_,body_,&a,p)&&!body_->b_exist);
        // Test-only private friend, exact native geometry/core. No production
        // HostParticipant/Registry/Book or actual role is invoked here.
        held_=world->PrepareHostBodyCore(&space_,&list_,body_,&a,p);CHECK(held_);
        u64 birth{};CHECK(oxrmp_host_participant_body_exact(&space_,&list_,body_,&a,birth));
        OXRMPHostBodySample before{};CHECK(!oxrmp_read_host_participant_body(&space_,&list_,body_,&a,before));
        CHECK(body_->get_body()&&body_->dSpace()&&body_->GetSpatialData().node_ptr&&body_->PhysicsRefObject()==&a);
        // Real stock solver object motion, no SetPosition, no direct Step and no
        // fake step increment. One upward initial velocity in this cold test
        // lets us observe actual solved movement independently of actor XFORM.
        body_->SetVelocity(Fvector().set(0,1.5f,0));
        Device.fTimeDelta=.05f;Device.fTimeGlobal+=.05f;Device.dwTimeGlobal+=50;Device.dwFrame++;
        Device.seqFrame.Process();
        OXRMPHostBodySample after{};CHECK(oxrmp_read_host_participant_body(&space_,&list_,body_,&a,after));
        CHECK(after.step>birth&&after.step==physics_world()->StepsNum()&&_valid(after.foot)&&_valid(after.velocity));
        CHECK(after.foot.distance_to_sqr(foot)>.0005f*.0005f&&a.Position().distance_to_sqr(foot)<.0005f*.0005f);
        double path{};CHECK(oxrmp_read_host_foot_path(&space_,&list_,body_,&a,after.step,path));
        CHECK(std::isfinite(path)&&path+.0002>=after.foot.distance_to(foot)&&path>0);
        // An external native placement is not travelled solver distance.
        auto displaced=after.foot;displaced.x+=.1f;body_->SetPosition(displaced);
        CHECK(!oxrmp_read_host_foot_path(&space_,&list_,body_,&a,after.step,path));
        CHECK(!a.is_spawned()&&!a.getReady()&&!list_.net_Find(a.ID())&&list_.OXRMP_ExactHostParticipant(&a));
        // A directed velocity drives the actual ordinary ODE body into a real
        // CFORM floor. Do not inject a contact, speed receipt, HP or damage.
        // Consume once after an actual solver frame; neither an actor0 hit nor
        // a peer packet participates in this cold fixture.
        u64 prior=after.step;OXRMPHostStaticImpact contact{};bool struck=false;
        body_->SetVelocity(Fvector().set(0,-24.f,0));
        for(unsigned n=0;n<20&&!struck;++n){
            Device.fTimeDelta=.02f;Device.fTimeGlobal+=.02f;Device.dwTimeGlobal+=20;Device.dwFrame++;Device.seqFrame.Process();
            const auto step=physics_world()->StepsNum();
            if(oxrmp_take_host_static_impact(&space_,&list_,body_,&a,prior,step,contact)){
                CHECK(contact.step>prior&&contact.step<=step&&contact.material==cfg->actor_material&&_valid(contact.direction));
                CHECK(!oxrmp_take_host_static_impact(&space_,&list_,body_,&a,prior,step,contact));
                struck=contact.speed>cfg->value.crash_min;
            }
            prior=step;
        }
        CHECK(struck);
        std::printf("native static strike: material %u selected stock contact speed %.3f, solver step %llu; one-use receipt\n",
            unsigned(contact.material),contact.speed,static_cast<unsigned long long>(contact.step));
        // A stock CActorCondition consumes that very solver result. The host
        // controls admission in production; this cold owner only exercises the
        // private factored condition operation, not a live Level/ACK/rollback.
        a.CInventoryOwner::reload("actor");
        CHECK(a.inventory().GetOwner()==static_cast<CInventoryOwner*>(&a)&&a.GetfHealth()==1.f);
        a.conditions().LoadCondition("actor");a.conditions().LoadImmunities("fixture_immunities",pSettings);
        CHECK(a.conditions().OXRMP_MotionConditionLoaded(&a));
        auto strike=[&](const OXRMPHostStaticImpact& hit){
            struct Mode {Mode(){condition_phase=true;}~Mode(){condition_phase=false;}} mode;
            return a.conditions().OXRMP_ApplyStaticStrike(&a,(hit.speed-cfg->value.crash_min)/(cfg->value.crash_max-cfg->value.crash_min),hit.direction);
        };
        CHECK(!condition_phase&&a.conditions().OXRMP_ApplyStaticStrike(&a,
            (contact.speed-cfg->value.crash_min)/(cfg->value.crash_max-cfg->value.crash_min),contact.direction));
        CHECK(a.GetfHealth()==1.f&&!condition_queries); // a client cannot accumulate damage
        CHECK(strike(contact)&&a.g_Alive());
        const float health=a.GetfHealth();
        CHECK(std::abs(health-(1.f-.8f*((contact.speed-cfg->value.crash_min)/(cfg->value.crash_max-cfg->value.crash_min))))<.0001f);
        // Actual private condition's paid-health primitive, not a second
        // gameplay admission: native CActor HP increases via stock deltas.
        CHECK(a.conditions().OXRMP_MedkitCondition(&a));
        CHECK(!a.conditions().OXRMP_CommitMedkitHealth(nullptr,.1f)&&a.GetfHealth()==health);
        condition_phase=true;
        const bool restored=a.conditions().OXRMP_CommitMedkitHealth(&a,.1f);
        condition_phase=false;
        CHECK(restored&&std::abs(a.GetfHealth()-(health+.1f))<.0001f);

        struck=false;body_->SetVelocity(Fvector().set(0,-24.f,0));
        for(unsigned n=0;n<20&&!struck;++n){
            Device.fTimeDelta=.02f;Device.fTimeGlobal+=.02f;Device.dwTimeGlobal+=20;Device.dwFrame++;Device.seqFrame.Process();
            const auto step=physics_world()->StepsNum();
            struck=oxrmp_take_host_static_impact(&space_,&list_,body_,&a,prior,step,contact)&&contact.speed>cfg->value.crash_min;
            prior=step;
        }
        CHECK(struck&&strike(contact)&&!a.g_Alive()&&a.GetfHealth()==0.f&&condition_queries>=4);
        CHECK(!a.conditions().OXRMP_CommitMedkitHealth(&a,1.f)&&a.GetfHealth()==0.f); // terminal actor cannot be revived
        CHECK(!a.getReady()&&!a.is_spawned()&&!list_.net_Find(a.ID())&&list_.OXRMP_ExactHostParticipant(&a));
        std::printf("native static strike: actual private stock CActor HP 1.0 -> %.4f -> %.4f, no actor0 or generic Die\n",health,a.GetfHealth());
        CHECK(oxrmp_destroy_host_participant_body(&space_,&list_,body_,&a));held_=false;
        CHECK(!body_->get_body()&&!body_->dSpace()&&!body_->GetSpatialData().node_ptr&&!oxrmp_read_host_participant_body(&space_,&list_,body_,&a,after));
        CHECK(list_.OXRMP_UnregisterHostParticipant(&a));registered_=false;
        std::puts("native cold ordinary host solver: real protected CActor stock ODE body, registered Device frame advanced and actual solver moved native foot, exact inverse; production model-less gate denied, no gameplay Ready");
        return 0;
    }
};
}
int run(){
    static char config[]=
        "[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n"
        "[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n"
        "[actor_firsteye_cam]\nrot_speed=1,1,1\nlim_yaw=0,0\nlim_pitch=-1.5,1.5\n"
        "[physics]\nobject_damage_factor=1\n"
        "[actor]\nclass=O_ACTOR\nph_box0_center=0,.8,0\nph_box0_size=.35,.8,.35\n"
        "ph_box1_center=0,.5,0\nph_box1_size=.35,.5,.35\nph_box2_center=0,.3,0\nph_box2_size=.35,.3,.35\n"
        "ph_mass=89\nph_crash_speed_min=12\nph_crash_speed_max=25\nair_control_param=.2\njump_speed=6\n"
        "stalker_restrictor_radius=.42\nmedium_monster_restrictor_radius=.75\nph_collision_damage_factor=.8\nmaterial=default\ncamera_height_factor=.83\n"
        "radiation_v=0\nradiation_health_v=0\nmorale_v=0\npsy_health_v=0\nbleeding_v=0\nwound_incarnation_v=0\n"
        "min_wound_size=0.01\nhealth_hit_part=1\npower_hit_part=.25\njump_power=0\nstand_power=0\nwalk_power=0\n"
        "jump_weight_power=0\nwalk_weight_power=0\noverweight_walk_k=0\noverweight_jump_k=0\naccel_k=0\nsprint_k=0\n"
        "max_power_leak_speed=0\nalcohol_v=0\nsatiety_critical=.5\nsatiety_v=0\nsatiety_power_v=0\nsatiety_health_v=0\nmax_walk_weight=50\n"
        "limping_health_begin=.2\nlimping_health_end=.3\nlimping_power_begin=.2\nlimping_power_end=.3\n"
        "cant_walk_power_begin=.1\ncant_walk_power_end=.3\ncant_sprint_power_begin=.1\ncant_sprint_power_end=.3\n"
        "[fixture_immunities]\nburn_immunity=1\nstrike_immunity=.8\nshock_immunity=1\nwound_immunity=1\nradiation_immunity=1\n"
        "telepatic_immunity=1\nchemical_burn_immunity=1\nexplosion_immunity=1\nfire_wound_immunity=1\n";
    static char params[]="-no_cdb_cache";Core.Params=params;
    IReader reader(config,sizeof(config)-1);CInifile settings(&reader);IGame_Persistent persistent;
    g_pGamePersistent=&persistent;pSettings=&settings;CallOfPripyatMode=true;persistent.m_game_params.m_e_game_type=eGameIDSingle;
    TaskScheduler=xr_make_unique<TaskManager>();
    const auto dir=std::filesystem::current_path()/"native-host-body-solver-fixture";
    std::filesystem::create_directories(dir/"map");material_file(dir/"gamemtl.xr");
    xr_FS=xr_make_unique<CLocatorAPI>();FS.append_path("$game_data$",dir.string().c_str(),nullptr,true);
    FS.append_path("$app_data_root$",dir.string().c_str(),nullptr,true);FS.append_path("$level$",dir.string().c_str(),"map",true);
    GMLib.Load();CHECK(GMLib.CountMaterial()==1&&GMLib.GetLibraryCrc32());
    int rc=0;
    {
        CObjectList list;CObjectSpace space(&persistent.SpatialSpace);
        // Deliberately non-origin actual CFORM with an ordinary flat floor.
        Fvector v[4];v[0].set(100,2,200);v[1].set(106,2,200);v[2].set(100,2,206);v[3].set(106,2,206);
        CDB::TRI tri[2]{};tri[0].verts[0]=0;tri[0].verts[1]=2;tri[0].verts[2]=1;tri[1].verts[0]=1;tri[1].verts[1]=2;tri[1].verts[2]=3;
        hdrCFORM h{};h.version=CFORM_CURRENT_VERSION;h.vertcount=4;h.facecount=2;h.aabb.vMin.set(100,1.9f,200);h.aabb.vMax.set(106,6,206);
        space.Create(v,tri,h,nullptr,nullptr,nullptr,nullptr);persistent.SpatialSpace.initialize(space.GetBoundingVolume());persistent.SpatialSpacePhysic.initialize(space.GetBoundingVolume());
        oxrmp::native_guest::HostBodyColdFixture fixture(space,list);rc=fixture.run(Fvector().set(103,2,203));
    }
    CHECK(!physics_world()&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0);
    GMLib.Unload();FS._destroy();xr_FS=nullptr;TaskScheduler.reset();pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;Core.Params=nullptr;
    return rc;
}
int main(){Memory._initialize();const auto ret=run();TaskScheduler.reset();Memory._destroy();return ret;}

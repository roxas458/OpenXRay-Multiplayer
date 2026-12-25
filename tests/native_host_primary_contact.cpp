// Real pinned stock ordinary native solver: exact primary actor0 contact-only pair.
// Real pinned stock ordinary native CPHWorld + CActor/controller + ODE
// body/index, driven by its actually registered Device.seqFrame. Synthetic
// local floor/material data ONLY, no retail renderer/Level/ALife/script or
// production role. The production body entry must reject this model-less
// fixture; a private test-only friend exercises exactly its native core.
#include "StdAfx.h"
#include "Actor.h"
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
#include "native_host_foot_path.hpp"
#include "xrPhysics/PHCharacter.h"
#include "xrPhysics/IColisiondamageInfo.h"
#include <ode/collision.h>
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrCDB/xr_area.h"
#include "prepared_guest_body_config_native.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
IGame_Persistent::IGame_Persistent():pEnvironment(nullptr),m_pGShaderConstants(nullptr){}
IGame_Persistent::~IGame_Persistent()=default;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native primary actor contact:%d: %s\n",__LINE__,#x);return 1;}}while(false)
namespace {
unsigned dynamic_callbacks{};
void count_dynamic(bool&,bool,dContact& c,SGameMtl*,SGameMtl*){if(dGeomGetBody(c.geom.g1)&&dGeomGetBody(c.geom.g2))++dynamic_callbacks;}
void material_file(const std::filesystem::path& path){
    CMemoryWriter w;
    w.open_chunk(GAMEMTLS_CHUNK_VERSION);w.w_u16(GAMEMTL_VERSION_COP);w.close_chunk();
    w.open_chunk(GAMEMTLS_CHUNK_AUTOINC);w.w_u32(2);w.w_u32(0);w.close_chunk();
    w.open_chunk(GAMEMTLS_CHUNK_MTLS);
    for(u32 id=0;id<2;++id){w.open_chunk(id);
        w.open_chunk(GAMEMTL_CHUNK_MAIN);w.w_u32(id);w.w_stringZ(id?"actor_fixture":"default");w.close_chunk();
        w.open_chunk(GAMEMTL_CHUNK_FLAGS);w.w_u32(0);w.close_chunk();
        w.open_chunk(GAMEMTL_CHUNK_PHYSICS);for(int i=0;i<5;++i)w.w_float(1.f);w.close_chunk();
        w.open_chunk(GAMEMTL_CHUNK_FACTORS);w.w_float(1.f);w.w_float(id?1.f:0.f);w.w_float(1.f);w.w_float(1.f);w.close_chunk();
        w.open_chunk(GAMEMTL_CHUNK_FACTORS_MP);w.w_float(1.f);w.close_chunk();w.close_chunk();
    }
    w.close_chunk();
    std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(w.pointer()),static_cast<std::streamsize>(w.size()));
}
}
namespace oxrmp::native_guest {
class HostBodyColdFixture final {
    CObjectSpace& space_;CObjectList& list_;CActor* actor_{},*other_{};CPHCharacter* body_{},*other_body_{};bool registered_{},world_{},held_{},ordinary_registered_{};
public:
    HostBodyColdFixture(CObjectSpace& space,CObjectList& list):space_(space),list_(list){}
    ~HostBodyColdFixture(){
        if(auto* world=dynamic_cast<CPHWorld*>(physics_world()))world->ClearHostPrimaryPair();
        if(other_body_&&other_body_->b_exist)other_body_->Destroy();
        if(ordinary_registered_)list_.net_Unregister(other_);
        if(other_){other_->setID(u16(-1));delete other_;}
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
        // A second actual ordinary stock actor0/controller, with genuine
        // registered native map row but no fabricated spawn or Ready state.
        const auto other_foot=Fvector().set(foot.x-1.6f,foot.y,foot.z);
        other_=new CActor(true);auto& story=*other_;story.CLS_ID=CLSID_OBJECT_ACTOR;story.setID(0);
        story.cName_set("native_cold_story_actor0");story.cNameSect_set("actor");story.XFORM().translate(other_foot);
        CHECK(story.CEntity::_construct()==static_cast<IFactoryObject*>(&story)&&!story.getReady()&&!story.is_spawned());
        story.m_pPhysics_support=CCharacterPhysicsSupport::prepare_host_single(&story);
        CHECK(story.m_pPhysics_support&&story.prepare_detached_material());auto* other_move=story.character_physics_support()->movement();
        CHECK(other_move&&other_move->configure_prepared_body(&story,cfg->value,other_foot)&&other_move->host_resource_dormant(&story,other_foot));
        story.material().Load("actor");story.material().reinit();story.CPhysicsShellHolder::init();
        list_.net_Register(&story);ordinary_registered_=true;CHECK(list_.net_Find(0)==&story);
        other_move->CreateCharacter();other_body_=other_move->PHCharacter();
        CHECK(other_body_&&other_body_->b_exist&&other_body_->get_body()&&other_body_->dSpace()&&other_body_->GetSpatialData().node_ptr&&other_body_->PhysicsRefObject()==&story);
        CHECK(world->HostBootstrapPairDenied(body_,other_body_)&&!world->HostPrimaryPairAllowed(body_,other_body_,reinterpret_cast<dGeomID>(body_->dSpace()),reinterpret_cast<dGeomID>(other_body_->dSpace())));
        // Real production arm must refuse renderer-less, non-Ready actor0.
        CHECK(!world->ArmHostPrimaryPair(other_body_,&story));
        // A real host role can resize only its own body, with an already
        // live primary pair. Keep the standing restrictors and exact foot;
        // never freeze/step the stock world just to change pose.
        Fvector compact=p.size;compact.y=1.f;u64 unchanged{};
        CHECK(!oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,p.size,compact));
        CHECK(world->ArmHostPrimaryPairCore(other_body_,&story,true));
        CHECK(oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,p.size,compact));
        Fvector crouched;body_->GetPosition(crouched);
        CHECK(crouched.distance_to_sqr(foot)<.0005f*.0005f&&oxrmp_host_participant_body_exact(&space_,&list_,body_,&a,unchanged)&&unchanged==birth);
        auto different_radius=compact;different_radius.x-=.1f;
        CHECK(!oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,compact,different_radius));
        auto too_tall=compact;too_tall.y=2.5f;
        CHECK(!oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,compact,too_tall)); // actual low overhead CFORM
        auto low=compact;low.y=.6f;CHECK(oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,compact,low));
        CHECK(oxrmp_try_host_primary_stance(&space_,&list_,body_,&a,other_body_,&story,low,p.size));
        OXRMPHostPrimaryContactSample initial_pair{};CHECK(world->ReadHostPrimaryPair(other_body_,&story,initial_pair)&&initial_pair.joints==0);
        world->ClearHostPrimaryPair();
        body_->SetObjectContactCallback(count_dynamic);other_body_->SetObjectContactCallback(count_dynamic);
        auto frame=[&]{Device.fTimeDelta=.05f;Device.fTimeGlobal+=.05f;Device.dwTimeGlobal+=50;Device.dwFrame++;Device.seqFrame.Process();};
        for(int i=0;i<3;++i)frame();
        CHECK(body_->CollisionDamageInfo()&&other_body_->CollisionDamageInfo());
        (void)body_->CollisionDamageInfo()->ContactVelocity();(void)other_body_->CollisionDamageInfo()->ContactVelocity();
        Fvector guest_start,story_start;body_->GetPosition(guest_start);other_body_->GetPosition(story_start);
        auto start_motion=[&]{body_->SetMaximumVelocity(4.f);other_body_->SetMaximumVelocity(4.f);
            body_->SetVelocity(Fvector().set(-2.f,0,0));other_body_->SetVelocity(Fvector().set(2.f,0,0));};
        auto approach=[&]{body_->SetAcceleration(Fvector().set(-30.f,0,0));other_body_->SetAcceleration(Fvector().set(30.f,0,0));frame();};
        // RED/no-arm control in the same actual native pair: no primary
        // collision owner means the protected bodies actually pass through.
        start_motion();bool crossed=false;
        for(int i=0;i<24&&!crossed;++i){approach();Fvector g,o;body_->GetPosition(g);other_body_->GetPosition(o);
            CHECK(_valid(g)&&_valid(o));crossed=g.x<=o.x;
            CHECK(body_->CollisionDamageInfo()->ContactVelocity()==0.f&&other_body_->CollisionDamageInfo()->ContactVelocity()==0.f);}
        CHECK(crossed&&dynamic_callbacks==0);
        // Native test-only reset to exactly the same approved start, not a
        // production body teleport. No other world/pair state is replaced.
        body_->SetAcceleration(Fvector().set(0,0,0));other_body_->SetAcceleration(Fvector().set(0,0,0));
        body_->SetPosition(guest_start);other_body_->SetPosition(story_start);
        body_->SetVelocity(Fvector().set(0,0,0));other_body_->SetVelocity(Fvector().set(0,0,0));
        for(int i=0;i<3;++i)frame();
        (void)body_->CollisionDamageInfo()->ContactVelocity();(void)other_body_->CollisionDamageInfo()->ContactVelocity();
        // Test-only friend arms the EXACT physical pair, never the production
        // admission. Actual primary contacts/ODE joints, not a fake counter.
        CHECK(!world->ArmHostPrimaryPairCore(body_,&a,true));
        CHECK(world->ArmHostPrimaryPairCore(other_body_,&story,true));
        CHECK(!world->HostPrimaryPairAllowed(body_,other_body_,reinterpret_cast<dGeomID>(body_->dSpace()),reinterpret_cast<dGeomID>(other_body_->dSpace()))); // outside actual Step collision phase
        OXRMPHostPrimaryContactSample initial{};CHECK(!world->ReadHostPrimaryPair(body_,&a,initial)&&world->ReadHostPrimaryPair(other_body_,&story,initial)&&initial.joints==0);
        start_motion();
        OXRMPHostPrimaryContactSample observed{};float smallest=guest_start.x-story_start.x;
        for(int i=0;i<24;++i){
            approach();Fvector g,o;body_->GetPosition(g);other_body_->GetPosition(o);
            CHECK(_valid(g)&&_valid(o)&&g.x>o.x);
            smallest=std::min(smallest,g.x-o.x);
            CHECK(body_->CollisionDamageInfo()->ContactVelocity()==0.f&&other_body_->CollisionDamageInfo()->ContactVelocity()==0.f);
            CHECK(world->ReadHostPrimaryPair(other_body_,&story,observed));
        }
        CHECK(observed.joints>0&&observed.last_step>birth&&observed.last_step<=physics_world()->StepsNum()&&dynamic_callbacks==0);
        const float nominal_shell_sum=(body_->FootRadius()+other_body_->FootRadius())/1.2f;
        std::printf("primary real contact joints=%llu min_center_separation=%.3f shell_sum=%.3f\n",static_cast<unsigned long long>(observed.joints),smallest,nominal_shell_sum);
        // Stock ODE contacts are soft, not exact rigid-body distance. Demand
        // actual approach, no crossing and bounded separation tied to the
        // installed actual shell size (no claim of zero penetration).
        CHECK(smallest<1.2f&&smallest>nominal_shell_sum*.60f);
        // Actual old map row loss revokes this exact pairing permanently;
        // the same pointer returned to the ordinary map cannot revive it.
        list_.net_Unregister(&story);ordinary_registered_=false;
        CHECK(!world->ReadHostPrimaryPair(other_body_,&story,observed));
        list_.net_Register(&story);ordinary_registered_=true;
        CHECK(!world->ReadHostPrimaryPair(other_body_,&story,observed));
        world->ClearHostPrimaryPair();CHECK(!world->ReadHostPrimaryPair(other_body_,&story,observed));
        other_body_->Destroy();CHECK(!other_body_->get_body()&&!other_body_->GetSpatialData().node_ptr);
        list_.net_Unregister(&story);ordinary_registered_=false;
        OXRMPHostBodySample after{};CHECK(!a.is_spawned()&&!a.getReady()&&!story.is_spawned()&&!story.getReady()&&!list_.net_Find(a.ID())&&list_.OXRMP_ExactHostParticipant(&a));
        CHECK(oxrmp_destroy_host_participant_body(&space_,&list_,body_,&a));held_=false;
        CHECK(!body_->get_body()&&!body_->dSpace()&&!body_->GetSpatialData().node_ptr&&!oxrmp_read_host_participant_body(&space_,&list_,body_,&a,after));
        CHECK(list_.OXRMP_UnregisterHostParticipant(&a));registered_=false;
        std::puts("native primary actor0 contact: real two stock native bodies, actual standing/crouch/low caps, denied ceiling expansion, ODE joints and no crossing or generic dynamic callback/damage, exact inverse; production model-less arm denied, no gameplay Ready");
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
        "stalker_restrictor_radius=.42\nmedium_monster_restrictor_radius=.75\nph_collision_damage_factor=.8\nmaterial=actor_fixture\ncamera_height_factor=.83\n";
    static char params[]="-no_cdb_cache";Core.Params=params;
    IReader reader(config,sizeof(config)-1);CInifile settings(&reader);IGame_Persistent persistent;
    g_pGamePersistent=&persistent;pSettings=&settings;CallOfPripyatMode=true;persistent.m_game_params.m_e_game_type=eGameIDSingle;
    TaskScheduler=xr_make_unique<TaskManager>();
    const auto dir=std::filesystem::current_path()/"native-host-primary-contact-fixture";
    std::filesystem::create_directories(dir/"map");material_file(dir/"gamemtl.xr");
    xr_FS=xr_make_unique<CLocatorAPI>();FS.append_path("$game_data$",dir.string().c_str(),nullptr,true);
    FS.append_path("$app_data_root$",dir.string().c_str(),nullptr,true);FS.append_path("$level$",dir.string().c_str(),"map",true);
    GMLib.Load();CHECK(GMLib.CountMaterial()==2&&GMLib.GetLibraryCrc32());
    int rc=0;
    {
        CObjectList list;CObjectSpace space(&persistent.SpatialSpace);
        // Deliberately non-origin actual CFORM with an ordinary flat floor.
        Fvector v[8];v[0].set(100,2,200);v[1].set(106,2,200);v[2].set(100,2,206);v[3].set(106,2,206);
        for(int i=0;i<4;++i){v[i+4]=v[i];v[i+4].y=4.2f;} // 2.2m ceiling, above normal stance
        CDB::TRI tri[4]{};tri[0].verts[0]=0;tri[0].verts[1]=2;tri[0].verts[2]=1;tri[1].verts[0]=1;tri[1].verts[1]=2;tri[1].verts[2]=3;
        for(int i=0;i<2;++i)for(int j=0;j<3;++j)tri[i+2].verts[j]=4+tri[i].verts[2-j];
        hdrCFORM h{};h.version=CFORM_CURRENT_VERSION;h.vertcount=8;h.facecount=4;h.aabb.vMin.set(100,1.9f,200);h.aabb.vMax.set(106,6,206);
        space.Create(v,tri,h,nullptr,nullptr,nullptr,nullptr);persistent.SpatialSpace.initialize(space.GetBoundingVolume());persistent.SpatialSpacePhysic.initialize(space.GetBoundingVolume());
        oxrmp::native_guest::HostBodyColdFixture fixture(space,list);rc=fixture.run(Fvector().set(103,2,203));
    }
    CHECK(!physics_world()&&persistent.SpatialSpacePhysic.Stats.ObjectCount==0);
    GMLib.Unload();FS._destroy();xr_FS=nullptr;TaskScheduler.reset();pSettings=nullptr;g_pGamePersistent=nullptr;CallOfPripyatMode=false;Core.Params=nullptr;
    return rc;
}
int main(){Memory._initialize();const auto ret=run();TaskScheduler.reset();Memory._destroy();return ret;}

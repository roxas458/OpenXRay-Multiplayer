// Compiled into the real pinned xrPhysics PHWorld.cpp by the explicit full
// engine source patch. No body, stepping, callbacks or active Game ownership.
#include "prepared_guest_scene_rows.hpp"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/IRenderable.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include <cmath>
#include <cstdlib>
#include <optional>
#include <thread>
#include <vector>
namespace {
struct PreparedWorldCapture {
    CObjectSpace* space{};CObjectList* objects{};CPHWorld* native{};
    const CInifile* settings{};const IGame_Persistent* persistent{};const CDB::TRI* triangles{};const Fvector* vertices{};
    u32 triangle_count{},vertex_count{},material_crc{};std::size_t material_count{};const void* material_table{};
    std::vector<const ISpatial*> lights;
    std::vector<const ISpatial*> scene_rows; // exact local Scene-owned render-only list
    Fbox bounds,old_bounds;
    float old_damage{},old_step{},old_cfm{},old_erp{},old_spring{},old_damping{};
    dVector3 old_ode_gravity{};dReal old_ode_erp{},old_ode_cfm{};int old_ode_iterations{},old_ode_auto_enable{};
    std::thread::id thread;
    u64 serial{};
};
std::optional<PreparedWorldCapture> prepared_world;
u64 prepared_serial{};
bool finite_vector(const Fvector& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
bool same_vector(const Fvector& a,const Fvector& b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
bool finite_bounds(const Fbox& b){
    return finite_vector(b.vMin)&&finite_vector(b.vMax)&&b.vMin.x<b.vMax.x&&b.vMin.y<b.vMax.y&&b.vMin.z<b.vMax.z&&
        std::abs(b.vMin.x)<=100000.f&&std::abs(b.vMin.y)<=100000.f&&std::abs(b.vMin.z)<=100000.f&&
        std::abs(b.vMax.x)<=100000.f&&std::abs(b.vMax.y)<=100000.f&&std::abs(b.vMax.z)<=100000.f;
}
bool local_params(){
    if(!pSettings||!pSettings->line_exist("physics","object_damage_factor")||!Core.Params||strstr(Core.Params,"-skip_cdb_cache_crc32_check"))return false;
    const char* text=pSettings->r_string("physics","object_damage_factor");if(!text)return false;
    char* end=nullptr;const float damage=std::strtof(text,&end);if(end==text)return false;
    while(*end==' '||*end=='\t'||*end=='\r'||*end=='\n')++end;
    // SetStep computes a local frame remainder only during initialization;
    // reject invalid values rather than dividing before the role is ready.
    return !*end&&std::isfinite(damage)&&damage>=0.f&&damage<=1000.f&&std::isfinite(ph_console::ph_step_time)&&
        ph_console::ph_step_time>=0.001f&&ph_console::ph_step_time<=0.1f&&phIterations>=15&&phIterations<=50&&
        std::isfinite(Device.fTimeDelta)&&Device.fTimeDelta>=0.f&&Device.fTimeDelta<=10.f;
}
// Renderer level_Load legitimately registers native light/hemi entries.
// A persistent guest may later register only explicitly owned native
// renderable instances. They are never CObjectList, collidable or AI rows.
template<class Row>
bool walk_normal(const ISpatial_DB& space,const ISpatial_NODE* node,unsigned depth,u32& nodes,u32& rows,Row& row){
    if(!node||depth>64||++nodes>2000000u)return false;
    for(auto* item:node->items){
        if(!item||++rows>1000000u)return false;
        auto& sd=item->GetSpatialData();
        const auto type=sd.type&~u32(STYPEFLAG_INVALIDSECTOR);
        if(sd.space!=&space||sd.node_ptr!=node||item->dcast_GameObject()||item->dcast_FeelSound())return false;
        const bool visual=type==STYPE_RENDERABLE;
        if(visual){
            // Never cast or dereference a caller-provided pointer; verify
            // only actual objects encountered in the stock native tree.
            // Physical props/idle groups have separately verified stock
            // mesh bounds up to 50m; only exact owner membership below
            // admits any visual. The small item renderer keeps its 5m cap.
            auto* r=item->dcast_Renderable();
            if(!r||item->dcast_Light()||r->renderable_Invisible()||!r->GetRenderData().visual||
               !finite_vector(sd.sphere.P)||!std::isfinite(sd.sphere.R)||sd.sphere.R<=0.f||sd.sphere.R>50.f)return false;
            const auto& m=r->GetRenderData().xform;
            if(!finite_vector(m.i)||!finite_vector(m.j)||!finite_vector(m.k)||!finite_vector(m.c))return false;
        }else if((type!=STYPE_LIGHTSOURCE&&type!=STYPE_LIGHTSOURCEHEMI)||!item->dcast_Light()||item->dcast_Renderable())return false;
        if(!row(item,visual))return false;
    }
    for(auto* child:node->children)if(child&&!walk_normal(space,child,depth+1,nodes,rows,row))return false;
    return true;
}
bool walk_empty_phys(const ISpatial_NODE* node,unsigned depth,u32& nodes)noexcept{
    if(!node||depth>64||++nodes>2000000u||!node->items.empty())return false;
    for(auto* child:node->children)if(child&&!walk_empty_phys(child,depth+1,nodes))return false;
    return true;
}
bool physics_spatial_empty(const IGame_Persistent* persistent)noexcept{
    if(!persistent||persistent!=g_pGamePersistent||!persistent->SpatialSpace.m_root||
       persistent->SpatialSpacePhysic.Stats.ObjectCount!=0)return false;
    u32 nodes=0;
    return walk_empty_phys(persistent->SpatialSpacePhysic.m_root,0,nodes)&&nodes==persistent->SpatialSpacePhysic.Stats.NodeCount;
}
template<class Row>
bool normal_spatial(const IGame_Persistent* persistent,Row row){
    if(!persistent||persistent!=g_pGamePersistent)return false;
    const auto& space=persistent->SpatialSpace;u32 nodes=0,rows=0;
    auto lights_only=[&](const ISpatial* item,bool visual){return !visual&&row(item);};
    return walk_normal(space,space.m_root,0,nodes,rows,lights_only)&&rows==persistent->SpatialSpace.Stats.ObjectCount&&nodes==space.Stats.NodeCount;
}
bool exact_scene(const PreparedWorldCapture& prior,const std::vector<const ISpatial*>& visuals)noexcept{
    try{
        namespace sr=oxrmp::guest_actor::scene_rows;
        if(!prior.persistent||prior.persistent!=g_pGamePersistent||visuals.size()>sr::max_rows)return false;
        const auto& space=prior.persistent->SpatialSpace;u32 nodes=0,rows=0;
        sr::Membership<const ISpatial*> lights(prior.lights),scene(visuals);
        auto expected=[&](const ISpatial* item,bool visual){return visual?scene.see(item):lights.see(item);};
        // Mesh insertion can change octree visitation order, never the
        // exact light identities or accepted render model set. Duplicate,
        // unknown and absent rows are independently rejected.
        return walk_normal(space,space.m_root,0,nodes,rows,expected)&&rows==space.Stats.ObjectCount&&nodes==space.Stats.NodeCount&&
            lights.complete()&&scene.complete();
    }catch(...){return false;}
}
bool exact_lights(const PreparedWorldCapture& prior)noexcept{
    return exact_scene(prior,prior.scene_rows);
}
bool empty_spatial(const PreparedWorldCapture& prior)noexcept{
    return physics_spatial_empty(prior.persistent)&&exact_lights(prior);
}
std::optional<PreparedWorldCapture> capture_world(CObjectSpace* space,CObjectList* objects){
    if(!space||!objects||!physics_spatial_empty(g_pGamePersistent)||!objects->OXRMP_EmptyRegistration()||!local_params()||ph_world||prepared_world||prepared_serial==UINT64_MAX||
       dTriListClass!=-1||dCylinderClassUser!=-1||dRayMotionsClassUser!=-1||
       !ContactFeedBacks.OXRMP_PreparedEmpty()||!ContactEffectors.OXRMP_PreparedEmpty())return {};
    std::vector<const ISpatial*> lights;
    if(!normal_spatial(g_pGamePersistent,[&](const ISpatial* item){lights.push_back(item);return true;})||
       !oxrmp::guest_actor::scene_rows::normalize(lights))return {};
    auto* model=space->GetStaticModel();if(!model)return {};
    if(!model->get_verts_count()||!model->get_tris_count())return {}; // never wait on unloaded CDB
    model->syncronize(); // wait for actual loaded OPCODE tree if built async
    const auto* v=model->get_verts();const auto* t=model->get_tris();
    const auto nv=model->get_verts_count(),nt=model->get_tris_count();const auto& b=space->GetBoundingVolume();
    const auto material_count=GMLib.CountMaterial();
    if(!v||!t||nv<4||nt<2||nv>16000000u||nt>16000000u||!finite_bounds(b)||!material_count||material_count>16384u||
       !GMLib.GetLibraryCrc32()||GMLib.GetLibraryVersion()!=GAMEMTL_VERSION_COP)return {};
    for(const auto* material:GMLib.Materials())if(!material)return {};
    constexpr float tolerance=.02f;
    for(u32 i=0;i<nv;++i)if(!finite_vector(v[i])||v[i].x<b.vMin.x-tolerance||v[i].x>b.vMax.x+tolerance||
        v[i].y<b.vMin.y-tolerance||v[i].y>b.vMax.y+tolerance||v[i].z<b.vMin.z-tolerance||v[i].z>b.vMax.z+tolerance)return {};
    for(u32 i=0;i<nt;++i)if(t[i].verts[0]>=nv||t[i].verts[1]>=nv||t[i].verts[2]>=nv||t[i].material>=material_count)return {};
    dOXRMPWorldGlobals ode{};dWorldOXRMPGetStaticSettings(&ode);
    return PreparedWorldCapture{space,objects,nullptr,pSettings,g_pGamePersistent,t,v,nt,nv,GMLib.GetLibraryCrc32(),material_count,GMLib.Materials().data(),std::move(lights),{},
        b,phBoundaries,object_damage_factor,fixed_step,world_cfm,world_erp,world_spring,world_damping,
        {ode.gravity[0],ode.gravity[1],ode.gravity[2],ode.gravity[3]},
        ode.erp,ode.cfm,ode.iterations,dWorldGetAutoEnableDepthSF1(nullptr),
        std::this_thread::get_id(),++prepared_serial};
}
bool world_owner(u64 serial,const CObjectSpace* space,const CObjectList* objects)noexcept{
    return prepared_world&&serial&&prepared_world->serial==serial&&prepared_world->space==space&&prepared_world->objects==objects&&
        prepared_world->persistent==g_pGamePersistent&&prepared_world->thread==std::this_thread::get_id()&&ph_world&&prepared_world->native==ph_world&&ph_world->PreparedOnly();
}
}
bool CPHWorld::PreparedRetirable(const CObjectSpace* os,const CObjectList* lo)noexcept{
#if defined(OXRMP_PREPARED_GUEST_BODY)
    if(oxrmp_body||oxrmp_body_owner||oxrmp_body_phase!=PreparedBodyPhase::empty)return false;
#endif
    return PreparedOnly()&&!oxrmp_initializing&&b_exist&&!oxrmp_frame_registered&&!b_processing&&!b_world_freezed&&
        prepared_world&&prepared_world->scene_rows.empty()&&physics_spatial_empty(prepared_world->persistent)&&normal_spatial(prepared_world->persistent,[](const ISpatial*)noexcept{return true;})&&
        os&&lo&&m_object_space==os&&m_level_objects==lo&&lo->OXRMP_EmptyRegistration()&&m_steps_num==0&&m_steps_short_num==0&&
        m_objects.count()==0&&m_freezed_objects.count()==0&&m_recently_disabled_objects.count()==0&&m_update_objects.count()==0&&
        m_freezed_update_objects.count()==0&&r_spatial.empty()&&m_commander&&m_commander->OXRMP_PreparedEmpty()&&
        Mesh.GetGeom()&&m_motion_ray&&ContactGroup&&ContactGroup->num==0&&ContactFeedBacks.OXRMP_PreparedEmpty()&&ContactEffectors.OXRMP_PreparedEmpty()&&
        !m_default_contact_shotmark&&!m_default_character_contact_shotmark&&!physics_step_time_callback;
}
bool CPHWorld::PreparedEmpty(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return PreparedRetirable(os,lo)&&empty_spatial(*prepared_world);
}
u64 oxrmp_prepare_physics_world(CObjectSpace* os,CObjectList* lo){
    auto checked=capture_world(os,lo);if(!checked)return 0;
    // The pinned custom ODE core requires the real singleton while building
    // its static mesh/ray/contact resources. Never fake an active Game/actor.
    // Non-vetoable stock allocation failures cannot be recovered as Ready.
    try{
        ph_world=xr_new<CPHWorld>();checked->native=ph_world;prepared_world=std::move(*checked);
        ph_world->CreatePrepared(os,lo);
    }catch(...){std::abort();}
    if(!ph_world->PreparedEmpty(os,lo))std::abort();
    return prepared_world->serial;
}
bool oxrmp_prepared_world_exact(u64 serial,const CObjectSpace* os,const CObjectList* lo)noexcept{
    if(!world_owner(serial,os,lo)||!ph_world->PreparedEmpty(os,lo))return false;
    const auto& s=*prepared_world;
    auto& space=*s.space;const auto* model=space.GetStaticModel();const auto& b=space.GetBoundingVolume();
    return s.settings==pSettings&&model&&model->get_tris()==s.triangles&&model->get_verts()==s.vertices&&
        model->get_tris_count()==s.triangle_count&&model->get_verts_count()==s.vertex_count&&same_vector(b.vMin,s.bounds.vMin)&&same_vector(b.vMax,s.bounds.vMax)&&
        GMLib.CountMaterial()==s.material_count&&GMLib.GetLibraryCrc32()==s.material_crc&&GMLib.Materials().data()==s.material_table;
}
bool oxrmp_destroy_prepared_world(u64 serial,const CObjectSpace* os,const CObjectList* lo)noexcept{
    // Even if fresh receipt/material evidence disappeared, the exact empty
    // native owner must still unwind while its local ObjectSpace/List live.
    if(!world_owner(serial,os,lo)||!ph_world->PreparedRetirable(os,lo))return false;
    const auto& prior=*prepared_world;
    ph_world->Destroy();xr_delete(ph_world);
    ContactGroup=nullptr; // stock Destroy leaves an idle stale group pointer
    phBoundaries=prior.old_bounds;object_damage_factor=prior.old_damage;fixed_step=prior.old_step;
    world_cfm=prior.old_cfm;world_erp=prior.old_erp;world_spring=prior.old_spring;world_damping=prior.old_damping;
    const dOXRMPWorldGlobals restored{{prior.old_ode_gravity[0],prior.old_ode_gravity[1],prior.old_ode_gravity[2],prior.old_ode_gravity[3]},
        prior.old_ode_erp,prior.old_ode_cfm,prior.old_ode_iterations};
    dWorldOXRMPSetStaticSettings(&restored);
    dWorldSetAutoEnableDepthSF1(nullptr,prior.old_ode_auto_enable);
    const bool reset=physics_spatial_empty(prior.persistent)&&normal_spatial(prior.persistent,[](const ISpatial*)noexcept{return true;})&&
        !ph_world&&dTriListClass==-1&&dCylinderClassUser==-1&&dRayMotionsClassUser==-1;
    prepared_world.reset();
    return reset;
}

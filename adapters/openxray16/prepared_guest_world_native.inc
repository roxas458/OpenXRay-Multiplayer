// Compiled into the real pinned xrPhysics PHWorld.cpp by the explicit full
// engine source patch. No body, stepping, callbacks or active Game ownership.
#include "xrEngine/xr_object_list.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include <cmath>
#include <cstdlib>
#include <optional>
#include <thread>
namespace {
struct PreparedWorldCapture {
    CObjectSpace* space{};CObjectList* objects{};CPHWorld* native{};
    const CInifile* settings{};const CDB::TRI* triangles{};const Fvector* vertices{};
    u32 triangle_count{},vertex_count{},material_crc{};std::size_t material_count{};const void* material_table{};
    Fbox bounds,old_bounds;
    float old_damage{},old_step{},old_cfm{},old_erp{},old_spring{},old_damping{};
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
std::optional<PreparedWorldCapture> capture_world(CObjectSpace* space,CObjectList* objects){
    if(!space||!objects||!objects->OXRMP_EmptyRegistration()||!local_params()||ph_world||prepared_world||prepared_serial==UINT64_MAX||
       dTriListClass!=-1||dCylinderClassUser!=-1||dRayMotionsClassUser!=-1||
       !ContactFeedBacks.OXRMP_PreparedEmpty()||!ContactEffectors.OXRMP_PreparedEmpty())return {};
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
    return PreparedWorldCapture{space,objects,nullptr,pSettings,t,v,nt,nv,GMLib.GetLibraryCrc32(),material_count,GMLib.Materials().data(),
        b,phBoundaries,object_damage_factor,fixed_step,world_cfm,world_erp,world_spring,world_damping,std::this_thread::get_id(),++prepared_serial};
}
bool world_owner(u64 serial,const CObjectSpace* space,const CObjectList* objects)noexcept{
    return prepared_world&&serial&&prepared_world->serial==serial&&prepared_world->space==space&&prepared_world->objects==objects&&
        prepared_world->thread==std::this_thread::get_id()&&ph_world&&prepared_world->native==ph_world&&ph_world->PreparedOnly();
}
}
bool CPHWorld::PreparedEmpty(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return PreparedOnly()&&!oxrmp_initializing&&b_exist&&!oxrmp_frame_registered&&!b_processing&&!b_world_freezed&&
        os&&lo&&m_object_space==os&&m_level_objects==lo&&lo->OXRMP_EmptyRegistration()&&m_steps_num==0&&m_steps_short_num==0&&
        m_objects.count()==0&&m_freezed_objects.count()==0&&m_recently_disabled_objects.count()==0&&m_update_objects.count()==0&&
        m_freezed_update_objects.count()==0&&r_spatial.empty()&&m_commander&&m_commander->OXRMP_PreparedEmpty()&&
        Mesh.GetGeom()&&m_motion_ray&&ContactGroup&&ContactGroup->num==0&&ContactFeedBacks.OXRMP_PreparedEmpty()&&ContactEffectors.OXRMP_PreparedEmpty()&&
        !m_default_contact_shotmark&&!m_default_character_contact_shotmark&&!physics_step_time_callback;
}
u64 oxrmp_prepare_physics_world(CObjectSpace* os,CObjectList* lo){
    auto checked=capture_world(os,lo);if(!checked)return 0;
    // The pinned custom ODE core requires the real singleton while building
    // its static mesh/ray/contact resources. Never fake an active Game/actor.
    // Non-vetoable stock allocation failures cannot be recovered as Ready.
    try{
        ph_world=xr_new<CPHWorld>();checked->native=ph_world;prepared_world=*checked;
        ph_world->CreatePrepared(os,lo);
    }catch(...){std::abort();}
    if(!ph_world->PreparedEmpty(os,lo))std::abort();
    return checked->serial;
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
    if(!world_owner(serial,os,lo)||!ph_world->PreparedEmpty(os,lo))return false;
    const auto prior=*prepared_world;
    ph_world->Destroy();xr_delete(ph_world);
    ContactGroup=nullptr; // stock Destroy leaves an idle stale group pointer
    phBoundaries=prior.old_bounds;object_damage_factor=prior.old_damage;fixed_step=prior.old_step;
    world_cfm=prior.old_cfm;world_erp=prior.old_erp;world_spring=prior.old_spring;world_damping=prior.old_damping;
    prepared_world.reset();
    return !ph_world&&dTriListClass==-1&&dCylinderClassUser==-1&&dRayMotionsClassUser==-1;
}

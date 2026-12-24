"""Optional actual private prepared actor body, exact one-shot create/destroy, never steps."""
from patch_prepared_guest_actor import replace

def edits(root, prior):
    out={};physics=root/"src/xrPhysics";game=root/"src/xrGame"
    path=physics/"IPHWorld.h"
    data=replace(prior[path],"XRPHYSICS_API bool oxrmp_destroy_prepared_world(u64 serial, const CObjectSpace* os, const CObjectList* lo) noexcept;","""XRPHYSICS_API bool oxrmp_destroy_prepared_world(u64 serial, const CObjectSpace* os, const CObjectList* lo) noexcept;
class CPHCharacter;
class IPhysicsShellHolder;
struct OXRMPPreparedBodyParams {
    Fvector foot, size, restrictor_radii;
    u16 material;
    float mass, air_control, collision_damage_squared, jump_speed;
    float restrictor_height{}; // actual unchanged stock initial restrictor height
};
XRPHYSICS_API bool oxrmp_prepared_body_clearance(u64 serial, const CObjectSpace* os, const CObjectList* lo, const Fvector& foot, const Fvector& size);
XRPHYSICS_API bool oxrmp_prepare_physics_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& params);
XRPHYSICS_API bool oxrmp_prepared_body_exact(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, const IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& params) noexcept;
XRPHYSICS_API bool oxrmp_destroy_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, const IPhysicsShellHolder* owner) noexcept;
XRPHYSICS_API bool oxrmp_refresh_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& prior, const Fvector& next_foot);
XRPHYSICS_API bool oxrmp_refresh_solved_prepared_body(u64, const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&, const Fvector&);
class ISpatial;
XRPHYSICS_API bool oxrmp_publish_prepared_scene_rows(u64 serial, const CObjectSpace*, const CObjectList*, const ISpatial* const*, std::size_t) noexcept;
XRPHYSICS_API bool oxrmp_retire_prepared_scene_rows(u64 serial, const CObjectSpace*, const CObjectList*) noexcept;""","explicit native private body API")
    out[path]=data
    path=physics/"PHWorld.h"
    data=replace(prior[path],"class CObjectList;\nclass CPHWorld", "class CObjectList;\nclass CPHActorCharacter;\nclass CPHWorld","forward actual native subtype")
    data=replace(data,"    bool oxrmp_frame_registered{};","""    bool oxrmp_frame_registered{};
    // Never transition PreparedOnly to ordinary gameplay. Only the exact
    // synchronous expected character may enter and leave the private list.
    enum class PreparedBodyPhase : u8 { empty, adding, held, removing };
    PreparedBodyPhase oxrmp_body_phase{PreparedBodyPhase::empty};
    CPHActorCharacter* oxrmp_body{};
    const IPhysicsShellHolder* oxrmp_body_owner{};
    OXRMPPreparedBodyParams oxrmp_body_params{};
    bool PreparedBodyCommon(const CObjectSpace*, const CObjectList*) noexcept;
    bool PreparedBodyStateExact(const CObjectSpace*, const CObjectList*, CPHCharacter*, const IPhysicsShellHolder*, const OXRMPPreparedBodyParams&) noexcept;""","native body role appended without changing existing stock offsets")
    data=replace(data,"    bool PreparedEmpty(const CObjectSpace* os, const CObjectList* lo) noexcept;","""    bool PreparedEmpty(const CObjectSpace* os, const CObjectList* lo) noexcept;
    bool PreparedBodyAdding(const CPHObject*) noexcept;
    bool PreparedBodyRemoving(const CPHObject*) noexcept;
    bool PreparedSceneRowsHeld(const CObjectSpace*, const CObjectList*) noexcept;
    bool PreparedSceneRowsRetirable(const CObjectSpace*, const CObjectList*) noexcept;
    bool PrepareBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&);
    bool PreparedBodyExact(const CObjectSpace*, const CObjectList*, CPHCharacter*, const IPhysicsShellHolder*, const OXRMPPreparedBodyParams&) noexcept;
    bool DestroyPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, const IPhysicsShellHolder*) noexcept;
    bool RefreshPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&);
    bool RefreshSolvedPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&, const Fvector&);""","native role methods")
    out[path]=data
    path=physics/"PHWorld.cpp"
    data=replace(prior[path],"void CPHWorld::AddObject(CPHObject* object)\n{\n    R_ASSERT(!PreparedOnly());","void CPHWorld::AddObject(CPHObject* object)\n{\n    R_ASSERT(!PreparedOnly() || PreparedBodyAdding(object));","allow exactly owner-armed add, no generic physics row")
    data=replace(data,"void CPHWorld::RemoveObject(PH_OBJECT_I i) { R_ASSERT(!PreparedOnly());", "void CPHWorld::RemoveObject(PH_OBJECT_I i) { R_ASSERT(!PreparedOnly() || PreparedBodyRemoving(*i));","allow exact inverse only")
    data=replace(data,"void CPHWorld::GetState(V_PH_WORLD_STATE& state)\n{", "void CPHWorld::GetState(V_PH_WORLD_STATE& state)\n{\n    R_ASSERT(!PreparedOnly());", "no stock world state export of the private prepared body")
    out[path]=data+b'\n#include "oxrmp_prepared_body_native.inc"\n'
    path=physics/"PHSimpleCharacter.h"
    data=replace(path.read_bytes(),"public:\n    CPHSimpleCharacter();","protected:\n    void CreateCore(dVector3 sizes, bool deferred);\npublic:\n    CPHSimpleCharacter();","explicit private deferred native base initialization")
    out[path]=data
    path=physics/"PHSimpleCharacter.cpp"
    data=replace(prior[path],"    R_ASSERT(!ph_world || !ph_world->PreparedOnly()); // refuse BEFORE body/geometry allocation\n    if (b_exist)","""    R_ASSERT(!ph_world || !ph_world->PreparedOnly()); // ordinary Create refused BEFORE allocation
    CreateCore(sizes, false);
}
void CPHSimpleCharacter::CreateCore(dVector3 sizes, bool deferred)
{
    R_ASSERT(ph_world && (!deferred ? !ph_world->PreparedOnly() : ph_world->PreparedBodyAdding(this)));
    if (b_exist)""","normal stock Create stays guarded, only exact deferred owner")
    data=replace(data,"    CPHObject::activate();\n    spatial_register();\n    m_last_move.set(0, 0, 0);","    if (!deferred) { CPHObject::activate(); spatial_register(); }\n    m_last_move.set(0, 0, 0);","defer registration before exact native foot and restrictors")
    out[path]=data
    path=physics/"PHActorCharacter.h"
    data=replace(prior[path],"class CPhysicShellHolder;", "class CPhysicShellHolder;\nstruct OXRMPPreparedBodyParams;", "exact body params forward declaration")
    data=replace(data,"    void ClearRestrictors();","""    friend class CPHWorld;
    void CreateRestrictors(dVector3 sizes, bool update_slide);
    bool CreatePreparedBody(dVector3 sizes, const OXRMPPreparedBodyParams& params);
    bool PreparedBodyGeoms(const OXRMPPreparedBodyParams& params) noexcept;
    void ClearRestrictors();""","private exact role methods")
    out[path]=data
    path=physics/"PHActorCharacter.cpp"
    data=replace(path.read_bytes(),'#include "PhysicsCommon.h"','#include "PhysicsCommon.h"\n#include "PHWorld.h"\n#include <cmath>',"explicit native world body ownership guard")
    data=replace(data,"    inherited::Create(sizes);\n    if (!b_single_game)","""    inherited::Create(sizes);
    CreateRestrictors(sizes, true);
}
void CPHActorCharacter::CreateRestrictors(dVector3 sizes, bool update_slide)
{
    if (!b_single_game)""","shared stock subtype initialization, ordinary path unchanged")
    data=replace(data,"    if (slide_material_index == GAMEMTL_NONE_IDX)", "    if (update_slide && slide_material_index == GAMEMTL_NONE_IDX)","no solver slide material cache mutation for no-step prepared role")
    data=replace(data,"void CPHActorCharacter::ValidateWalkOn()", """bool CPHActorCharacter::CreatePreparedBody(dVector3 sizes, const OXRMPPreparedBodyParams& params)
{
    R_ASSERT(ph_world && ph_world->PreparedBodyAdding(this) && b_single_game && !b_exist && !GetSpatialData().node_ptr && !is_active());
    CreateCore(sizes, true);
    CreateRestrictors(sizes, false);
    SetMaterial(params.material);
    SetAirControlFactor(params.air_control);
    SetCollisionDamageFactor(params.collision_damage_squared);
    SetPosition(params.foot); // native ODE center = approved foot + wheel radius
    R_ASSERT(!GetSpatialData().node_ptr && !is_active());
    const auto& sd=GetSpatialData();Fvector actual;GetPosition(actual);
    const auto* db=sd.space;const auto& sphere=sd.sphere;
    // Validate actual native dimensions/root/spatial sphere before either
    // registration. Destroy also supports an existing nonactivated body.
    if(!PreparedBodyGeoms(params)||!std::isfinite(actual.x)||!std::isfinite(actual.y)||!std::isfinite(actual.z)||actual.distance_to_sqr(params.foot)>.0005f*.0005f||!db||!db->m_root||
       !std::isfinite(sphere.R)||sphere.R<=0||!std::isfinite(sphere.P.x)||!std::isfinite(sphere.P.y)||!std::isfinite(sphere.P.z)||
       std::abs(sphere.P.x-db->m_center.x)+sphere.R>2*db->m_bounds||
       std::abs(sphere.P.y-db->m_center.y)+sphere.R>2*db->m_bounds||
       std::abs(sphere.P.z-db->m_center.z)+sphere.R>2*db->m_bounds){Destroy();return false;}
    CPHObject::activate();
    spatial_register(); // stock get_spatial_params recalculates at approved foot
    return true;
}
bool CPHActorCharacter::PreparedBodyGeoms(const OXRMPPreparedBodyParams& params) noexcept
{
    const auto& size=params.size;const auto& radii=params.restrictor_radii;const auto material=params.material;
    if(m_air_control_factor!=params.air_control||m_collision_damage_factor!=params.collision_damage_squared||jump_up_velocity!=params.jump_speed)return false;
    if (!b_exist || !m_body || !dSpace() || !m_geom_shell || !m_wheel || !m_hat || !m_cap || m_restrictors.size()!=3 || dSpaceGetNumGeoms(dSpace())!=7) return false;
    dMass mass;dBodyGetMass(m_body,&mass);
    if(!std::isfinite(mass.mass)||std::abs(mass.mass-params.mass)>.0005f)return false;
    const float expected_radii[]={radii.x,radii.y,radii.z};
    const auto close=[](float a,float b){return std::isfinite(a)&&std::isfinite(b)&&std::abs(a-b)<=.0005f;};
    unsigned index=0;
    for (auto* restrictor:m_restrictors)
    {
        if (!restrictor || restrictor->m_character!=this || !restrictor->m_restrictor || !restrictor->m_restrictor_transform ||
            dGeomGetBody(restrictor->m_restrictor_transform)!=m_body) return false;
        float radius{},height{};dGeomCylinderGetParams(restrictor->m_restrictor,&radius,&height);
        if (!close(radius,expected_radii[index++]) || !close(height,params.restrictor_height>0.f?params.restrictor_height:size.y)) return false;
        const auto* ud=dGeomGetUserData(restrictor->m_restrictor);
        if (!ud || ud->material!=material || ud->ph_object!=this || ud->ph_ref_object!=m_phys_ref_object || ud->b_static_colide) return false;
    }
    const float radius=std::min(size.x,size.z)*.5f,raw_cylinder=size.y-2.f*radius,cylinder=raw_cylinder<0.f?.01f:raw_cylinder;
    const float k=1.20f,doun=radius*std::sqrt(1.f-1.f/k/k)/2.f;
    float shell_r{},shell_h{};dGeomCylinderGetParams(m_geom_shell,&shell_r,&shell_h);
    if (!close(shell_r,radius/k)||!close(shell_h,cylinder+doun)||!close(dGeomSphereGetRadius(m_wheel),radius)||
        !close(dGeomSphereGetRadius(m_hat),radius/k)||!close(dGeomSphereGetRadius(m_cap),radius*2.f)) return false;
    for(auto* attached:{m_wheel,m_shell_transform,m_hat_transform,m_cap_transform})
        if(!attached||dGeomGetBody(attached)!=m_body)return false;
    for (auto* geom:{m_geom_shell,m_wheel,m_hat,m_cap})
    {
        const auto* ud=geom?dGeomGetUserData(geom):nullptr;
        if (!ud || ud->material!=material || ud->ph_object!=this || ud->ph_ref_object!=m_phys_ref_object) return false;
    }
    return true;
}
void CPHActorCharacter::ValidateWalkOn()""","actual stock body, native geoms and before registration footprint")
    out[path]=data
    path=physics/"PHObject.cpp"
    data=path.read_bytes()
    for signature in ("void CPHObject::Collide()","bool CPHObject::step_single(dReal step)"):
        data=replace(data,signature+"\n{",signature+"\n{\n    R_ASSERT(!ph_world || !ph_world->PreparedOnly());","no direct callback/collision for prepared private body")
    data=replace(data,"    // general idea:\n    // perform normal step", "    R_ASSERT(!ph_world || !ph_world->PreparedOnly());\n    // general idea:\n    // perform normal step","deny direct prediction")
    data=replace(data,"    ph_world->r_spatial.clear();\n    reinit_single();\n    Collide();","    R_ASSERT(!ph_world || !ph_world->PreparedOnly());\n    ph_world->r_spatial.clear();\n    reinit_single();\n    Collide();","deny direct object step")
    data=replace(data,"bool CPHObject::DoCollideObj()\n{", "bool CPHObject::DoCollideObj()\n{\n    R_ASSERT(!ph_world || !ph_world->PreparedOnly());","deny direct object contact probe")
    out[path]=data
    path=game/"PHMovementControl.h"
    data=replace(prior[path],"    bool prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept;","""    bool prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept;
private:
    friend class oxrmp::guest_actor::Prepared;
    bool configure_prepared_body(const CPhysicsShellHolder* owner, const oxrmp::guest_actor::body_config::Config& config, const Fvector& foot);
    bool accept_prepared_body_position(const CPhysicsShellHolder* owner, const Fvector& foot) noexcept;
    bool accept_prepared_body_stance(const CPhysicsShellHolder* owner, u32 id, const Fvector& foot) noexcept;
    float prepared_collision_factor() const noexcept { return fCollisionDamageFactor*fCollisionDamageFactor; }
public:""","exact native local movement configuration")
    data=replace(data,"#pragma once", "#pragma once\nnamespace oxrmp::guest_actor { class Prepared; namespace body_config { struct Config; } }", "prepared local config forward declaration")
    out[path]=data
    path=game/"PHMovementControl.cpp"
    data=replace(prior[path],"void CPHMovementControl::AllocateCharacterObject(CharacterType type)","""bool CPHMovementControl::configure_prepared_body(const CPhysicsShellHolder* owner, const oxrmp::guest_actor::body_config::Config& config, const Fvector& foot)
{
    if (!owner || pObject!=static_cast<const IGameObject*>(owner) || eCharacterType!=actor || !m_character ||
        !physics_world() || m_character->b_exist || m_character->get_body() || m_character->dSpace() ||
        m_character->is_active() || m_capture || m_character->PhysicsRefObject()!=owner ||
        m_character->RestrictionType()!=rtActor || m_character->GetSpatialData().node_ptr ||
        !m_character->CastActorCharacter() || !m_character->CastActorCharacter()->prepared_single_mode()) return false;
    for (unsigned n=0;n<3;++n) {
        const auto& b=config.boxes[n];Fbox box;
        box.set(b.minimum[0],b.minimum[1],b.minimum[2],b.maximum[0],b.maximum[1],b.maximum[2]);SetBox(n,box);
    }
    ActivateBox(0); // stock no-body branch only; no native SetBox on empty geom
    SetCrashSpeeds(config.crash_min,config.crash_max);SetMass(config.mass);
    SetAirControlParam(config.air_control);SetJumpUpVelocity(config.jump_speed);
    if(config.collision_damage_factor)fCollisionDamageFactor=*config.collision_damage_factor;
    else if(fCollisionDamageFactor!=1.f)return false; // actual stock ctor default
    const ERestrictionType kinds[]={rtStalker,rtStalkerSmall,rtMonsterMedium};
    for(unsigned n=0;n<3;++n)if(config.restrictor_radius[n])SetActorRestrictorRadius(kinds[n],*config.restrictor_radius[n]);
    vPosition.set(foot); // no SetPosition on uncreated character
    trying_times[0]=trying_times[1]=trying_times[2]=trying_times[3]=u32(-1);
    for(auto& pose:trying_poses)pose.set(vPosition);
    for(unsigned n=0;n<3;++n){
        const auto& b=config.boxes[n];const auto& native=Boxes()[n];
        if(native.x1!=b.minimum[0]||native.y1!=b.minimum[1]||native.z1!=b.minimum[2]||
           native.x2!=b.maximum[0]||native.y2!=b.maximum[1]||native.z2!=b.maximum[2])return false;
    }
    const auto& standing=config.boxes[0];
    return GetMass()==config.mass && BoxID()==0&&Box().x1==standing.minimum[0]&&Box().x2==standing.maximum[0]&&
        Box().y1==standing.minimum[1]&&Box().y2==standing.maximum[1]&&Box().z1==standing.minimum[2]&&Box().z2==standing.maximum[2];
}
bool CPHMovementControl::accept_prepared_body_position(const CPhysicsShellHolder* owner, const Fvector& foot) noexcept
{
    // The prepared world has already checked and updated the actual native
    // body. Synchronize only this existing controller's private read cache;
    // never call SetPosition, Calculate, or a stock movement callback here.
    if (!owner || pObject!=static_cast<const IGameObject*>(owner) || eCharacterType!=actor || !physics_world() ||
        !m_character || !m_character->b_exist || !m_character->get_body() || !m_character->is_active() || m_character->IsFreezed() ||
        m_capture || m_character->PhysicsRefObject()!=owner || !m_character->GetSpatialData().node_ptr ||
        !m_character->CastActorCharacter() || !m_character->CastActorCharacter()->prepared_single_mode() ||
        !std::isfinite(foot.x) || !std::isfinite(foot.y) || !std::isfinite(foot.z)) return false;
    Fvector actual;m_character->GetPosition(actual);
    if (!std::isfinite(actual.x) || !std::isfinite(actual.y) || !std::isfinite(actual.z) ||
        actual.distance_to_sqr(foot)>.0005f*.0005f) return false;
    vPosition.set(foot);vVelocity.set(0,0,0);fActualVelocity=0.f;
    trying_times[0]=trying_times[1]=trying_times[2]=trying_times[3]=u32(-1);
    for(auto& pose:trying_poses)pose.set(vPosition);
    return true;
}
bool CPHMovementControl::accept_prepared_body_stance(const CPhysicsShellHolder* owner, u32 id, const Fvector& foot) noexcept
{
    // Geometry/foot have already been verified by the exact private world.
    // Stock ActivateBox would resize the body again; only synchronize its
    // actual controller box and read cache. No dynamic activation probe.
    if(id>=3||!accept_prepared_body_position(owner,foot))return false;
    Fvector size;boxes[id].getsize(size);
    if(!std::isfinite(size.x)||!std::isfinite(size.y)||!std::isfinite(size.z)||
       std::abs(m_character->FootRadius()-std::min(size.x,size.z)*.5f)>.0005f)return false;
    m_dwCurBox=id;aabb.set(boxes[id]);return BoxID()==id;
}
void CPHMovementControl::AllocateCharacterObject(CharacterType type)""","native movement defaults and exact configured capsule, checked held body cache")
    data=replace(data,'#include "xrPhysics/PHActorCharacter.h"','#include "xrPhysics/PHActorCharacter.h"\n#include "prepared_guest_body_config.hpp"',"stock local config")
    out[path]=data
    path=game/"material_manager.h"
    out[path]=replace(prior[path],"    virtual void Load(LPCSTR section);", """    bool prepared_loaded_for(const IGameObject* owner,const CPHMovementControl* movement,u16 self,u16 last) const noexcept
    { return m_object==owner && m_movement_control==movement && m_my_material_idx==self && m_last_material_idx==last; }
    virtual void Load(LPCSTR section);""", "exact loaded actor material owner")
    path=physics/"CMakeLists.txt"
    out[path]=prior[path]+b'\ntarget_compile_definitions(xrPhysics PRIVATE OXRMP_PREPARED_GUEST_BODY=1)\n'
    return out

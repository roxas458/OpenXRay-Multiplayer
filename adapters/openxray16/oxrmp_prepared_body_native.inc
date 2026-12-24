// Actual pinned xrPhysics owner-thread body resource transaction. No generic
// CActor spawn/registration, stock Game, solver step, native packet or Ready.
#include "PHActorCharacter.h"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "IPhysicsShellHolder.h"
#endif
namespace {
bool pose_near(const Fvector& a,const Fvector& b)noexcept{
    return finite_vector(a)&&finite_vector(b)&&std::abs(a.x-b.x)<=.0005f&&std::abs(a.y-b.y)<=.0005f&&std::abs(a.z-b.z)<=.0005f;
}
bool body_clearance(const PreparedWorldCapture& prior,const Fvector& foot,const Fvector& size){
    if(!finite_vector(foot)||!finite_vector(size)||size.x<.1f||size.x>2.f||size.z<.1f||size.z>2.f||
       size.y<.2f||size.y>3.2f)return false;
    const auto radius=std::min(size.x,size.z)*.5f,height=size.y;
    if(height<2.f*radius)return false;
    const auto& b=prior.bounds;
    if(foot.x-radius<b.vMin.x||foot.x+radius>b.vMax.x||foot.z-radius<b.vMin.z||foot.z+radius>b.vMax.z||
       foot.y<b.vMin.y||foot.y+height>b.vMax.y)return false;
    // Conservative native full-triangle query against the actual loaded CDB
    // model. Use actual wheel radius/native standing height, not host walk's
    // smaller approximation. The only excluded slab is 1.5 cm at the foot:
    // stock host coordinates round to centimeters. Never relocate the foot.
    constexpr float floor_slop=.015f;
    Fvector dim,center;dim.set(radius,(height-floor_slop)*.5f,radius);
    center.set(foot.x,foot.y+floor_slop+dim.y,foot.z);
    const auto* model=prior.space->GetStaticModel();
    if(!model)return false;
    CDB::COLLIDER query;query.box_query(CDB::OPT_FULL_TEST|CDB::OPT_ONLYFIRST,model,center,dim);
    if(query.r_count()!=0)return false; // includes any passable triangle, conservative
    // Independently confirm local support without a native ODE contact step.
    // Conservative outer wheel-ring samples avoid pretending a remote
    // centimetre on an edge/floating plane is a safe original root.
    const float r=radius*.9f,d=r*.70710678f;
    const Fvector offsets[]={Fvector().set(0,0,0),Fvector().set(r,0,0),Fvector().set(-r,0,0),
        Fvector().set(0,0,r),Fvector().set(0,0,-r),
        Fvector().set(d,0,d),Fvector().set(d,0,-d),Fvector().set(-d,0,d),Fvector().set(-d,0,-d)};
    Fvector down;down.set(0,-1,0);
    for(auto offset:offsets){
        auto top=foot;top.add(offset);top.y+=.05f;
        query.ray_query(CDB::OPT_ONLYNEAREST,model,top,down,.10f);
        if(query.r_count()!=1||!std::isfinite(query.r_begin()->range)||std::abs(query.r_begin()->range-.05f)>floor_slop)return false;
        const auto* hit=query.r_begin();
        if(hit->id<0||u32(hit->id)>=prior.triangle_count)return false;
        const auto& tri=prior.triangles[hit->id];if(tri.material>=prior.material_count||!GMLib.GetMaterialByIdx(tri.material)||
            GMLib.GetMaterialByIdx(tri.material)->Flags.test(SGameMtl::flPassable)||
            tri.verts[0]>=prior.vertex_count||tri.verts[1]>=prior.vertex_count||tri.verts[2]>=prior.vertex_count)return false;
        Fvector x,y,normal;x.sub(prior.vertices[tri.verts[1]],prior.vertices[tri.verts[0]]);
        y.sub(prior.vertices[tri.verts[2]],prior.vertices[tri.verts[0]]);normal.crossproduct(x,y);
        const auto norm=normal.magnitude();if(!finite_vector(normal)||!std::isfinite(norm)||norm<.00001f||
            std::abs(normal.y)<norm*.85f)return false;
    }
    return true;
}
bool walk_body_index(const ISpatial_DB& db,const ISpatial_NODE* node,const CPHActorCharacter* body,
                     unsigned depth,u32& nodes,u32& rows)noexcept{
    if(!node||depth>64||++nodes>2000000u)return false;
    for(auto* row:node->items){
        if(!row||row!=static_cast<const ISpatial*>(body)||++rows!=1||
           row->GetSpatialData().space!=&db||row->GetSpatialData().node_ptr!=node||
           (row->GetSpatialData().type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC)return false;
    }
    for(auto* child:node->children)if(child&&!walk_body_index(db,child,body,depth+1,nodes,rows))return false;
    return true;
}
bool one_body_index(const PreparedWorldCapture& prior,const CPHActorCharacter* body)noexcept{
    if(!body||prior.persistent!=g_pGamePersistent)return false;
    const auto& db=prior.persistent->SpatialSpacePhysic;u32 nodes=0,rows=0;
    return walk_body_index(db,db.m_root,body,0,nodes,rows)&&rows==1&&rows==db.Stats.ObjectCount&&nodes==db.Stats.NodeCount;
}
bool actual_asset_identity(const PreparedWorldCapture& s)noexcept{
    const auto* model=s.space->GetStaticModel();const auto& b=s.space->GetBoundingVolume();
    return s.settings==pSettings&&model&&model->get_tris()==s.triangles&&model->get_verts()==s.vertices&&
        model->get_tris_count()==s.triangle_count&&model->get_verts_count()==s.vertex_count&&same_vector(b.vMin,s.bounds.vMin)&&same_vector(b.vMax,s.bounds.vMax)&&
        GMLib.CountMaterial()==s.material_count&&GMLib.GetLibraryCrc32()==s.material_crc&&GMLib.Materials().data()==s.material_table;
}
}
bool CPHWorld::PreparedBodyAdding(const CPHObject* body)noexcept{
    return PreparedOnly()&&oxrmp_body_phase==PreparedBodyPhase::adding&&body&&body==oxrmp_body&&m_objects.count()==0&&
        !b_processing&&!b_world_freezed&&!oxrmp_frame_registered;
}
bool CPHWorld::PreparedBodyRemoving(const CPHObject* body)noexcept{
    return PreparedOnly()&&oxrmp_body_phase==PreparedBodyPhase::removing&&body&&body==oxrmp_body&&m_objects.count()==1&&
        *m_objects.begin()==body&&!b_processing&&!b_world_freezed&&!oxrmp_frame_registered;
}
bool CPHWorld::PreparedBodyCommon(const CObjectSpace* os,const CObjectList* lo)noexcept{
    bool exact_list=lo&&lo->OXRMP_EmptyRegistration();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    // Matched registered quarantine only. The stock list independently
    // proves its one NETID pointer, no active/sleeping/update/destroy rows.
    // Body ownership is checked separately by PreparedBodyExact/Removing.
    if(!exact_list&&lo&&oxrmp_body_owner){
        const auto* object=const_cast<IPhysicsShellHolder*>(oxrmp_body_owner)->IObject();
        exact_list=object&&lo->OXRMP_ExactPreparedGuest(object);
    }
#endif
    return PreparedOnly()&&!oxrmp_initializing&&b_exist&&!oxrmp_frame_registered&&!b_processing&&!b_world_freezed&&
        prepared_world&&os&&lo&&m_object_space==os&&m_level_objects==lo&&exact_list&&m_steps_num==0&&m_steps_short_num==0&&
        m_freezed_objects.count()==0&&m_recently_disabled_objects.count()==0&&m_update_objects.count()==0&&
        m_freezed_update_objects.count()==0&&r_spatial.empty()&&m_commander&&m_commander->OXRMP_PreparedEmpty()&&
        Mesh.GetGeom()&&m_motion_ray&&ContactGroup&&ContactGroup->num==0&&ContactFeedBacks.OXRMP_PreparedEmpty()&&ContactEffectors.OXRMP_PreparedEmpty()&&
        !m_default_contact_shotmark&&!m_default_character_contact_shotmark&&!physics_step_time_callback;
}
bool CPHWorld::PreparedBodyExact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,const IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p)noexcept{
    return prepared_world&&exact_lights(*prepared_world)&&PreparedBodyStateExact(os,lo,body,owner,p);
}
bool CPHWorld::PreparedBodyStateExact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,const IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p)noexcept{
    if(!PreparedBodyCommon(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::held||!body||body!=oxrmp_body||!owner||
        owner!=oxrmp_body_owner||body->PhysicsRefObject()!=owner||!actual_asset_identity(*prepared_world)||
        !same_vector(p.foot,oxrmp_body_params.foot)||!same_vector(p.size,oxrmp_body_params.size)||!same_vector(p.restrictor_radii,oxrmp_body_params.restrictor_radii)||
        p.material!=oxrmp_body_params.material||p.mass!=oxrmp_body_params.mass||p.air_control!=oxrmp_body_params.air_control||
        p.collision_damage_squared!=oxrmp_body_params.collision_damage_squared||p.jump_speed!=oxrmp_body_params.jump_speed||
        p.restrictor_height!=oxrmp_body_params.restrictor_height||
        !body->b_exist||!body->is_active()||body->IsFreezed()||body->RestrictionType()!=rtActor||
        m_objects.count()!=1||*m_objects.begin()!=body||!one_body_index(*prepared_world,oxrmp_body)||
        !oxrmp_body->PreparedBodyGeoms(p)||!body->get_body()||body->get_body()->world!=body->DWorld()||
        body->Island().nb!=1||body->Island().nj!=0)return false;
    Fvector foot;body->GetPosition(foot);
    dMass mass;dBodyGetMass(body->get_body(),&mass);
    const auto* lv=dBodyGetLinearVel(body->get_body());const auto* av=dBodyGetAngularVel(body->get_body());
    return pose_near(foot,p.foot)&&std::abs(body->FootRadius()-std::min(p.size.x,p.size.z)*.5f)<=.0005f&&
        std::abs(mass.mass-p.mass)<=.0005f&&lv&&av&&lv[0]==0&&lv[1]==0&&lv[2]==0&&av[0]==0&&av[1]==0&&av[2]==0;
}
// Publication is the sole time the *old* normal tree image may differ
// because the exact owner has just moved/created/removed Scene render rows.
// All other native body/asset/list/physics invariants remain checked.
bool CPHWorld::PreparedSceneRowsRetirable(const CObjectSpace* os,const CObjectList* lo)noexcept{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    if(!lo||!oxrmp_body_owner||!PreparedBodyCommon(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::held||!oxrmp_body||
       oxrmp_body->PhysicsRefObject()!=oxrmp_body_owner||!oxrmp_body->b_exist||!oxrmp_body->is_active()||oxrmp_body->IsFreezed()||
       m_objects.count()!=1||*m_objects.begin()!=oxrmp_body||!one_body_index(*prepared_world,oxrmp_body))return false;
    const auto* actor=const_cast<IPhysicsShellHolder*>(oxrmp_body_owner)->IObject();
    return actor&&lo->OXRMP_ExactPreparedGuest(actor);
#else
    (void)os;(void)lo;return false;
#endif
}
bool CPHWorld::PreparedSceneRowsHeld(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return PreparedSceneRowsRetirable(os,lo)&&PreparedBodyStateExact(os,lo,oxrmp_body,oxrmp_body_owner,oxrmp_body_params);
}
bool oxrmp_publish_prepared_scene_rows(u64 serial,const CObjectSpace* os,const CObjectList* lo,const ISpatial* const* rows,std::size_t count)noexcept{
    namespace sr=oxrmp::guest_actor::scene_rows;
    if(!world_owner(serial,os,lo)||count>sr::max_rows||(count&&!rows)||!ph_world->PreparedSceneRowsHeld(os,lo))return false;
    try{
        std::vector<const ISpatial*> candidate;if(count)candidate.assign(rows,rows+count);
        if(!sr::normalize(candidate)||!exact_scene(*prepared_world,candidate))return false;
        prepared_world->scene_rows.swap(candidate);return true;
    }catch(...){return false;}
}
bool oxrmp_retire_prepared_scene_rows(u64 serial,const CObjectSpace* os,const CObjectList* lo)noexcept{
    // Receipt/asset/old light set may have withdrawn. After actual Scene
    // models were unregistered, only the exact live body/list and light-only
    // current normal index permit inverse; never dereference old row pointers.
    if(!world_owner(serial,os,lo)||!ph_world->PreparedSceneRowsRetirable(os,lo)||
       !normal_spatial(prepared_world->persistent,[](const ISpatial*)noexcept{return true;}))return false;
    prepared_world->scene_rows.clear();return true;
}
bool CPHWorld::PrepareBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    if(!PreparedEmpty(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::empty||oxrmp_body||!body||!owner||
       body->PhysicsRefObject()!=owner||body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->IsFreezed()||
       body->GetSpatialData().node_ptr||body->GetSpatialData().space!=&g_pGamePersistent->SpatialSpacePhysic||
       body->RestrictionType()!=rtActor||!actual_asset_identity(*prepared_world)||p.material>=prepared_world->material_count||
       !std::isfinite(p.mass)||p.mass<1.f||p.mass>500.f||!std::isfinite(p.air_control)||p.air_control<0||p.air_control>1||
       !std::isfinite(p.collision_damage_squared)||p.collision_damage_squared<0||p.collision_damage_squared>1||
       !std::isfinite(p.jump_speed)||p.jump_speed<.01f||p.jump_speed>20.f||
       !finite_vector(p.restrictor_radii)||p.restrictor_radii.x<.01f||p.restrictor_radii.x>3.f||
       p.restrictor_radii.y<.01f||p.restrictor_radii.y>3.f||p.restrictor_radii.z<.01f||p.restrictor_radii.z>3.f||
       p.restrictor_height!=0.f||!body_clearance(*prepared_world,p.foot,p.size))return false;
    auto* a=body->CastActorCharacter();if(!a||!a->prepared_single_mode())return false;
    oxrmp_body=a;oxrmp_body_owner=owner;oxrmp_body_params=p;oxrmp_body_phase=PreparedBodyPhase::adding;
    dVector3 size={p.size.x,p.size.y,p.size.z};
    bool created=false;
    try{created=a->CreatePreparedBody(size,p);}catch(...){std::abort();}
    if(!created){
        oxrmp_body=nullptr;oxrmp_body_owner=nullptr;oxrmp_body_params={};oxrmp_body_phase=PreparedBodyPhase::empty;
        if(!PreparedEmpty(os,lo)||body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->GetSpatialData().node_ptr)std::abort();
        return false;
    }
    oxrmp_body_phase=PreparedBodyPhase::held;
    if(PreparedBodyExact(os,lo,body,owner,p))return true;
    if(!DestroyPreparedBody(os,lo,body,owner))std::abort();
    return false;
}
bool CPHWorld::DestroyPreparedBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,const IPhysicsShellHolder* owner)noexcept{
    // Do not require fresh host/asset receipt to retire our genuine exact body.
    // No frozen/processing or foreign/native list is ever touched.
    // A registered quarantine's exact map row must be removed BEFORE
    // destroying its physical body, not discovered after native mutation.
    if(!lo||!lo->OXRMP_EmptyRegistration()||!prepared_world||!prepared_world->scene_rows.empty()||
       !normal_spatial(prepared_world->persistent,[](const ISpatial*)noexcept{return true;})||!PreparedBodyCommon(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::held||!body||body!=oxrmp_body||!owner||
       owner!=oxrmp_body_owner||body->PhysicsRefObject()!=owner||!body->b_exist||!body->is_active()||body->IsFreezed()||
       m_objects.count()!=1||*m_objects.begin()!=body||!one_body_index(*prepared_world,oxrmp_body))return false;
    oxrmp_body_phase=PreparedBodyPhase::removing;
    body->Destroy(); // true native restrictors/space/island/body, no generic CActor::net_Destroy
    oxrmp_body=nullptr;oxrmp_body_owner=nullptr;oxrmp_body_params={};oxrmp_body_phase=PreparedBodyPhase::empty;
    return !body->b_exist&&!body->get_body()&&!body->dSpace()&&!body->is_active()&&!body->GetSpatialData().node_ptr&&
        body->Island().nb==0&&body->Island().nj==0&&PreparedRetirable(os,lo);
}
bool oxrmp_prepared_body_clearance(u64 serial,const CObjectSpace* os,const CObjectList* lo,const Fvector& foot,const Fvector& size){
    return oxrmp_prepared_world_exact(serial,os,lo)&&body_clearance(*prepared_world,foot,size);
}
bool oxrmp_prepare_physics_body(u64 serial,const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    return oxrmp_prepared_world_exact(serial,os,lo)&&ph_world->PrepareBody(os,lo,body,owner,p);
}
bool oxrmp_prepared_body_exact(u64 serial,const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,const IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p)noexcept{
    return world_owner(serial,os,lo)&&ph_world->PreparedBodyExact(os,lo,body,owner,p);
}
bool oxrmp_destroy_prepared_body(u64 serial,const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,const IPhysicsShellHolder* owner)noexcept{
    return world_owner(serial,os,lo)&&ph_world->DestroyPreparedBody(os,lo,body,owner);
}

#include "oxrmp_prepared_body_refresh.inc"

#include "oxrmp_solved_body_refresh.inc"

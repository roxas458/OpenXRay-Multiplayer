// Actual ordinary native host physics owner. This is not a PreparedOnly
// world and we never manually invoke a solver frame. The first bootstrap
// body participates in real stock static collision/ODE solver ticks. Dynamic
// pair callbacks/island merge remain excluded until a later admitted role.
#include "PHActorCharacter.h"
#include "IPhysicsShellHolder.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/xr_object.h"
#include "xrEngine/IGame_Persistent.h"
#include <algorithm>
#include "native_host_foot_path.hpp"
namespace {
struct HostFootPath {
    CPHWorld* world{};CPHActorCharacter* body{};Fvector last{};
    u64 step{},started{};double distance{};bool valid{};
};
HostFootPath oxrmp_host_path;
bool path_foot_equal(const Fvector& a,const Fvector& b)noexcept{return a.x==b.x&&a.y==b.y&&a.z==b.z;}
}
// Measurement brackets a real full ordinary solver tick. Any displacement
// outside those brackets (even while asleep) invalidates the path until the
// native body is destroyed. No velocity integration or remote pose involved.
static void oxrmp_host_path_tick(CPHWorld* world,CPHActorCharacter* body,u64 step,bool finished)noexcept{
    auto& p=oxrmp_host_path;
    if(!p.valid||p.world!=world||p.body!=body)return;
    Fvector actual;body->GetPosition(actual);
    if(!finite_vector(actual)||!step||step<=p.step||
       (!finished&&(p.started||!path_foot_equal(actual,p.last)))||(finished&&p.started!=step)){p.valid=false;return;}
    if(!finished){p.started=step;return;}
    const double x=double(actual.x)-p.last.x,y=double(actual.y)-p.last.y,z=double(actual.z)-p.last.z;
    p.distance+=std::sqrt(x*x+y*y+z*z);
    p.valid=std::isfinite(p.distance)&&p.distance<=1.e12;p.step=step;p.started=0;p.last=actual;
}
bool oxrmp_read_host_foot_path(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64 step,double& distance)noexcept{
    auto& p=oxrmp_host_path;u64 current{};
    if(!ph_world||!body||!ph_world->HostBodyExact(os,lo,body,owner,current)||!step||current!=step||
       p.world!=ph_world||p.body!=body||p.started||!p.valid||p.step!=step)return false;
    Fvector foot;body->GetPosition(foot);
    if(!path_foot_equal(foot,p.last)){p.valid=false;return false;}
    distance=p.distance;return true;
}
// The stock process owns one ordinary PHWorld. The host frame is strictly
// non-MT; local evidence is reset at both creation and inverse. No stock
// class layout change, and no contact/triangle pointers survive a step.
namespace {
thread_local OXRMPHostStaticImpact oxrmp_impact{};
thread_local u64 oxrmp_impact_birth{};
thread_local dBodyID oxrmp_impact_ode{};
}
bool CPHWorld::HostBodyWorldExact(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return OXRMP_HostResourcesExact(os,lo)&&!oxrmp_frame_mt&&
        oxrmp_frame_thread==std::this_thread::get_id()&&Mesh.GetGeom()&&m_motion_ray&&g_pGamePersistent;
}
bool CPHWorld::HostBodyAdding(const CPHObject* body)noexcept{
    return HostBodyWorldExact(m_object_space,m_level_objects)&&oxrmp_host_body_phase==HostBodyPhase::adding&&
        body&&body==oxrmp_host_body;
}
bool CPHWorld::HostBootstrapPairDenied(const CPHObject* a,const CPHObject* b)const noexcept{
    // Covers ordinary broadphase and motion rays at shared NearCallback,
    // before object callbacks, dynamic contact creation and island merge.
    return oxrmp_host_body && oxrmp_host_body_phase!=HostBodyPhase::empty&&
        (a==oxrmp_host_body||b==oxrmp_host_body);
}
bool CPHWorld::HostBodyExact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64& step)noexcept{
    step=0;
    if(!HostBodyWorldExact(os,lo)||oxrmp_host_body_phase!=HostBodyPhase::held||!body||body!=oxrmp_host_body||
       !owner||owner!=oxrmp_host_body_owner||body->PhysicsRefObject()!=owner||!owner->IsActor()||!owner->IObject()||
       !lo->OXRMP_ExactHostParticipant(owner->IObject())||lo->net_Find(owner->IObject()->ID())||
       !body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||body->RestrictionType()!=rtActor||
       body->CastActorCharacter()!=oxrmp_host_body||!oxrmp_host_body->prepared_single_mode()||dSpaceGetNumGeoms(body->dSpace())!=7||
       !oxrmp_host_body->PreparedBodyGeoms(oxrmp_host_body_params))return false;
    const auto& d=body->GetSpatialData();
    if(d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||
       (d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    if(active!=(body->is_active()?1u:0u)||(!active&&body->IsEnabled()))return false;
    step=m_steps_num;return true;
}
bool CPHWorld::PrepareHostBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    // Production path never permits a renderer-less/incomplete actor. The
    // private core is accessible only by the separately built cold stock
    // physics fixture friend (no production caller or alternate Ready path).
    if(!owner||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())return false;
    return PrepareHostBodyCore(os,lo,body,owner,p);
}
bool CPHWorld::PrepareHostBodyCore(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    if(!HostBodyWorldExact(os,lo)||oxrmp_host_body||oxrmp_host_body_phase!=HostBodyPhase::empty||!body||!owner||
       body->PhysicsRefObject()!=owner||!owner->IsActor()||!owner->IObject()||
       !lo->OXRMP_ExactHostParticipant(owner->IObject())||lo->net_Find(owner->IObject()->ID())||body->b_exist||body->get_body()||
       body->dSpace()||body->is_active()||body->IsFreezed()||body->GetSpatialData().node_ptr||
       body->GetSpatialData().space!=&g_pGamePersistent->SpatialSpacePhysic||body->RestrictionType()!=rtActor||!finite_vector(p.foot)||
       !finite_vector(p.size)||!std::isfinite(p.mass)||p.mass<1.f||p.mass>500.f||!std::isfinite(p.air_control)||p.air_control<0||p.air_control>1||
       !std::isfinite(p.collision_damage_squared)||p.collision_damage_squared<0||p.collision_damage_squared>1||
       !std::isfinite(p.jump_speed)||p.jump_speed<.01f||p.jump_speed>20.f||
       !finite_vector(p.restrictor_radii)||p.restrictor_radii.x<.01f||p.restrictor_radii.x>3.f||
       p.restrictor_radii.y<.01f||p.restrictor_radii.y>3.f||p.restrictor_radii.z<.01f||p.restrictor_radii.z>3.f)return false;
    auto* a=body->CastActorCharacter();if(!a||!a->prepared_single_mode())return false;
    // Reuse only the pure pinned CDB standing-volume/floor proof, populated
    // from the exact actually running host assets. Never install or relabel
    // the global PreparedOnly world or require its empty scene/solver.
    const auto* model=const_cast<CObjectSpace*>(os)->GetStaticModel();if(!model)return false;
    PreparedWorldCapture geometry{};geometry.space=const_cast<CObjectSpace*>(os);geometry.objects=const_cast<CObjectList*>(lo);
    geometry.triangles=model->get_tris();geometry.vertices=model->get_verts();geometry.triangle_count=model->get_tris_count();geometry.vertex_count=model->get_verts_count();
    geometry.bounds=os->GetBoundingVolume();geometry.material_count=GMLib.CountMaterial();
    if(!geometry.triangles||!geometry.vertices||!geometry.triangle_count||!geometry.vertex_count||!finite_bounds(geometry.bounds)||
       !geometry.material_count||p.material>=geometry.material_count||!GMLib.GetMaterialByIdx(p.material)||!body_clearance(geometry,p.foot,p.size))return false;
    // Exact current native broadphase, using actual configured standing size.
    // Deny even a conservative overlap during bootstrap, never relocate or
    // sweep a new body through an ordinary host actor/NPC/door.
    Fvector half,center;half.mul(p.size,.5f);center.set(p.foot);center.y+=half.y;
    xr_vector<ISpatial*> nearby;g_pGamePersistent->SpatialSpacePhysic.q_box(nearby,0,STYPE_PHYSIC,center,half);
    if(!nearby.empty())return false;
    oxrmp_host_body=a;oxrmp_host_body_owner=owner;oxrmp_host_body_birth_step=m_steps_num;oxrmp_host_body_params=p;oxrmp_host_body_phase=HostBodyPhase::adding;
    dVector3 size={p.size.x,p.size.y,p.size.z};bool created=false;
    try{created=a->CreatePreparedBody(size,p);}catch(...){std::abort();}
    if(!created){
        oxrmp_host_body=nullptr;oxrmp_host_body_owner=nullptr;oxrmp_host_body_birth_step=0;oxrmp_host_body_params={};oxrmp_host_body_phase=HostBodyPhase::empty;
        if(body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->GetSpatialData().node_ptr)std::abort();
        return false;
    }
    oxrmp_impact={};oxrmp_impact_ode=nullptr;oxrmp_impact_birth=0;
    oxrmp_host_body_phase=HostBodyPhase::held;u64 step{};
    if(HostBodyExact(os,lo,body,owner,step)&&step==oxrmp_host_body_birth_step&&a->PreparedBodyGeoms(p)){
        Fvector actual;body->GetPosition(actual);if(pose_near(actual,p.foot)){
            oxrmp_host_path={this,a,actual,step,0,0.,true};return true;
        }
    }
    if(!DestroyHostBody(os,lo,body,owner))std::abort();
    return false;
}
bool CPHWorld::ReadHostBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,OXRMPHostBodySample& sample)noexcept{
    u64 step{};if(!HostBodyExact(os,lo,body,owner,step)||m_steps_num<=oxrmp_host_body_birth_step)return false;
    const auto* pos=dBodyGetPosition(body->get_body());const auto* vel=dBodyGetLinearVel(body->get_body());if(!pos||!vel)return false;
    Fvector foot,velocity;foot.set(pos[0],pos[1]-body->FootRadius(),pos[2]);velocity.set(vel[0],vel[1],vel[2]);
    const auto& bounds=os->GetBoundingVolume();if(!finite_vector(foot)||!finite_vector(velocity)||!finite_bounds(bounds)||
        foot.x<bounds.vMin.x||foot.y<bounds.vMin.y||foot.z<bounds.vMin.z||foot.x>bounds.vMax.x||foot.y>bounds.vMax.y||foot.z>bounds.vMax.z||
        velocity.square_magnitude()>40000.f)return false;
    Fvector actual;body->GetPosition(actual);if(!pose_near(actual,foot))return false;
    sample={actual,velocity,step};return true; // actual stock ODE step, not a local fake counter
}
bool CPHWorld::DestroyHostBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner)noexcept{
    u64 unused{};if(!HostBodyExact(os,lo,body,owner,unused))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    ClearHostPrimaryPair(); // retire native collision counterpart before any body/ODE unlink
#endif
    oxrmp_host_path={}; // inverse before the body is removed or pointers can be reused
    oxrmp_impact={};oxrmp_impact_ode=nullptr;oxrmp_impact_birth=0;
    oxrmp_host_body_phase=HostBodyPhase::removing;
    body->remove_from_recently_deactivated();body->Destroy();
    unsigned found=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++found;
    if(found||body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->GetSpatialData().node_ptr||
        body->Island().nb||body->Island().nj)return false;
    oxrmp_host_body=nullptr;oxrmp_host_body_owner=nullptr;oxrmp_host_body_birth_step=0;oxrmp_host_body_params={};oxrmp_host_body_phase=HostBodyPhase::empty;
    return true;
}
bool oxrmp_prepare_host_participant_body(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& params){
    return ph_world&&ph_world->PrepareHostBody(os,lo,body,owner,params);
}
bool oxrmp_host_participant_body_exact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64& step)noexcept{
    return ph_world&&ph_world->HostBodyExact(os,lo,body,owner,step);
}
bool oxrmp_read_host_participant_body(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,OXRMPHostBodySample& sample)noexcept{
    return ph_world&&ph_world->ReadHostBody(os,lo,body,owner,sample);
}
bool oxrmp_destroy_host_participant_body(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner)noexcept{
    return ph_world&&ph_world->DestroyHostBody(os,lo,body,owner);
}

// Only called at the exact stock maximum-selection point. Invalidate an
// older static maximum if a dynamic/unsupported contact supersedes it.
void CPHWorld::NoteHostContact(CPHCharacter* who,const dContact* c,SGameMtl* m,bool first,float speed) noexcept{
    auto* a=oxrmp_host_body;if(!a||who!=a)return;
    oxrmp_impact={};oxrmp_impact_ode=nullptr;oxrmp_impact_birth=0;
    if(!b_processing||IsFreezed()||oxrmp_host_body_phase!=HostBodyPhase::held||std::this_thread::get_id()!=oxrmp_frame_thread||
       !c||!m||!m_steps_num||m_steps_num<=oxrmp_host_body_birth_step||!std::isfinite(speed)||speed<=0.f||
       m->Flags.test(SGameMtl::flPassable|SGameMtl::flInjurious))return;
    const auto primary=first?c->geom.g1:c->geom.g2,other=first?c->geom.g2:c->geom.g1;
    if(!primary||!other||other!=Mesh.GetGeom()||dGeomGetBody(other)||!a->get_body()||dGeomGetBody(primary)!=a->get_body()||
       (primary!=a->m_wheel&&primary!=a->m_cap_transform&&primary!=a->m_shell_transform&&primary!=a->m_hat_transform))return;
    const auto idx=GMLib.GetMaterialIdx(m->GetID());
    if(idx>=GMLib.CountMaterial()||GMLib.GetMaterialByIdx(idx)!=m)return;
    Fvector normal;normal.set(c->geom.normal[0],c->geom.normal[1],c->geom.normal[2]);if(!first)normal.mul(-1.f);
    if(!finite_vector(normal)||std::abs(normal.square_magnitude()-1.f)>.02f)return;
    oxrmp_impact={m_steps_num,idx,speed,normal};oxrmp_impact_ode=a->get_body();oxrmp_impact_birth=a->m_creation_step;
}
bool CPHWorld::TakeHostContact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    u64 after,u64 through,OXRMPHostStaticImpact& out)noexcept{
    u64 current{};if(!HostBodyExact(os,lo,body,owner,current)||current!=through||!oxrmp_host_body)return false;
    // Destructive stock read, including unsupported/no-ACK steps: an old
    // impact must never be banked and applied after a role is granted.
    const auto saved=oxrmp_impact;const auto ode=oxrmp_impact_ode;const auto birth=oxrmp_impact_birth;
    oxrmp_impact={};oxrmp_impact_ode=nullptr;oxrmp_impact_birth=0;
    auto* info=body->CollisionDamageInfo();if(!info)return false;
    const auto stock=info->ContactVelocity();
    if(!saved.step||saved.step<=after||saved.step>through||birth!=body->m_creation_step||ode!=body->get_body()||
       !std::isfinite(stock)||stock!=saved.speed||saved.material>=GMLib.CountMaterial()||info->HitCallback())return false;
    const auto last=body->LastMaterialIDX();
    // Stock single-player DefineCollisionHitType uses the LAST foot material.
    // Unknown/injurious is not known to be an ordinary physical strike.
    if(last>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(last)||GMLib.GetMaterialByIdx(last)->Flags.test(SGameMtl::flInjurious))return false;
    out=saved;return true;
}
bool oxrmp_take_host_static_impact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    u64 after,u64 through,OXRMPHostStaticImpact& out)noexcept{
    return ph_world&&ph_world->TakeHostContact(os,lo,body,owner,after,through,out);
}

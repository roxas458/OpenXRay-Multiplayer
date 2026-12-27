// Actual ordinary native host physics owners. This is not a PreparedOnly
// world and we never manually invoke a solver frame. The bootstrap
// bodies participate in real stock static collision/ODE solver ticks. Dynamic
// callbacks and unproven pair admission remain excluded; independent exact
// contact-only witnesses are required even after registration.
#include "PHActorCharacter.h"
#include "IPhysicsShellHolder.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/xr_object.h"
#include "xrEngine/IGame_Persistent.h"
#include <algorithm>
#include "native_host_foot_path.hpp"
namespace {
bool path_foot_equal(const Fvector& a,const Fvector& b)noexcept{return a.x==b.x&&a.y==b.y&&a.z==b.z;}
}
const CPHWorld::HostBodyRow* CPHWorld::FindHostBody(const CPHObject* body)const noexcept{
    if(!body)return nullptr;
    for(const auto& row:oxrmp_host_bodies)if(row.phase!=HostBodyPhase::empty&&row.body==body)return &row;
    return nullptr;
}
CPHWorld::HostBodyRow* CPHWorld::FindHostBody(const CPHObject* body)noexcept{
    return const_cast<HostBodyRow*>(static_cast<const CPHWorld*>(this)->FindHostBody(body));
}
// Measurement brackets real full ordinary solver ticks, independently for
// each held native body. Out-of-band displacement invalidates only its path.
void CPHWorld::HostBodyPathTick(bool finished)noexcept{
    if(oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())return;
    const auto step=m_steps_num;
    for(auto& row:oxrmp_host_bodies){
        auto& p=row.path;
        if(!p.valid||row.phase!=HostBodyPhase::held)continue;
        if(!HostBodyCurrent(row)){p.valid=false;continue;}
        Fvector actual;row.body->GetPosition(actual);
        if(!finite_vector(actual)||!step||step<=p.step||
           (!finished&&(p.started||!path_foot_equal(actual,p.last)))||(finished&&p.started!=step)){p.valid=false;continue;}
        if(!finished){p.started=step;continue;}
        const double x=double(actual.x)-p.last.x,y=double(actual.y)-p.last.y,z=double(actual.z)-p.last.z;
        p.distance+=std::sqrt(x*x+y*y+z*z);
        p.valid=std::isfinite(p.distance)&&p.distance<=1.e12;p.step=step;p.started=0;p.last=actual;
    }
}
bool CPHWorld::ReadHostFootPath(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64 step,double& distance)noexcept{
    u64 current{};if(!HostBodyExact(os,lo,body,owner,current)||!step||step!=current)return false;
    auto* row=FindHostBody(body);if(!row)return false;
    auto& p=row->path;
    if(p.started||!p.valid||p.step!=step)return false;
    Fvector foot;body->GetPosition(foot);
    if(!path_foot_equal(foot,p.last)){p.valid=false;return false;}
    distance=p.distance;return true;
}
bool oxrmp_read_host_foot_path(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64 step,double& distance)noexcept{
    return ph_world&&ph_world->ReadHostFootPath(os,lo,body,owner,step,distance);
}
bool CPHWorld::HostBodyWorldExact(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return OXRMP_HostResourcesExact(os,lo)&&!oxrmp_frame_mt&&
        oxrmp_frame_thread==std::this_thread::get_id()&&Mesh.GetGeom()&&m_motion_ray&&g_pGamePersistent;
}
bool CPHWorld::HostBodyAdding(const CPHObject* body)noexcept{
    if(!HostBodyWorldExact(m_object_space,m_level_objects))return false;
    const auto* row=FindHostBody(body);return row&&row->phase==HostBodyPhase::adding;
}
void CPHWorld::GuardHostBodyDestroy(const CPHObject* body)noexcept{
    // Ordinary stock teardown is unchanged. An unexpected protected teardown
    // must not leave a dangling held body/ODE/contact receipt in this world.
    const auto* row=FindHostBody(body);
    if(row&&(oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id()||row->phase==HostBodyPhase::held))std::abort();
}
bool CPHWorld::HostBootstrapPairDenied(const CPHObject* a,const CPHObject* b)const noexcept{
    // Ordinary broadphase and motion rays at shared NearCallback, before
    // object callbacks, dynamic contact creation and island merge.
    return FindHostBody(a)||FindHostBody(b);
}
bool CPHWorld::HostBodyCurrent(const HostBodyRow& row)noexcept{
    auto* body=row.body;auto* owner=row.owner;
    if(row.phase!=HostBodyPhase::held||!body||!owner||!row.object||row.id==u16(-1)||!m_level_objects||!g_pGamePersistent||
       !m_level_objects->OXRMP_ExactHostParticipant(row.object)||row.object->ID()!=row.id||m_level_objects->net_Find(row.id)||
       owner->IObject()!=row.object||body->PhysicsRefObject()!=owner||!owner->IsActor()||!body->b_exist||!body->get_body()||
       row.ode!=body->get_body()||row.creation!=body->m_creation_step||!body->dSpace()||row.space!=body->dSpace()||body->IsFreezed()||body->RestrictionType()!=rtActor||
       body->CastActorCharacter()!=body||!body->prepared_single_mode()||dSpaceGetNumGeoms(body->dSpace())!=7||
       !body->PreparedBodyGeoms(row.params))return false;
    const auto& d=body->GetSpatialData();
    if(d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||
       (d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    return active==(body->is_active()?1u:0u)&&(active||!body->IsEnabled());
}
bool CPHWorld::HostBodyExact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64& step)noexcept{
    step=0;if(!HostBodyWorldExact(os,lo))return false;
    const auto* row=FindHostBody(body);if(!row||row->owner!=owner||!HostBodyCurrent(*row))return false;
    step=m_steps_num;return true;
}
bool CPHWorld::PrepareHostBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    // Production path never permits a renderer-less/incomplete actor. The
    // private core is accessible only by the separately built cold stock
    // physics fixture friend (no production caller or alternate Ready path).
    if(!owner||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())return false;
    return PrepareHostBodyCore(os,lo,body,owner,p);
}
CPHWorld::HostBodyRow* CPHWorld::PreflightHostBodyCore(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    if(!HostBodyWorldExact(os,lo)||!body||!owner||
       body->PhysicsRefObject()!=owner||!owner->IsActor()||!owner->IObject()||
       !lo->OXRMP_ExactHostParticipant(owner->IObject())||lo->net_Find(owner->IObject()->ID())||body->b_exist||body->get_body()||
       body->dSpace()||body->is_active()||body->IsFreezed()||body->GetSpatialData().node_ptr||
       body->GetSpatialData().space!=&g_pGamePersistent->SpatialSpacePhysic||body->RestrictionType()!=rtActor||!finite_vector(p.foot)||
       !finite_vector(p.size)||!std::isfinite(p.mass)||p.mass<1.f||p.mass>500.f||!std::isfinite(p.air_control)||p.air_control<0||p.air_control>1||
       !std::isfinite(p.collision_damage_squared)||p.collision_damage_squared<0||p.collision_damage_squared>1||
       !std::isfinite(p.jump_speed)||p.jump_speed<.01f||p.jump_speed>20.f||
       !finite_vector(p.restrictor_radii)||p.restrictor_radii.x<.01f||p.restrictor_radii.x>3.f||
       p.restrictor_radii.y<.01f||p.restrictor_radii.y>3.f||p.restrictor_radii.z<.01f||p.restrictor_radii.z>3.f)return nullptr;
    auto* a=body->CastActorCharacter();if(!a||!a->prepared_single_mode())return nullptr;
    auto* object=owner->IObject();if(!object||object->ID()==0||object->ID()==u16(-1))return nullptr;
    HostBodyRow* row=nullptr;
    for(auto& prior:oxrmp_host_bodies){
        if(prior.phase==HostBodyPhase::empty){if(!row)row=&prior;continue;}
        if(prior.body==body||prior.owner==owner||prior.object==object||prior.id==object->ID()||!HostBodyCurrent(prior))return nullptr;
    }
    if(!row)return nullptr;
    // Reuse only the pure pinned CDB standing-volume/floor proof, populated
    // from the exact actually running host assets. Never install or relabel
    // the global PreparedOnly world or require its empty scene/solver.
    const auto* model=const_cast<CObjectSpace*>(os)->GetStaticModel();if(!model)return nullptr;
    PreparedWorldCapture geometry{};geometry.space=const_cast<CObjectSpace*>(os);geometry.objects=const_cast<CObjectList*>(lo);
    geometry.triangles=model->get_tris();geometry.vertices=model->get_verts();geometry.triangle_count=model->get_tris_count();geometry.vertex_count=model->get_verts_count();
    geometry.bounds=os->GetBoundingVolume();geometry.material_count=GMLib.CountMaterial();
    if(!geometry.triangles||!geometry.vertices||!geometry.triangle_count||!geometry.vertex_count||!finite_bounds(geometry.bounds)||
       !geometry.material_count||p.material>=geometry.material_count||!GMLib.GetMaterialByIdx(p.material)||!body_clearance(geometry,p.foot,p.size))return nullptr;
    // Exact current native broadphase, using actual configured standing size.
    // Deny even a conservative overlap during bootstrap, never relocate or
    // sweep a new body through an ordinary host actor/NPC/door.
    Fvector half,center;half.mul(p.size,.5f);center.set(p.foot);center.y+=half.y;
    xr_vector<ISpatial*> nearby;g_pGamePersistent->SpatialSpacePhysic.q_box(nearby,0,STYPE_PHYSIC,center,half);
    if(!nearby.empty())return nullptr;
    return row;
}
bool CPHWorld::PrepareHostBodyCore(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,const OXRMPPreparedBodyParams& p){
    // Repeat the exact prospective physical test immediately before taking
    // a slot or creating any ODE geometry; a prior read is not permission.
    auto* row=PreflightHostBodyCore(os,lo,body,owner,p);if(!row)return false;
    auto* a=body->CastActorCharacter();auto* object=owner->IObject();
    row->body=a;row->owner=owner;row->object=object;row->id=object->ID();row->birth=m_steps_num;
    row->params=p;row->phase=HostBodyPhase::adding;
    dVector3 size={p.size.x,p.size.y,p.size.z};bool created=false;
    try{created=a->CreatePreparedBody(size,p);}catch(...){std::abort();}
    if(!created){
        *row={};
        if(body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->GetSpatialData().node_ptr)std::abort();
        return false;
    }
    row->ode=a->get_body();row->space=a->dSpace();row->creation=a->m_creation_step;
    for(const auto& prior:oxrmp_host_bodies)if(&prior!=row&&prior.phase!=HostBodyPhase::empty&&(prior.ode==row->ode||prior.space==row->space))std::abort();
    row->phase=HostBodyPhase::held;u64 step{};
    if(HostBodyExact(os,lo,body,owner,step)&&step==row->birth&&a->PreparedBodyGeoms(p)){
        Fvector actual;body->GetPosition(actual);if(pose_near(actual,p.foot)){
            row->path={actual,step,0,0.,true};return true;
        }
    }
    if(!DestroyHostBody(os,lo,body,owner))std::abort();
    return false;
}
bool CPHWorld::ReadHostBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,OXRMPHostBodySample& sample)noexcept{
    u64 step{};if(!HostBodyExact(os,lo,body,owner,step))return false;
    const auto* row=FindHostBody(body);if(!row||m_steps_num<=row->birth)return false;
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
    auto* row=FindHostBody(body);if(!row)return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    ClearHostPrimaryPair(*row); // retire only this body's collision counterpart before any ODE unlink
#endif
    row->path={}; // inverse before native pointers can be reused
    row->impact={};row->impact_ode=nullptr;row->impact_birth=0;
    row->phase=HostBodyPhase::removing;
    body->remove_from_recently_deactivated();body->Destroy();
    unsigned found=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++found;
    if(found||body->b_exist||body->get_body()||body->dSpace()||body->is_active()||body->GetSpatialData().node_ptr||
        body->Island().nb||body->Island().nj)return false;
    *row={};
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
    if(oxrmp_frame_mt||std::this_thread::get_id()!=oxrmp_frame_thread)return;
    auto* row=FindHostBody(who);if(!row||row->phase!=HostBodyPhase::held)return;
    auto* a=row->body;if(!a||row->ode!=a->get_body()||row->creation!=a->m_creation_step)return;
    row->impact={};row->impact_ode=nullptr;row->impact_birth=0;
    if(!b_processing||IsFreezed()||
       !c||!m||!m_steps_num||m_steps_num<=row->birth||!std::isfinite(speed)||speed<=0.f||
       m->Flags.test(SGameMtl::flPassable|SGameMtl::flInjurious))return;
    const auto primary=first?c->geom.g1:c->geom.g2,other=first?c->geom.g2:c->geom.g1;
    if(!primary||!other||other!=Mesh.GetGeom()||dGeomGetBody(other)||!a->get_body()||dGeomGetBody(primary)!=a->get_body()||
       (primary!=a->m_wheel&&primary!=a->m_cap_transform&&primary!=a->m_shell_transform&&primary!=a->m_hat_transform))return;
    const auto idx=GMLib.GetMaterialIdx(m->GetID());
    if(idx>=GMLib.CountMaterial()||GMLib.GetMaterialByIdx(idx)!=m)return;
    Fvector normal;normal.set(c->geom.normal[0],c->geom.normal[1],c->geom.normal[2]);if(!first)normal.mul(-1.f);
    if(!finite_vector(normal)||std::abs(normal.square_magnitude()-1.f)>.02f)return;
    row->impact={m_steps_num,idx,speed,normal};row->impact_ode=a->get_body();row->impact_birth=a->m_creation_step;
}
bool CPHWorld::TakeHostContact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    u64 after,u64 through,OXRMPHostStaticImpact& out)noexcept{
    u64 current{};if(!HostBodyExact(os,lo,body,owner,current)||current!=through)return false;
    auto* row=FindHostBody(body);if(!row||row->ode!=body->get_body())return false;
    // Destructive stock read, including unsupported/no-ACK steps: an old
    // impact must never be banked and applied after a role is granted.
    const auto saved=row->impact;const auto ode=row->impact_ode;const auto birth=row->impact_birth;
    row->impact={};row->impact_ode=nullptr;row->impact_birth=0;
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

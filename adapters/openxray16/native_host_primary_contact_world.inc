// Exact optional native character contact-only pair. No network or Ready
// transition; stock actor0 or explicitly observed nearby host-native creatures.
#include "PHActorCharacter.h"
#include "PHAICharacter.h"
#include "xrServerEntities/clsid_game.h"
#include "IPhysicsShellHolder.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/xr_object.h"
#include "xrEngine/IGame_Persistent.h"
#include <algorithm>
#include <cmath>
bool CPHWorld::HostPrimaryBodyCurrent(CPHActorCharacter* body,IPhysicsShellHolder* owner,bool managed,bool cold)noexcept{
    if(!body||!owner||!m_level_objects||!g_pGamePersistent||body->PhysicsRefObject()!=owner||!owner->IsActor())return false;
    auto* object=owner->IObject();if(!object||owner->ObjectPPhysicsShell()||object->getDestroy())return false;
    if(managed){
        if(body!=oxrmp_host_body||owner!=oxrmp_host_body_owner||!m_level_objects->OXRMP_ExactHostParticipant(object)||
           m_level_objects->net_Find(object->ID())||!body->PreparedBodyGeoms(oxrmp_host_body_params))return false;
    }else if(object->ID()!=0||m_level_objects->net_Find(0)!=object||m_level_objects->OXRMP_IsHostParticipant(object)||(!cold&&!object->getReady()))return false;
    if(cold){if(object->Visual()||owner->ObjectCollisionModel())return false;}
    else if(!object->Visual()||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())return false;
    if(!body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||body->RestrictionType()!=rtActor||!body->prepared_single_mode())return false;
    const auto& d=body->GetSpatialData();
    if(d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||(d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    return active==(body->is_active()?1u:0u)&&(active||!body->IsEnabled());
}
bool CPHWorld::ArmHostPrimaryPairCore(CPHCharacter* other,IPhysicsShellHolder* owner,bool cold)noexcept{
    u64 step{};if(oxrmp_host_contact.body||oxrmp_step_colliding||oxrmp_current_primary_contact||!HostBodyExact(m_object_space,m_level_objects,oxrmp_host_body,oxrmp_host_body_owner,step)||
       !other||!owner||other==oxrmp_host_body||owner==oxrmp_host_body_owner||!m_level_objects->net_Find(0))return false;
    // Resolve the actual ordinary map row first. No participant-supplied ID
    // or synthetic native story actor may choose a collision counterpart.
    auto* current=m_level_objects->net_Find(0);auto* body=other->CastActorCharacter();
    if(!body||body->PhysicsRefObject()!=owner||owner->IObject()!=current||!HostPrimaryBodyCurrent(oxrmp_host_body,oxrmp_host_body_owner,true,cold)||
       !HostPrimaryBodyCurrent(body,owner,false,cold))return false;
    auto& p=oxrmp_host_contact;p={};p.id=0;p.object=current;p.owner=owner;p.body=body;p.ode=body->get_body();p.creation=body->m_creation_step;p.cold=cold;
    // Stock ObjectKinematics asserts Visual() in a renderer-less actor.
    // Cold core explicitly holds model-less rows and never invokes it.
    if(!cold){p.story_form=owner->ObjectCollisionModel();p.story_skin=owner->ObjectKinematics();
        p.managed_form=oxrmp_host_body_owner->ObjectCollisionModel();p.managed_skin=oxrmp_host_body_owner->ObjectKinematics();}
    return true;
}
bool CPHWorld::ArmHostPrimaryPair(CPHCharacter* other,IPhysicsShellHolder* owner)noexcept{return ArmHostPrimaryPairCore(other,owner,false);}
void CPHWorld::ClearHostPrimaryPair()noexcept{
    if(oxrmp_step_colliding||oxrmp_current_primary_contact||(oxrmp_host_contact.body&&oxrmp_frame_thread!=std::this_thread::get_id()))std::abort();
    ClearHostStalkerContacts();
    oxrmp_host_contact={}; // never dereference a potentially retired counterpart
}
bool CPHWorld::HostPrimaryPairResourcesCurrent()noexcept{
    const auto& p=oxrmp_host_contact;
    if(p.cold)return !p.story_form&&!p.story_skin&&!p.managed_form&&!p.managed_skin; // structural body proof just checked model-less rows
    return p.owner&&oxrmp_host_body_owner&&p.owner->ObjectCollisionModel()==p.story_form&&p.owner->ObjectKinematics()==p.story_skin&&
        oxrmp_host_body_owner->ObjectCollisionModel()==p.managed_form&&oxrmp_host_body_owner->ObjectKinematics()==p.managed_skin;
}
// The exact ordinary living supported creatures are supplied by the xrGame host owner
// frame after ALife/CSE proof. Physics never creates/registers an NPC, and
// the existing explicit actor0 pair is independent of this short-lived census.
void CPHWorld::ClearHostStalkerContacts()noexcept{
    if(oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())return;
    if(oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_other)std::abort();
    for(auto& row:oxrmp_host_stalkers)row={};
    oxrmp_host_stalker_frame=0;oxrmp_host_stalker_step=0;
}
void CPHWorld::RetireHostStalkerContact(const CPHObject* body)noexcept{
    if(!body||oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())return;
    // Stock CPHSimpleCharacter::Destroy executes before ODE destruction.
    // Never let an allocator-reused native/body address recover an old row.
    for(auto& row:oxrmp_host_stalkers)if(row.body==body)row={};
    // The existing actor0 receipt also must not resurrect on native body
    // teardown/recreation at an allocator-reused address.
    if(oxrmp_host_contact.body==body)oxrmp_host_contact.revoked=true;
}
bool CPHWorld::HostStalkerCurrent(const HostStalkerPair& row)noexcept{
    if(!row.body||!row.owner||!row.object||row.id==0||row.id==u16(-1)||!m_level_objects||
       m_level_objects->net_Find(row.id)!=row.object||m_level_objects->OXRMP_IsHostParticipant(row.object)||
       row.object->getDestroy()||!row.object->getReady()||!row.object->Visual()||row.owner->IObject()!=row.object||
       row.owner->IsActor()||row.owner->has_parent_object()||row.owner->ObjectPPhysicsShell()||
       row.owner->ObjectCollisionModel()!=row.form||row.owner->ObjectKinematics()!=row.skin)return false;
    auto* body=row.body->CastAICharacter();
    if(!body||body!=row.body||body->PhysicsRefObject()!=row.owner||!body->b_exist||body->IsFreezed()||
       !body->get_body()||body->get_body()!=row.ode||!body->dSpace()||body->dSpacedGeom()!=row.space||body->m_creation_step!=row.creation)return false;
    // Independently verify the stock class/role and original installed
    // restriction type. A generic non-stalker character is never a mutant.
    switch(row.kind){
    case OXRMPHostContactKind::stalker:
        if(!row.owner->IsStalker()||!row.object->cast_stalker()||
            (body->RestrictionType()!=rtStalker&&body->RestrictionType()!=rtStalkerSmall))return false;
        break;
    case OXRMPHostContactKind::boar:
    case OXRMPHostContactKind::flesh:
    case OXRMPHostContactKind::blind_dog:
    case OXRMPHostContactKind::zombie:
    case OXRMPHostContactKind::snork:
    case OXRMPHostContactKind::pseudodog:
    case OXRMPHostContactKind::fracture:{
        const auto cls=row.kind==OXRMPHostContactKind::boar?CLSID_AI_BOAR:row.kind==OXRMPHostContactKind::flesh?CLSID_AI_FLESH:
            row.kind==OXRMPHostContactKind::blind_dog?CLSID_AI_DOG_RED:row.kind==OXRMPHostContactKind::zombie?CLSID_AI_ZOMBIE:
            row.kind==OXRMPHostContactKind::snork?CLSID_AI_SNORK:row.kind==OXRMPHostContactKind::pseudodog?CLSID_AI_DOG_BLACK:CLSID_AI_FRACTURE;
        if(row.owner->IsStalker()||!row.object->cast_base_monster()||row.object->GetClassId()!=cls||
            body->RestrictionType()!=rtMonsterMedium)return false;
        break;}
    default:return false;
    }
    const auto& d=body->GetSpatialData();
    if(!g_pGamePersistent||d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||
       (d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    return active==(body->is_active()?1u:0u)&&(active||!body->IsEnabled());
}
bool CPHWorld::SetHostStalkerContacts(const OXRMPHostStalkerContact* rows,u32 count)noexcept{
    ClearHostStalkerContacts();
    u64 step{};
    if(count>8||(count&&!rows)||!HostBodyExact(m_object_space,m_level_objects,oxrmp_host_body,oxrmp_host_body_owner,step)||
       !HostPrimaryBodyCurrent(oxrmp_host_body,oxrmp_host_body_owner,true,false))return false;
    u32 out=0;
    for(u32 i=0;i<count;++i){
        auto* body=rows[i].body;auto* owner=rows[i].owner;
        if(!body||!owner||body==oxrmp_host_body||owner==oxrmp_host_body_owner||body->PhysicsRefObject()!=owner)continue;
        auto* concrete=body->CastAICharacter();if(!concrete||concrete!=body)continue;
        auto* object=owner->IObject();if(!object||!object->Visual()||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())continue;
        HostStalkerPair candidate{object->ID(),object,owner,body,body->get_body(),concrete->dSpacedGeom(),body->m_creation_step,
            owner->ObjectCollisionModel(),owner->ObjectKinematics(),rows[i].kind};
        if(!HostStalkerCurrent(candidate))continue;
        bool duplicate=false;for(u32 n=0;n<out;++n)if(oxrmp_host_stalkers[n].id==candidate.id||oxrmp_host_stalkers[n].body==body)duplicate=true;
        if(!duplicate)oxrmp_host_stalkers[out++]=candidate;
    }
    oxrmp_host_stalker_frame=Device.dwFrame;oxrmp_host_stalker_step=step;
    return true;
}
CPHWorld::HostStalkerPair* CPHWorld::HostStalkerAllowed(CPHObject* body)noexcept{
    // A census from the preceding owner frame may precede the stock world
    // solver in this frame. Never persist it across a frame gap or step jump.
    if(!body||u32(Device.dwFrame-oxrmp_host_stalker_frame)>1||m_steps_num<oxrmp_host_stalker_step||m_steps_num-oxrmp_host_stalker_step>32)return nullptr;
    for(auto& row:oxrmp_host_stalkers)if(row.body==body){
        if(!HostStalkerCurrent(row)){row={};return nullptr;}
        return &row;
    }
    return nullptr;
}
bool CPHWorld::HostPrimaryPairAllowed(CPHObject* a,CPHObject* b,dGeomID outer_a,dGeomID outer_b)noexcept{
    auto& p=oxrmp_host_contact;
    if(!a||!b||a==b||a!=oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_other||!b_exist||oxrmp_initializing||
       !b_processing||b_world_freezed||PreparedOnly()||oxrmp_frame_mt||!oxrmp_frame_registered||oxrmp_frame_thread!=std::this_thread::get_id()||
       oxrmp_host_body_phase!=HostBodyPhase::held||!oxrmp_host_body||!(a==oxrmp_host_body||b==oxrmp_host_body))return false;
    auto* other=a==oxrmp_host_body?b:a;
    const auto managed_outer=a==oxrmp_host_body?outer_a:outer_b;
    const auto ordinary_outer=a==oxrmp_host_body?outer_b:outer_a;
    if(managed_outer!=oxrmp_host_body->dSpacedGeom())return false;
    // dSpacedGeom is protected on CPHObject/CPHCharacter in the pinned
    // engine. Only the exact public native simple-character override and
    // the already verified live AI space identity may resolve outer shapes.
    if(other!=p.body){
        const auto* row=HostStalkerAllowed(other);
        return row&&ordinary_outer==row->space&&HostPrimaryBodyCurrent(oxrmp_host_body,oxrmp_host_body_owner,true,false);
    }
    if(p.revoked||!p.body||p.id!=0||p.joints==UINT64_MAX||dynamic_cast<CPHActorCharacter*>(other)!=p.body)return false;
    // Both pointers came from the actual current collision loop. Resolve the
    // exact ordinary actor0 row before dereferencing retained native owner.
    const bool current=m_level_objects&&m_level_objects->net_Find(0)==p.object&&p.body->get_body()==p.ode&&p.body->m_creation_step==p.creation&&
        HostPrimaryBodyCurrent(oxrmp_host_body,oxrmp_host_body_owner,true,p.cold)&&HostPrimaryBodyCurrent(p.body,p.owner,false,p.cold)&&HostPrimaryPairResourcesCurrent();
    if(!current)p.revoked=true; // old native owner/model/geometry cannot resurrect this explicit pairing
    return current&&ordinary_outer==p.body->dSpacedGeom();
}
bool CPHWorld::BeginHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact||oxrmp_current_primary_other||!oxrmp_host_body||!oxrmp_step_colliding)return false;
    const auto& g=c->geom;if(!g.g1||!g.g2||!std::isfinite(g.depth)||g.depth<0||g.depth>2.f)return false;
    for(int i=0;i<3;++i)if(!std::isfinite(g.pos[i])||!std::isfinite(g.normal[i]))return false;
    const float normal2=g.normal[0]*g.normal[0]+g.normal[1]*g.normal[1]+g.normal[2]*g.normal[2];if(normal2<.9f||normal2>1.1f)return false;
    const auto* u1=retrieveGeomUserData(g.g1);const auto* u2=retrieveGeomUserData(g.g2);if(!u1||!u2)return false;
    auto* a=u1->ph_object;auto* b=u2->ph_object;
    if(!a||!b||a==b||!(a==oxrmp_host_body||b==oxrmp_host_body))return false;
    auto* other=a==oxrmp_host_body?b:a;
    if(oxrmp_step_colliding!=a&&oxrmp_step_colliding!=b)return false;
    auto* ai=other==oxrmp_host_contact.body?nullptr:HostStalkerAllowed(other);
    if(other==oxrmp_host_contact.body){
        if(oxrmp_host_contact.revoked||dynamic_cast<CPHActorCharacter*>(other)!=oxrmp_host_contact.body||
           !m_level_objects||m_level_objects->net_Find(0)!=oxrmp_host_contact.object)return false;
    }else if(!ai)return false;
    auto* ordinary=other==oxrmp_host_contact.body?static_cast<CPHSimpleCharacter*>(oxrmp_host_contact.body):static_cast<CPHSimpleCharacter*>(ai->body->CastAICharacter());
    auto* c1=a==oxrmp_host_body?static_cast<CPHSimpleCharacter*>(oxrmp_host_body):ordinary;
    auto* c2=b==oxrmp_host_body?static_cast<CPHSimpleCharacter*>(oxrmp_host_body):ordinary;
    auto* top=oxrmp_step_colliding==a?c1:c2;auto* counterpart=top==c1?c2:c1;
    if(!HostPrimaryPairAllowed(top,counterpart,top->dSpacedGeom(),counterpart->dSpacedGeom()))return false;
    // Only actual solid primary native shapes; cap/path rays/restrictors and
    // any foreign dynamic geometry stay denied, before callbacks or joints.
    if(!c1->HostPrimaryGeom(g.g1)||!c2->HostPrimaryGeom(g.g2)||u1->material>=GMLib.CountMaterial()||u2->material>=GMLib.CountMaterial())return false;
    for(auto id:{u1->material,u2->material}){
        const auto* m=GMLib.GetMaterialByIdx(id);if(!m||m->Flags.test(SGameMtl::flPassable|SGameMtl::flLiquid|SGameMtl::flClimable|SGameMtl::flInjurious)||
           !std::isfinite(m->fPHFriction)||m->fPHFriction<0||!std::isfinite(m->fPHSpring)||m->fPHSpring<=0||
           !std::isfinite(m->fPHDamping)||m->fPHDamping<=0||!std::isfinite(m->fPHBounceStartVelocity)||!std::isfinite(m->fPHBouncing))return false;
    }
    oxrmp_current_primary_other=other;oxrmp_current_primary_contact=c;return true;
}
void CPHWorld::EndHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c||!oxrmp_current_primary_other)std::abort();
    oxrmp_current_primary_contact=nullptr;oxrmp_current_primary_other=nullptr;
}
bool CPHWorld::IsHostPrimaryContact(const CPHObject* self,const dContact* c)const noexcept{
    return c&&oxrmp_current_primary_contact==c&&oxrmp_step_colliding&&(self==oxrmp_host_body||self==oxrmp_current_primary_other);
}
void CPHWorld::RecordHostPrimaryJoint(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c||!oxrmp_step_colliding||!oxrmp_current_primary_other)std::abort();
    // NPC joints are actual stock physics, but must never increment the
    // independent exact actor0 pair's solver receipt.
    if(oxrmp_current_primary_other==oxrmp_host_contact.body){
        if(oxrmp_host_contact.joints==UINT64_MAX)std::abort();
        ++oxrmp_host_contact.joints;oxrmp_host_contact.last_step=m_steps_num;
    }
}
bool CPHWorld::ReadHostPrimaryPair(CPHCharacter* other,IPhysicsShellHolder* owner,OXRMPHostPrimaryContactSample& out)noexcept{
    auto& p=oxrmp_host_contact;u64 step{};
    if(p.revoked||!p.body||p.body!=other||p.owner!=owner)return false;
    // A wrong caller cannot retire an otherwise current pair, but loss of
    // the exact previously armed native owner/body is irrevocable until
    // explicit local retirement, even if a map address later reappears.
    if(!HostBodyExact(m_object_space,m_level_objects,oxrmp_host_body,oxrmp_host_body_owner,step)||m_level_objects->net_Find(0)!=p.object||
       !HostPrimaryBodyCurrent(p.body,p.owner,false,p.cold)||p.body->get_body()!=p.ode||p.body->m_creation_step!=p.creation||
       !HostPrimaryPairResourcesCurrent()||p.last_step>step){p.revoked=true;return false;}
    out={p.joints,p.last_step};return true;
}
// Apply the stock, locally installed same-radius capsule change without
// moving its ODE body, changing restrictors, stepping or freezing the
// ordinary game world. A blocked expansion just leaves the old stance.
bool CPHWorld::TryHostPrimaryStance(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    CPHCharacter* story_body,IPhysicsShellHolder* story_owner,const Fvector& old_size,const Fvector& next)noexcept{
    u64 step{};OXRMPHostPrimaryContactSample contact{};
    if(!HostBodyExact(os,lo,body,owner,step)||!ReadHostPrimaryPair(story_body,story_owner,contact)||
       !same_vector(old_size,oxrmp_host_body_params.size)||!finite_vector(next)||next.x!=old_size.x||next.z!=old_size.z||
       next.y<.2f||next.y>3.2f)return false;
    if(same_vector(old_size,next))return true;
    Fvector foot;body->GetPosition(foot);
    // Relative local transforms of the native wheel/shell/hat stay
    // inside this column. Reuse the stock level CDB, conservative bounds
    // and current broadphase to reject ceilings, walls and nearby actors.
    try{
        const auto* model=const_cast<CObjectSpace*>(os)->GetStaticModel();if(!model)return false;
        PreparedWorldCapture geometry{};geometry.space=const_cast<CObjectSpace*>(os);geometry.objects=const_cast<CObjectList*>(lo);
        geometry.triangles=model->get_tris();geometry.vertices=model->get_verts();geometry.triangle_count=model->get_tris_count();geometry.vertex_count=model->get_verts_count();
        geometry.bounds=os->GetBoundingVolume();geometry.material_count=GMLib.CountMaterial();
        auto envelope=next;
        // Exact stock SetBox clamps a negative cylinder height to .01.
        const float diameter=std::min(next.x,next.z);if(envelope.y<diameter)envelope.y=diameter+.01f;
        if(!geometry.triangles||!geometry.vertices||!geometry.triangle_count||!geometry.vertex_count||!finite_bounds(geometry.bounds)||
           !geometry.material_count||!body_clearance(geometry,foot,envelope))return false;
        Fvector half,center;half.mul(envelope,.5f);center.set(foot);center.y+=half.y;
        xr_vector<ISpatial*> nearby;g_pGamePersistent->SpatialSpacePhysic.q_box(nearby,0,STYPE_PHYSIC,center,half);
        if(nearby.size()!=1||nearby.front()!=static_cast<ISpatial*>(oxrmp_host_body))return false;
    }catch(...){return false;}
    const auto old=oxrmp_host_body_params;auto resized=old;resized.size=next;
    if(!resized.restrictor_height)resized.restrictor_height=old.size.y;
    auto apply=[&](const OXRMPPreparedBodyParams& p){
        dVector3 dims={p.size.x,p.size.y,p.size.z};body->SetBox(dims);
        oxrmp_host_body_params=p;oxrmp_host_body->spatial_move();
    };
    auto exact=[&]{
        Fvector after;body->GetPosition(after);u64 now{};
        return same_vector(foot,after)&&HostBodyExact(os,lo,body,owner,now)&&now==step;
    };
    apply(resized);
    if(exact()&&ReadHostPrimaryPair(story_body,story_owner,contact))return true;
    apply(old);if(!exact())std::abort();return false;
}
bool oxrmp_try_host_primary_stance(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* b,IPhysicsShellHolder* owner,
    CPHCharacter* story_body,IPhysicsShellHolder* story_owner,const Fvector& old_size,const Fvector& next_size)noexcept{
    return ph_world&&ph_world->TryHostPrimaryStance(os,lo,b,owner,story_body,story_owner,old_size,next_size);
}
// Explicit local native APIs only. No runtime automatically arms this stage;
// the private cold friend below is not available through these exports.
bool oxrmp_arm_host_actor0_primary_contact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    CPHCharacter* story,IPhysicsShellHolder* story_owner)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->ArmHostPrimaryPair(story,story_owner);
}
bool oxrmp_read_host_actor0_primary_contact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    CPHCharacter* story,IPhysicsShellHolder* story_owner,OXRMPHostPrimaryContactSample& out)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->ReadHostPrimaryPair(story,story_owner,out);
}

bool oxrmp_set_host_stalker_contacts(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    const OXRMPHostStalkerContact* rows,u32 count)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->SetHostStalkerContacts(rows,count);
}
void oxrmp_clear_host_stalker_contacts()noexcept{if(ph_world)ph_world->ClearHostStalkerContacts();}

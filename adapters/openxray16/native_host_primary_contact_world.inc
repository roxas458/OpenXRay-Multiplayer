// Exact optional native character contact-only pair. No network or Ready
// transition; local stock actor0 and the single protected managed body only.
#include "PHActorCharacter.h"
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
    oxrmp_host_contact={}; // never dereference a potentially retired counterpart
}
bool CPHWorld::HostPrimaryPairResourcesCurrent()noexcept{
    const auto& p=oxrmp_host_contact;
    if(p.cold)return !p.story_form&&!p.story_skin&&!p.managed_form&&!p.managed_skin; // structural body proof just checked model-less rows
    return p.owner&&oxrmp_host_body_owner&&p.owner->ObjectCollisionModel()==p.story_form&&p.owner->ObjectKinematics()==p.story_skin&&
        oxrmp_host_body_owner->ObjectCollisionModel()==p.managed_form&&oxrmp_host_body_owner->ObjectKinematics()==p.managed_skin;
}
bool CPHWorld::HostPrimaryPairAllowed(CPHObject* a,CPHObject* b,dGeomID outer_a,dGeomID outer_b)noexcept{
    auto& p=oxrmp_host_contact;
    if(p.revoked||!p.body||p.id!=0||!a||!b||a==b||a!=oxrmp_step_colliding||oxrmp_current_primary_contact||!b_exist||oxrmp_initializing||
       !b_processing||b_world_freezed||PreparedOnly()||oxrmp_frame_mt||!oxrmp_frame_registered||oxrmp_frame_thread!=std::this_thread::get_id()||
       oxrmp_host_body_phase!=HostBodyPhase::held||!((a==oxrmp_host_body&&b==p.body)||(a==p.body&&b==oxrmp_host_body))||p.joints==UINT64_MAX||
       outer_a!=static_cast<CPHActorCharacter*>(a)->dSpacedGeom()||outer_b!=static_cast<CPHActorCharacter*>(b)->dSpacedGeom())return false;
    // Both pointers came from the actual current collision loop. Resolve the
    // exact ordinary actor0 row before dereferencing retained native owner.
    const bool current=m_level_objects&&m_level_objects->net_Find(0)==p.object&&p.body->get_body()==p.ode&&p.body->m_creation_step==p.creation&&
        HostPrimaryBodyCurrent(oxrmp_host_body,oxrmp_host_body_owner,true,p.cold)&&HostPrimaryBodyCurrent(p.body,p.owner,false,p.cold)&&HostPrimaryPairResourcesCurrent();
    if(!current)p.revoked=true; // old native owner/model/geometry cannot resurrect this explicit pairing
    return current;
}
bool CPHWorld::BeginHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact||!oxrmp_host_contact.body||!oxrmp_step_colliding)return false;
    const auto& g=c->geom;if(!g.g1||!g.g2||!std::isfinite(g.depth)||g.depth<0||g.depth>2.f)return false;
    for(int i=0;i<3;++i)if(!std::isfinite(g.pos[i])||!std::isfinite(g.normal[i]))return false;
    const float normal2=g.normal[0]*g.normal[0]+g.normal[1]*g.normal[1]+g.normal[2]*g.normal[2];if(normal2<.9f||normal2>1.1f)return false;
    const auto* u1=retrieveGeomUserData(g.g1);const auto* u2=retrieveGeomUserData(g.g2);if(!u1||!u2)return false;
    auto* a=u1->ph_object;auto* b=u2->ph_object;auto* other=oxrmp_host_contact.body;
    if(!((a==oxrmp_host_body&&b==other)||(a==other&&b==oxrmp_host_body)))return false;
    if(oxrmp_step_colliding!=a&&oxrmp_step_colliding!=b)return false;
    auto* c1=static_cast<CPHActorCharacter*>(a);auto* c2=static_cast<CPHActorCharacter*>(b);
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
    oxrmp_current_primary_contact=c;return true;
}
void CPHWorld::EndHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c)std::abort();oxrmp_current_primary_contact=nullptr;
}
bool CPHWorld::IsHostPrimaryContact(const CPHObject* self,const dContact* c)const noexcept{
    return c&&oxrmp_current_primary_contact==c&&oxrmp_step_colliding&&(self==oxrmp_host_body||self==oxrmp_host_contact.body);
}
void CPHWorld::RecordHostPrimaryJoint(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c||!oxrmp_step_colliding||oxrmp_host_contact.joints==UINT64_MAX)std::abort();
    ++oxrmp_host_contact.joints;oxrmp_host_contact.last_step=m_steps_num;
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

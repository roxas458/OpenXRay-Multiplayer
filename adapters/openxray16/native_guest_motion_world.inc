// Compiled into actual xrPhysics PHWorld.cpp in the matched full-kit only.
// Read-only stock active solver evidence. A PreparedOnly world/body can
// NEVER satisfy this test, regardless of descriptor or current host request.
#include "PHActorCharacter.h"
#include "IPhysicsShellHolder.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/xr_object.h"
#include <algorithm>
bool CPHWorld::ActiveGuestMotionBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64& step)noexcept{
    if(PreparedOnly()||!oxrmp_frame_registered||oxrmp_frame_mt||oxrmp_initializing||!b_exist||b_processing||b_world_freezed||
       !os||!lo||m_object_space!=os||m_level_objects!=lo||!Mesh.GetGeom()||!body||!owner||
       !body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||body->PhysicsRefObject()!=owner||
       !body->CastActorCharacter()||!body->CastActorCharacter()->prepared_single_mode()||body->RestrictionType()!=rtActor||
       !g_pGamePersistent||!owner->IsActor()||!owner->IObject()||owner->IObject()->ID()==0||owner->IObject()->ID()==u16(-1)||
       !lo->OXRMP_ExactHostParticipant(owner->IObject())||lo->net_Find(owner->IObject()->ID()))return false;
    const auto& d=body->GetSpatialData();
    if(d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||
       (d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    // A sleeping actual actor remains in the physical index, but is absent
    // from the active native list until stock SetAcceleration wakes it.
    unsigned active=0;
    for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    if(active!=(body->is_active()?1u:0u)||(!active&&body->IsEnabled()))return false;
    step=m_steps_num;return true;
}
bool oxrmp_active_guest_motion_body(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,u64& step)noexcept{
    return ph_world&&ph_world->ActiveGuestMotionBody(os,lo,body,owner,step);
}

bool CPHWorld::ActiveGuestMotionTime(u64 step,float& step_seconds,double& elapsed)const noexcept{
    if(!step||step!=oxrmp_motion_world_step||!oxrmp_motion_clock_valid||!std::isfinite(oxrmp_motion_step_seconds)||
       oxrmp_motion_step_seconds<=0.f||oxrmp_motion_step_seconds>.25f||!std::isfinite(oxrmp_motion_elapsed_seconds)||oxrmp_motion_elapsed_seconds<=0)return false;
    step_seconds=oxrmp_motion_step_seconds;elapsed=oxrmp_motion_elapsed_seconds;return true;
}
// Cross-DLL boundary: keep non-exported concrete CPHSimpleCharacter calls
// in xrPhysics, not xrGame (especially Windows/MSVC import libraries).
bool oxrmp_active_guest_body_facts(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    const Fvector& expected,OXRMPActiveGuestBodyFacts& out)noexcept{
    u64 step{};if(!ph_world||!ph_world->ActiveGuestMotionBody(os,lo,body,owner,step))return false;
    auto* a=body->CastActorCharacter();float wheel{};
    if(!a||!a->OXRMP_MotionGeometry(expected,wheel))return false;
    const auto body_step=a->OXRMP_MotionBodyStep();float seconds{};double elapsed{};
    if(body_step>step||!ph_world->ActiveGuestMotionTime(step,seconds,elapsed))return false;
    out={wheel,seconds,elapsed,step,body_step,a->OXRMP_MotionSupportAt(step),a->OXRMP_MotionImpulseActive()};return true;
}
bool oxrmp_active_guest_body_stop(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner)noexcept{
    u64 step{};if(!ph_world||!ph_world->ActiveGuestMotionBody(os,lo,body,owner,step))return false;
    auto* a=body->CastActorCharacter();if(!a)return false;
    Fvector stop;stop.set(0,0,0);a->SetMaximumVelocity(0);
    // CPHActorCharacter filters small acceleration changes. For an explicit
    // neutral command, run the exact stock base setter to store real zero.
    a->CPHSimpleCharacter::SetAcceleration(stop);return true;
}

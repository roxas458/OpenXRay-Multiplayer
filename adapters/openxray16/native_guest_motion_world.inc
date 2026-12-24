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
       !g_pGamePersistent||!owner->IObject()||owner->IObject()->ID()==0||owner->IObject()->ID()==u16(-1)||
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

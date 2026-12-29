// Exact optional per-body native character contact-only pairs. No network or Ready
// transition; stock actor0 or explicitly observed nearby host-native creatures.
#include "PHActorCharacter.h"
#include "PHAICharacter.h"
#include "native_host_contact_classes.hpp"
#include "native_guest_body_shape.hpp"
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
        const auto* row=FindHostBody(body);
        if(!row||row->owner!=owner||row->object!=object||!HostBodyCurrent(*row))return false;
    }else if(object->ID()!=0||m_level_objects->net_Find(0)!=object||m_level_objects->OXRMP_IsHostParticipant(object)||(!cold&&!object->getReady()))return false;
    if(cold){if(object->Visual()||owner->ObjectCollisionModel())return false;}
    else if(!object->Visual()||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())return false;
    if(managed)return true; // HostBodyCurrent already proved exact geometry/spatial/list membership
    if(!body->b_exist||!body->get_body()||!body->dSpace()||body->IsFreezed()||body->RestrictionType()!=rtActor||!body->prepared_single_mode())return false;
    const auto& d=body->GetSpatialData();
    if(d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||(d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    return active==(body->is_active()?1u:0u)&&(active||!body->IsEnabled());
}
CPHWorld::HostContactRow* CPHWorld::HostContactFor(const HostBodyRow& body)noexcept{
    // Contact rows share the fixed slot index, never caller IDs/pointers as
    // keys. The exact physical row is removed only after this bank clears.
    static_assert(sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0])==sizeof(oxrmp_host_contacts)/sizeof(oxrmp_host_contacts[0]));
    for(unsigned i=0;i<sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0]);++i)if(&oxrmp_host_bodies[i]==&body&&body.phase!=HostBodyPhase::empty)return &oxrmp_host_contacts[i];
    return nullptr;
}
bool CPHWorld::ArmHostPrimaryPairCore(CPHCharacter* managed,IPhysicsShellHolder* managed_owner,
    CPHCharacter* other,IPhysicsShellHolder* owner,bool cold)noexcept{
    u64 step{};
    if(oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_managed||oxrmp_current_primary_other||
       !HostBodyExact(m_object_space,m_level_objects,managed,managed_owner,step)||!other||!owner||other==managed||owner==managed_owner)return false;
    auto* row=FindHostBody(managed);if(!row)return false;
    auto* bank=HostContactFor(*row);if(!bank||bank->pair.body||!m_level_objects->net_Find(0))return false;
    // Resolve the actual ordinary map row first. No remote ID chooses a
    // collision counterpart. Exact actor0 binding independently for each body.
    auto* current=m_level_objects->net_Find(0);auto* body=other->CastActorCharacter();
    if(!body||body->PhysicsRefObject()!=owner||owner->IObject()!=current||!HostPrimaryBodyCurrent(row->body,row->owner,true,cold)||
       !HostPrimaryBodyCurrent(body,owner,false,cold))return false;
    auto& p=bank->pair;p={};p.id=0;p.object=current;p.owner=owner;p.body=body;p.ode=body->get_body();p.creation=body->m_creation_step;p.cold=cold;
    // The test-only cold path retains actual model-less row identity.
    if(!cold){p.story_form=owner->ObjectCollisionModel();p.story_skin=owner->ObjectKinematics();
        p.managed_form=row->owner->ObjectCollisionModel();p.managed_skin=row->owner->ObjectKinematics();}
    return true;
}
bool CPHWorld::ArmHostPrimaryPair(CPHCharacter* managed,IPhysicsShellHolder* managed_owner,CPHCharacter* other,IPhysicsShellHolder* owner)noexcept{
    return ArmHostPrimaryPairCore(managed,managed_owner,other,owner,false);
}
void CPHWorld::ClearHostPrimaryPair(HostBodyRow& body)noexcept{
    if(oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_managed||oxrmp_current_primary_other||
       oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())std::abort();
    auto* row=HostContactFor(body);if(!row)std::abort();
    ClearHostStalkerContacts(*row);
    row->pair={}; // never dereference a potentially retired counterpart
}
bool CPHWorld::HostPrimaryPairResourcesCurrent(const HostBodyRow& body,const HostContactPair& p)noexcept{
    if(p.cold)return !p.story_form&&!p.story_skin&&!p.managed_form&&!p.managed_skin; // structural body proof just checked model-less rows
    return p.owner&&body.owner&&p.owner->ObjectCollisionModel()==p.story_form&&p.owner->ObjectKinematics()==p.story_skin&&
        body.owner->ObjectCollisionModel()==p.managed_form&&body.owner->ObjectKinematics()==p.managed_skin;
}
bool CPHWorld::HostActor0PairCurrent(const HostBodyRow& body,HostContactPair& p)noexcept{
    if(p.revoked||!p.body||p.id!=0||p.joints==UINT64_MAX)return false;
    // Resolve the ordinary actor map row before using the retained native
    // owner. Stock destruction hooks revoke this same exact pair before ODE
    // identity can be reused (even at a reused allocator address).
    const bool current=m_level_objects&&m_level_objects->net_Find(0)==p.object&&
        HostPrimaryBodyCurrent(body.body,body.owner,true,p.cold)&&HostPrimaryBodyCurrent(p.body,p.owner,false,p.cold)&&
        p.body->get_body()==p.ode&&p.body->m_creation_step==p.creation&&HostPrimaryPairResourcesCurrent(body,p);
    if(!current)p.revoked=true;
    return current;
}
bool CPHWorld::HostPairBothCurrent(HostBodyRow& a,HostBodyRow& b)noexcept{
    if(&a==&b||a.phase!=HostBodyPhase::held||b.phase!=HostBodyPhase::held)return false;
    auto* ra=HostContactFor(a);auto* rb=HostContactFor(b);if(!ra||!rb)return false;
    auto& p=ra->pair;auto& q=rb->pair;
    // A native managed/managed solid contact requires BOTH exact current
    // independent actor0 pairing receipts on the same stock story body.
    return p.cold==q.cold&&p.object==q.object&&p.owner==q.owner&&p.body==q.body&&p.ode==q.ode&&p.creation==q.creation&&
        HostActor0PairCurrent(a,p)&&HostActor0PairCurrent(b,q);
}
// Admission preflight proves the complete actual held native body bank,
// not merely a Registry count or a network ACK. The candidate must still
// be a dormant separate native actor with real model, static clearance and
// an unused slot; nothing here allocates, moves, arms or steps a body.
bool CPHWorld::PreflightHostBodyParty(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* candidate,IPhysicsShellHolder* owner,
    const OXRMPPreparedBodyParams& params,CPHCharacter* story,IPhysicsShellHolder* story_owner,const OXRMPHostBodyOwner* existing,u32 count)noexcept{
    try{
        if(!HostBodyWorldExact(os,lo)||!candidate||!owner||!story||!story_owner||candidate==story||owner==story_owner||
           count>=sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0])||(count&&!existing)||
           !owner->ObjectCollisionModel()||!owner->ObjectKinematics()||!PreflightHostBodyCore(os,lo,candidate,owner,params))return false;
        auto* story_body=story->CastActorCharacter();
        if(!story_body||!HostPrimaryBodyCurrent(story_body,story_owner,false,false))return false;
        for(u32 n=0;n<count;++n){
            if(!existing[n].body||!existing[n].owner||existing[n].body==candidate||existing[n].owner==owner)return false;
            for(u32 i=0;i<n;++i)if(existing[i].body==existing[n].body||existing[i].owner==existing[n].owner)return false;
        }
        u32 actual=0;
        for(auto& prior:oxrmp_host_bodies)if(prior.phase!=HostBodyPhase::empty){
            if(prior.phase!=HostBodyPhase::held||!HostBodyCurrent(prior))return false;
            unsigned matches=0;for(u32 n=0;n<count;++n)if(existing[n].body==prior.body&&existing[n].owner==prior.owner)++matches;
            if(matches!=1)return false;
            auto* bank=HostContactFor(prior);if(!bank)return false;
            // Re-read the exact same real actor0 pair without revoking or
            // altering the existing native owner's receipt during preflight.
            auto pair=bank->pair;
            if(pair.cold||pair.body!=story_body||pair.owner!=story_owner||!HostActor0PairCurrent(prior,pair))return false;
            ++actual;
        }
        return actual==count;
    }catch(...){return false;}
}
// The exact ordinary living supported creatures are supplied separately by
// each actual xrGame host owner frame after ALife/CSE proof. Physics never
// creates or registers an NPC or extends this witness to other guests.
void CPHWorld::ClearHostStalkerContacts(HostContactRow& row)noexcept{
    for(auto& witness:row.stalkers)witness={};
    row.frame=0;row.step=0;row.census_body=nullptr;row.census_owner=nullptr;row.census_ode=nullptr;row.census_space=nullptr;
    row.census_birth=0;row.census_creation=0;row.staged=false;
}
void CPHWorld::ClearHostStalkerContacts()noexcept{
    if(oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())return;
    if(oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_other||oxrmp_current_primary_managed)std::abort();
    // Hide every staged or committed NPC witness before clearing it.
    // The independently armed actor0 pair receipts remain untouched.
    oxrmp_host_stalker_phase=HostStalkerCensusPhase::empty;
    oxrmp_host_stalker_frame=0;oxrmp_host_stalker_step=0;oxrmp_host_stalker_count=0;
    for(auto& row:oxrmp_host_contacts)ClearHostStalkerContacts(row);
}
bool CPHWorld::BeginHostStalkerCensus(const CObjectSpace* os,const CObjectList* lo)noexcept{
    if(!HostBodyWorldExact(os,lo)||oxrmp_step_colliding||oxrmp_current_primary_contact||
       oxrmp_current_primary_managed||oxrmp_current_primary_other)return false;
    ClearHostStalkerContacts();
    oxrmp_host_stalker_frame=Device.dwFrame;oxrmp_host_stalker_step=m_steps_num;
    oxrmp_host_stalker_phase=HostStalkerCensusPhase::collecting;return true;
}
bool CPHWorld::HostStalkerOwnerExact(const HostContactRow& bank,const HostBodyRow& body)const noexcept{
    return bank.staged&&body.phase==HostBodyPhase::held&&body.body&&body.owner&&body.ode&&body.space&&
        bank.frame==oxrmp_host_stalker_frame&&bank.step==oxrmp_host_stalker_step&&
        bank.census_body==body.body&&bank.census_owner==body.owner&&bank.census_ode==body.ode&&bank.census_space==body.space&&
        bank.census_birth==body.birth&&bank.census_creation==body.creation;
}
bool CPHWorld::HostStalkerCensusCurrent()const noexcept{
    if(oxrmp_host_stalker_phase!=HostStalkerCensusPhase::committed||!oxrmp_host_stalker_count)return false;
    u32 actual=0;
    for(unsigned i=0;i<sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0]);++i){
        const auto& body=oxrmp_host_bodies[i];const auto& bank=oxrmp_host_contacts[i];
        if(body.phase==HostBodyPhase::empty){if(bank.staged)return false;continue;}
        if(!HostStalkerOwnerExact(bank,body))return false;
        ++actual;
    }
    return actual==oxrmp_host_stalker_count;
}
void CPHWorld::RetireHostStalkerContact(const CPHObject* body)noexcept{
    if(!body||oxrmp_frame_mt||oxrmp_frame_thread!=std::this_thread::get_id())return;
    // Stock CPHSimpleCharacter::Destroy executes before ODE destruction.
    // Invalidate every recipient's exact receipt before address reuse.
    for(auto& bank:oxrmp_host_contacts){
        for(auto& row:bank.stalkers)if(row.body==body)row={};
        if(bank.pair.body==body)bank.pair.revoked=true;
    }
}
bool CPHWorld::HostStalkerCurrent(const HostStalkerPair& row)noexcept{
    if(!row.body||!row.owner||!row.object||row.id==0||row.id==u16(-1)||!m_level_objects||
       m_level_objects->net_Find(row.id)!=row.object||m_level_objects->OXRMP_IsHostParticipant(row.object)||
       row.object->getDestroy()||!row.object->getReady()||!row.object->Visual()||row.owner->IObject()!=row.object||
       row.object->GetClassId()!=row.cls||!oxrmp::host_contact_class(row.kind).matches(row.cls)||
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
    case OXRMPHostContactKind::fracture:
    case OXRMPHostContactKind::tushkano:
        if(row.owner->IsStalker()||!row.object->cast_base_monster()||body->RestrictionType()!=rtMonsterMedium)return false;
        break;
    default:return false;
    }
    const auto& d=body->GetSpatialData();
    if(!g_pGamePersistent||d.space!=&g_pGamePersistent->SpatialSpacePhysic||!d.node_ptr||
       (d.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC||
       std::count(d.node_ptr->items.begin(),d.node_ptr->items.end(),static_cast<ISpatial*>(body))!=1)return false;
    unsigned active=0;for(auto i=m_objects.begin();i!=m_objects.end();++i)if(*i==body)++active;
    return active==(body->is_active()?1u:0u)&&(active||!body->IsEnabled());
}
bool CPHWorld::SetHostStalkerContacts(CPHCharacter* managed,IPhysicsShellHolder* managed_owner,const OXRMPHostStalkerContact* rows,u32 count)noexcept{
    if(oxrmp_host_stalker_phase!=HostStalkerCensusPhase::collecting)return false;
    const auto fail=[&]{oxrmp_host_stalker_phase=HostStalkerCensusPhase::failed;return false;};
    u64 step{};
    if(!HostBodyExact(m_object_space,m_level_objects,managed,managed_owner,step)||step!=oxrmp_host_stalker_step||
       Device.dwFrame!=oxrmp_host_stalker_frame)return fail();
    auto* body_row=FindHostBody(managed);if(!body_row)return fail();
    auto* row=HostContactFor(*body_row);if(!row||row->staged)return fail();
    if(count>8||(count&&!rows)||!HostPrimaryBodyCurrent(body_row->body,body_row->owner,true,false))return fail();
    u32 out=0;
    for(u32 i=0;i<count;++i){
        auto* body=rows[i].body;auto* owner=rows[i].owner;
        if(!body||!owner||FindHostBody(body)||owner==managed_owner||body->PhysicsRefObject()!=owner)continue;
        auto* concrete=body->CastAICharacter();if(!concrete||concrete!=body)continue;
        auto* object=owner->IObject();if(!object||!object->Visual()||!owner->ObjectCollisionModel()||!owner->ObjectKinematics())continue;
        HostStalkerPair candidate{object->ID(),object,owner,body,body->get_body(),concrete->dSpacedGeom(),body->m_creation_step,
            owner->ObjectCollisionModel(),owner->ObjectKinematics(),rows[i].kind,rows[i].cls};
        if(!HostStalkerCurrent(candidate))continue;
        bool duplicate=false;for(u32 n=0;n<out;++n)if(row->stalkers[n].id==candidate.id||row->stalkers[n].body==body)duplicate=true;
        if(!duplicate)row->stalkers[out++]=candidate;
    }
    row->frame=Device.dwFrame;row->step=step;
    row->census_body=body_row->body;row->census_owner=body_row->owner;row->census_ode=body_row->ode;row->census_space=body_row->space;
    row->census_birth=body_row->birth;row->census_creation=body_row->creation;row->staged=true;
    return true;
}
bool CPHWorld::CommitHostStalkerCensus(const CObjectSpace* os,const CObjectList* lo,u32 count)noexcept{
    if(!HostBodyWorldExact(os,lo)||oxrmp_host_stalker_phase!=HostStalkerCensusPhase::collecting)return false;
    const auto fail=[&]{oxrmp_host_stalker_phase=HostStalkerCensusPhase::failed;return false;};
    if(!count||count>sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0])||
       m_steps_num!=oxrmp_host_stalker_step||Device.dwFrame!=oxrmp_host_stalker_frame)return fail();
    u32 actual=0;
    // No staged prefix is usable: all physically held native owners must be
    // exact current rows in the same completed owner frame, including an
    // explicitly empty nearest-NPC set. A retired/replaced slot cannot
    // inherit an older contact census, even at a reused allocator address.
    for(unsigned i=0;i<sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0]);++i){
        auto& body=oxrmp_host_bodies[i];auto& bank=oxrmp_host_contacts[i];
        if(body.phase==HostBodyPhase::empty){if(bank.staged)return fail();continue;}
        u64 step{};if(!HostStalkerOwnerExact(bank,body)||
           !HostBodyExact(os,lo,body.body,body.owner,step)||step!=oxrmp_host_stalker_step||
           !HostPrimaryBodyCurrent(body.body,body.owner,true,false))return fail();
        // Actual native destruction clears retained rows synchronously;
        // any further unsupported or retired ordinary witness is removed.
        for(auto& witness:bank.stalkers)if(witness.body&&!HostStalkerCurrent(witness))witness={};
        ++actual;
    }
    if(actual!=count)return fail();
    oxrmp_host_stalker_count=count;oxrmp_host_stalker_phase=HostStalkerCensusPhase::committed;
    if(!HostStalkerCensusCurrent())return fail();
    return true;
}
CPHWorld::HostStalkerPair* CPHWorld::HostStalkerAllowed(HostContactRow& bank,CPHObject* body)noexcept{
    // A per-owner census from the preceding owner frame may precede the
    // stock solver in this frame. Never persist across a frame/step gap.
    if(!body||!HostStalkerCensusCurrent()||!bank.staged||u32(Device.dwFrame-bank.frame)>1||m_steps_num<bank.step||m_steps_num-bank.step>32)return nullptr;
    for(auto& row:bank.stalkers)if(row.body==body){
        if(!HostStalkerCurrent(row)){row={};return nullptr;}
        return &row;
    }
    return nullptr;
}
bool CPHWorld::HostPrimaryPairAllowed(CPHObject* a,CPHObject* b,dGeomID outer_a,dGeomID outer_b)noexcept{
    if(!a||!b||a==b||a!=oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_other||oxrmp_current_primary_managed||
       !b_exist||oxrmp_initializing||!b_processing||b_world_freezed||PreparedOnly()||oxrmp_frame_mt||!oxrmp_frame_registered||
       oxrmp_frame_thread!=std::this_thread::get_id())return false;
    auto* ra=FindHostBody(a);auto* rb=FindHostBody(b);
    if(!ra&&!rb)return false;
    if(ra&&rb)return HostPairBothCurrent(*ra,*rb)&&outer_a==ra->body->dSpacedGeom()&&outer_b==rb->body->dSpacedGeom();
    auto* managed=ra?ra:rb;auto* other=ra?b:a;
    const auto managed_outer=ra?outer_a:outer_b;
    const auto ordinary_outer=ra?outer_b:outer_a;
    if(managed->phase!=HostBodyPhase::held||managed_outer!=managed->body->dSpacedGeom())return false;
    auto* bank=HostContactFor(*managed);if(!bank)return false;
    auto& p=bank->pair;
    // dSpacedGeom is protected on CPHObject/CPHCharacter. Resolve ordinary
    // shapes only through exact live actor0/AI witnesses (never a remote ID).
    if(other!=p.body){
        const auto* row=HostStalkerAllowed(*bank,other);
        return row&&ordinary_outer==row->space&&HostPrimaryBodyCurrent(managed->body,managed->owner,true,false);
    }
    return dynamic_cast<CPHActorCharacter*>(other)==p.body&&HostActor0PairCurrent(*managed,p)&&ordinary_outer==p.body->dSpacedGeom();
}
bool CPHWorld::BeginHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact||oxrmp_current_primary_other||oxrmp_current_primary_managed||!oxrmp_step_colliding)return false;
    const auto& g=c->geom;if(!g.g1||!g.g2||!std::isfinite(g.depth)||g.depth<0||g.depth>2.f)return false;
    for(int i=0;i<3;++i)if(!std::isfinite(g.pos[i])||!std::isfinite(g.normal[i]))return false;
    const float normal2=g.normal[0]*g.normal[0]+g.normal[1]*g.normal[1]+g.normal[2]*g.normal[2];if(normal2<.9f||normal2>1.1f)return false;
    const auto* u1=retrieveGeomUserData(g.g1);const auto* u2=retrieveGeomUserData(g.g2);if(!u1||!u2)return false;
    auto* a=u1->ph_object;auto* b=u2->ph_object;
    if(!a||!b||a==b||!(oxrmp_step_colliding==a||oxrmp_step_colliding==b))return false;
    auto* ra=FindHostBody(a);auto* rb=FindHostBody(b);if(!ra&&!rb)return false;
    auto* managed=ra?ra:rb;auto* other=ra?b:a;
    CPHSimpleCharacter* counterpart_body=nullptr;
    if(ra&&rb){
        if(!HostPairBothCurrent(*ra,*rb))return false;
        counterpart_body=rb->body;
    }else{
        auto* bank=HostContactFor(*managed);if(!bank)return false;
        auto& p=bank->pair;
        if(other==p.body){
            if(dynamic_cast<CPHActorCharacter*>(other)!=p.body||!HostActor0PairCurrent(*managed,p))return false;
            counterpart_body=p.body;
        }else{
            auto* ai=HostStalkerAllowed(*bank,other);if(!ai)return false;
            counterpart_body=ai->body->CastAICharacter();
        }
    }
    auto* c1=ra?static_cast<CPHSimpleCharacter*>(ra->body):counterpart_body;
    auto* c2=ra?counterpart_body:static_cast<CPHSimpleCharacter*>(rb->body);
    if(!c1||!c2)return false;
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
    oxrmp_current_primary_managed=managed->body;oxrmp_current_primary_other=other;oxrmp_current_primary_contact=c;return true;
}
void CPHWorld::EndHostPrimaryContact(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c||!oxrmp_current_primary_other||!oxrmp_current_primary_managed)std::abort();
    oxrmp_current_primary_contact=nullptr;oxrmp_current_primary_other=nullptr;oxrmp_current_primary_managed=nullptr;
}
bool CPHWorld::IsHostPrimaryContact(const CPHObject* self,const dContact* c)const noexcept{
    return c&&oxrmp_current_primary_contact==c&&oxrmp_step_colliding&&(self==oxrmp_current_primary_managed||self==oxrmp_current_primary_other);
}
void CPHWorld::RecordHostPrimaryJoint(const dContact* c)noexcept{
    if(!c||oxrmp_current_primary_contact!=c||!oxrmp_step_colliding||!oxrmp_current_primary_other||!oxrmp_current_primary_managed)std::abort();
    auto* managed=FindHostBody(oxrmp_current_primary_managed);if(!managed)std::abort();
    auto* row=HostContactFor(*managed);if(!row)std::abort();
    // NPC and managed/managed contacts are actual stock physics, but never
    // increment the independent exact actor0 pair's solver receipt.
    if(oxrmp_current_primary_other==row->pair.body){
        if(row->pair.joints==UINT64_MAX)std::abort();
        ++row->pair.joints;row->pair.last_step=m_steps_num;
    }
}
bool CPHWorld::ReadHostPrimaryPair(CPHCharacter* managed,IPhysicsShellHolder* managed_owner,CPHCharacter* other,IPhysicsShellHolder* owner,OXRMPHostPrimaryContactSample& out)noexcept{
    u64 step{};if(!HostBodyExact(m_object_space,m_level_objects,managed,managed_owner,step))return false;
    auto* body=FindHostBody(managed);if(!body)return false;
    auto* row=HostContactFor(*body);if(!row)return false;
    auto& p=row->pair;
    if(p.revoked||!p.body||p.body!=other||p.owner!=owner)return false;
    // A wrong caller cannot retire or read another owner's pair. Loss of
    // this exact ordinary owner/body is irrevocable until explicit inverse.
    if(!HostActor0PairCurrent(*body,p)||p.last_step>step){p.revoked=true;return false;}
    out={p.joints,p.last_step};return true;
}
// Apply the stock, locally installed same-radius capsule change without
// moving its ODE body, changing restrictors, stepping or freezing the
// ordinary game world. A blocked expansion just leaves the old stance.
bool CPHWorld::TryHostPrimaryStance(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    CPHCharacter* story_body,IPhysicsShellHolder* story_owner,const Fvector& old_size,const Fvector& next)noexcept{
    u64 step{};OXRMPHostPrimaryContactSample contact{};
    if(!HostBodyExact(os,lo,body,owner,step)||!ReadHostPrimaryPair(body,owner,story_body,story_owner,contact))return false;
    auto* row=FindHostBody(body);
    if(!row||!same_vector(old_size,row->params.size)||!finite_vector(next)||next.x!=old_size.x||next.z!=old_size.z||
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
        // SpatialSpacePhysic indexes bounding spheres. A sphere in the
        // query is not necessarily a touching player. Refine ONLY actual
        // same-world party bodies; every NPC, prop or unknown row still
        // blocks a change. No contact test, callback, joint or solver step.
        constexpr auto slots=sizeof(oxrmp_host_bodies)/sizeof(oxrmp_host_bodies[0]);
        if(nearby.empty()||nearby.size()>slots+1)return false;
        bool self_seen=false;
        for(auto it=nearby.begin();it!=nearby.end();++it){
            auto* spatial=*it;
            if(!spatial||std::find(nearby.begin(),it,spatial)!=it)return false;
            if(spatial==static_cast<ISpatial*>(row->body)){self_seen=true;continue;}
            // The own real body must be upright. Same horizontal radius,
            // wheel and restrictors plus only vertical shell/hat changes
            // under stock SetBox keep its old horizontal AABB conservative.
            const auto* rot=dBodyGetRotation(row->ode);
            if(!rot||rot[1]!=0||rot[5]!=1||rot[9]!=0)return false;
            CPHActorCharacter* other=nullptr;
            auto* bank=HostContactFor(*row);if(!bank)return false;
            if(spatial==static_cast<ISpatial*>(bank->pair.body)){
                if(!HostActor0PairCurrent(*row,bank->pair))return false;
                other=bank->pair.body;
            }else{
                for(auto& peer:oxrmp_host_bodies)if(peer.body&&spatial==static_cast<ISpatial*>(peer.body)){
                    if(other||!HostPairBothCurrent(*row,peer))return false;
                    other=peer.body;
                }
            }
            if(!other)return false;
            std::array<dReal,6> own_bounds{},other_bounds{};
            dGeomGetAABB(row->body->dSpacedGeom(),own_bounds.data());
            dGeomGetAABB(other->dSpacedGeom(),other_bounds.data());
            if(!oxrmp::guest_motion::shape::separate_xz(own_bounds,other_bounds))return false;
        }
        if(!self_seen)return false;
    }catch(...){return false;}
    const auto old=row->params;auto resized=old;resized.size=next;
    if(!resized.restrictor_height)resized.restrictor_height=old.size.y;
    auto apply=[&](const OXRMPPreparedBodyParams& p){
        dVector3 dims={p.size.x,p.size.y,p.size.z};body->SetBox(dims);
        row->params=p;row->body->spatial_move();
    };
    auto exact=[&]{
        Fvector after;body->GetPosition(after);u64 now{};
        return same_vector(foot,after)&&HostBodyExact(os,lo,body,owner,now)&&now==step;
    };
    apply(resized);
    if(exact()&&ReadHostPrimaryPair(body,owner,story_body,story_owner,contact))return true;
    apply(old);if(!exact())std::abort();return false;
}
bool oxrmp_try_host_primary_stance(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* b,IPhysicsShellHolder* owner,
    CPHCharacter* story_body,IPhysicsShellHolder* story_owner,const Fvector& old_size,const Fvector& next_size)noexcept{
    return ph_world&&ph_world->TryHostPrimaryStance(os,lo,b,owner,story_body,story_owner,old_size,next_size);
}
// Explicit local native APIs only. No preflight grants a native role or
// invokes the private cold-test route.
bool oxrmp_preflight_host_body_party(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* candidate,IPhysicsShellHolder* owner,
    const OXRMPPreparedBodyParams& params,CPHCharacter* story,IPhysicsShellHolder* story_owner,const OXRMPHostBodyOwner* existing,u32 count)noexcept{
    return ph_world&&ph_world->PreflightHostBodyParty(os,lo,candidate,owner,params,story,story_owner,existing,count);
}
bool oxrmp_arm_host_actor0_primary_contact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    CPHCharacter* story,IPhysicsShellHolder* story_owner)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->ArmHostPrimaryPair(managed,owner,story,story_owner);
}
bool oxrmp_read_host_actor0_primary_contact(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    CPHCharacter* story,IPhysicsShellHolder* story_owner,OXRMPHostPrimaryContactSample& out)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->ReadHostPrimaryPair(managed,owner,story,story_owner,out);
}

bool oxrmp_begin_host_stalker_census(const CObjectSpace* os,const CObjectList* lo)noexcept{
    return ph_world&&ph_world->BeginHostStalkerCensus(os,lo);
}
bool oxrmp_commit_host_stalker_census(const CObjectSpace* os,const CObjectList* lo,u32 count)noexcept{
    return ph_world&&ph_world->CommitHostStalkerCensus(os,lo,count);
}
bool oxrmp_set_host_stalker_contacts(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* managed,IPhysicsShellHolder* owner,
    const OXRMPHostStalkerContact* rows,u32 count)noexcept{
    u64 step{};return ph_world&&ph_world->HostBodyExact(os,lo,managed,owner,step)&&ph_world->SetHostStalkerContacts(managed,owner,rows,count);
}
void oxrmp_clear_host_stalker_contacts()noexcept{if(ph_world)ph_world->ClearHostStalkerContacts();}

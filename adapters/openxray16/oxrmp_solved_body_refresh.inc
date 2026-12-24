// The independent retained guest body is a zero-step native mirror. A
// measured host solved stance permits air travel and actual capsule resize,
// but never the local solver, generic actor motion or arbitrary relocation.
#include "prepared_guest_solved_sweep.hpp"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
namespace {
bool solved_clearance(const PreparedWorldCapture& prior,const Fvector& from,const Fvector& to,const Fvector& old_size,const Fvector& new_size){
    namespace sp=oxrmp::guest_actor::solved_pose;
    const auto old=sp::envelope(prepared_point(old_size)),next=sp::envelope(prepared_point(new_size));
    const auto* model=prior.space->GetStaticModel();if(!old||!next||!model)return false;
    CDB::COLLIDER query;const auto& bounds=prior.bounds;
    return sp::sweep(prepared_point(from),prepared_point(to),*old,*next,[&](const sp::Point& aa,const sp::Point& bb,sp::Envelope shape){
        const auto a=prepared_vector(aa),b=prepared_vector(bb);
        // Actual CFORM swept conservative body envelope. Only exclude the
        // existing centimeter-quantization floor slab. No synthetic support:
        // actual host may be airborne or standing on dynamic geometry.
        constexpr float floor_slop=.015f;
        const float lo=std::min(a.y,b.y),hi=std::max(a.y,b.y)+shape.height;
        if(std::min(a.x,b.x)-shape.radius<bounds.vMin.x||std::max(a.x,b.x)+shape.radius>bounds.vMax.x||
           std::min(a.z,b.z)-shape.radius<bounds.vMin.z||std::max(a.z,b.z)+shape.radius>bounds.vMax.z||
           lo<bounds.vMin.y||hi>bounds.vMax.y)return false;
        Fvector center,half;center.set((a.x+b.x)*.5f,(lo+floor_slop+hi)*.5f,(a.z+b.z)*.5f);
        half.set(shape.radius+std::abs(a.x-b.x)*.5f,(hi-lo-floor_slop)*.5f,shape.radius+std::abs(a.z-b.z)*.5f);
        query.box_query(CDB::OPT_FULL_TEST|CDB::OPT_ONLYFIRST,model,center,half);
        return !query.r_count();
    });
}
}
#endif
bool CPHWorld::RefreshSolvedPreparedBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    const OXRMPPreparedBodyParams& before,const Fvector& next,const Fvector& size){
#if !defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    (void)os;(void)lo;(void)body;(void)owner;(void)before;(void)next;(void)size;return false;
#else
    try{
        if(!finite_vector(next)||!finite_vector(size)||!PreparedBodyExact(os,lo,body,owner,before)||
            !lo->OXRMP_ExactPreparedGuest(owner->IObject())||!solved_clearance(*prepared_world,before.foot,next,before.size,size)||
            !PreparedBodyExact(os,lo,body,owner,before))return false;
    }catch(...){return false;}
    if(same_vector(before.foot,next)&&same_vector(before.size,size))return true;
    const auto previous=oxrmp_body_params;
    // Stock SetBox only updates the actual base shell/wheel/hat/cap.
    // Original actor restrictors stay exactly the same (stock behavior).
    auto place=[&](const OXRMPPreparedBodyParams& p){
        dVector3 dims={p.size.x,p.size.y,p.size.z};
        body->SetBox(dims);body->SetPosition(p.foot);
        oxrmp_body_params=p;
    };
    auto changed=previous;changed.size.set(size);changed.foot.set(next);
    if(!same_vector(previous.size,size)&&!changed.restrictor_height)changed.restrictor_height=previous.size.y;
    place(changed);
    if(PreparedBodyExact(os,lo,body,owner,changed))return true;
    if(!PreparedBodyCommon(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::held||body!=oxrmp_body||
       owner!=oxrmp_body_owner||body->PhysicsRefObject()!=owner||!body->b_exist||!body->is_active()||body->IsFreezed()||
       m_objects.count()!=1||*m_objects.begin()!=body||!one_body_index(*prepared_world,oxrmp_body))std::abort();
    place(previous);
    if(!PreparedBodyExact(os,lo,body,owner,previous))std::abort();
    return false;
#endif
}
bool oxrmp_refresh_solved_prepared_body(u64 serial,const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
    const OXRMPPreparedBodyParams& before,const Fvector& next,const Fvector& size){
    return world_owner(serial,os,lo)&&ph_world->RefreshSolvedPreparedBody(os,lo,body,owner,before,next,size);
}

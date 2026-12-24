// Actual native one-body quarantine refresh. This is a checked host snapshot
// placement transaction, never local input, prediction, stock actor movement,
// a newly created body, nor permission to step the prepared solver.
#include "prepared_guest_sweep.hpp"
namespace {
using PreparedPoint=oxrmp::guest_actor::sweep::Point;
PreparedPoint prepared_point(const Fvector& v){return {v.x,v.y,v.z};}
Fvector prepared_vector(const PreparedPoint& p){return Fvector().set(p[0],p[1],p[2]);}
bool refresh_clearance(const PreparedWorldCapture& prior,const Fvector& from,const Fvector& to,const Fvector& size){
    const auto* model=prior.space->GetStaticModel();if(!model)return false;
    CDB::COLLIDER query;
    const float radius=std::min(size.x,size.z)*.5f;
    return oxrmp::guest_actor::sweep::check(prepared_point(from),prepared_point(to),
        [&](const PreparedPoint& at){return body_clearance(prior,prepared_vector(at),size);},
        [&](const PreparedPoint& aa,const PreparedPoint& bb){
            // Same actual local native wheel radius and standing height as
            // body_clearance. Each vertical segment is <=1cm; the 1.5cm
            // bottom slab covers exact host centimeter quantization only.
            const auto a=prepared_vector(aa),b=prepared_vector(bb);
            constexpr float floor_slop=.015f;
            const float lo=std::min(a.y,b.y)+floor_slop,hi=std::max(a.y,b.y)+size.y;
            Fvector center,half;
            center.set((a.x+b.x)*.5f,(lo+hi)*.5f,(a.z+b.z)*.5f);
            half.set(radius+std::abs(a.x-b.x)*.5f,(hi-lo)*.5f,radius+std::abs(a.z-b.z)*.5f);
            query.box_query(CDB::OPT_FULL_TEST|CDB::OPT_ONLYFIRST,model,center,half);
            return !query.r_count();
        });
}
}
bool CPHWorld::RefreshPreparedBody(const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
                                    const OXRMPPreparedBodyParams& before,const Fvector& next){
    try{
        if(!finite_vector(next)||!PreparedBodyExact(os,lo,body,owner,before))return false;
        if(same_vector(before.foot,next))return true; // repeated or orientation-only receipt
        if(!refresh_clearance(*prepared_world,before.foot,next,before.size)||
           !PreparedBodyExact(os,lo,body,owner,before))return false;
    }catch(...){return false;} // no native mutation before this boundary
    // Actual CPHCharacter::SetPosition accepts a FEET position. It offsets
    // the ODE body center by the true wheel radius itself. No manual root
    // teleport, velocity or physics step; the exact paired caller updates
    // the CActor transform/camera/cache separately only after this succeeds.
    const auto previous=oxrmp_body_params;
    body->SetPosition(next);
    oxrmp_body_params.foot.set(next);
    if(PreparedBodyExact(os,lo,body,owner,oxrmp_body_params))return true;
    // A native postcondition failure is final for this receipt. Restore the
    // exact prior actual body while it is still our sole live native owner;
    // the caller must retire this role, not attempt a local alternate pose.
    if(!PreparedBodyCommon(os,lo)||oxrmp_body_phase!=PreparedBodyPhase::held||body!=oxrmp_body||
       owner!=oxrmp_body_owner||body->PhysicsRefObject()!=owner||!body->b_exist||!body->is_active()||body->IsFreezed()||
       m_objects.count()!=1||*m_objects.begin()!=body||!one_body_index(*prepared_world,oxrmp_body))std::abort();
    body->SetPosition(previous.foot);oxrmp_body_params=previous;
    Fvector actual;body->GetPosition(actual);
    if(!pose_near(actual,previous.foot))std::abort();
    return false;
}
bool oxrmp_refresh_prepared_body(u64 serial,const CObjectSpace* os,const CObjectList* lo,CPHCharacter* body,IPhysicsShellHolder* owner,
                                 const OXRMPPreparedBodyParams& prior,const Fvector& next_foot){
    return world_owner(serial,os,lo)&&ph_world->RefreshPreparedBody(os,lo,body,owner,prior,next_foot);
}

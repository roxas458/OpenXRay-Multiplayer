"""Matched host future admitted native controller input only; no admission/stock packet/callback hook."""
from patch_prepared_guest_actor import replace

def edits(root, prior):
    out={};game=root/"src/xrGame";physics=root/"src/xrPhysics"
    path=physics/"IPHWorld.h"
    out[path]=replace(prior[path],"XRPHYSICS_API bool oxrmp_refresh_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& prior, const Fvector& next_foot);",
        "XRPHYSICS_API bool oxrmp_refresh_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& prior, const Fvector& next_foot);\nXRPHYSICS_API bool oxrmp_active_guest_motion_body(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, u64& step) noexcept;\nstruct OXRMPActiveGuestBodyFacts {float wheel_radius,step_seconds; double elapsed_seconds; u64 world_step,body_step; bool support_contact,external_impulse;};\nXRPHYSICS_API bool oxrmp_active_guest_body_facts(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const Fvector& expected, OXRMPActiveGuestBodyFacts&) noexcept;\nXRPHYSICS_API bool oxrmp_active_guest_body_stop(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*) noexcept;", "actual active solver/body witness, not PreparedOnly")
    path=physics/"PHWorld.h"
    out[path]=replace(prior[path],"    bool RefreshPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&);",
        "    bool RefreshPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&);\n    bool ActiveGuestMotionBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, u64& step) noexcept;\n    bool ActiveGuestMotionTime(u64,float&,double&) const noexcept;", "read-only exact active native physics owner")
    path=physics/"PHWorld.h"
    out[path]=replace(out[path],"    bool oxrmp_frame_registered{};", "    bool oxrmp_frame_registered{};\n    bool oxrmp_frame_mt{}; // actual Device.AddSeqFrame registration mode\n    double oxrmp_motion_elapsed_seconds{};\n    float oxrmp_motion_step_seconds{};\n    u64 oxrmp_motion_world_step{};\n    bool oxrmp_motion_clock_valid{true};", "exclude actual stock MT solver from owner-thread motion")
    path=physics/"PHWorld.cpp"
    data=replace(prior[path],"    if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; }", "    if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; oxrmp_frame_mt = mt; }", "record actual registered solver sequence")
    data=replace(data,"    if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; }", "    if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; oxrmp_frame_mt = false; }", "clear native solver sequence on actual destruction")
    data=replace(data,'#include "StdAfx.h"','#include "StdAfx.h"\n#include <cmath>','finite ordinary solved clock proof')
    data=replace(data,"void CPHWorld::CreateCore(bool mt, CObjectSpace* os, CObjectList* lo, bool prepared)\n{", "void CPHWorld::CreateCore(bool mt, CObjectSpace* os, CObjectList* lo, bool prepared)\n{\n    oxrmp_motion_elapsed_seconds=0;oxrmp_motion_step_seconds=0;oxrmp_motion_world_step=0;oxrmp_motion_clock_valid=true;", "reset actual ordinary solved time at native world creation")
    data=replace(data,"void CPHWorld::Step()\n{", "void CPHWorld::Step()\n{\n    const float oxrmp_actual_step=fixed_step;", "sample actual solver tick duration before native solve")
    data=replace(data,"    ContactEffectors.empty();\n\n    if (physics_step_time_callback)", """    ContactEffectors.empty();
    // Actual completed ordinary solver tick, not wall time, guest clock,
    // frame count, or temporary frozen dynamic-stance probe step.
    if(oxrmp_frame_registered&&!oxrmp_frame_mt&&b_processing&&!IsFreezed()){
        if(!std::isfinite(oxrmp_actual_step)||oxrmp_actual_step<=0.f||oxrmp_actual_step>.25f||fixed_step!=oxrmp_actual_step)
            oxrmp_motion_clock_valid=false;
        if(oxrmp_motion_clock_valid){
            oxrmp_motion_elapsed_seconds+=double(oxrmp_actual_step);oxrmp_motion_step_seconds=oxrmp_actual_step;
            oxrmp_motion_world_step=m_steps_num;
            if(!std::isfinite(oxrmp_motion_elapsed_seconds))oxrmp_motion_clock_valid=false;
        }
    }

    if (physics_step_time_callback)""", "actual accumulated native ordinary fixed-step elapsed after complete solve")
    out[path]=data+b'\n#include "native_guest_motion_world.inc"\n'
    path=physics/"PHSimpleCharacter.h"
    data=replace(prior[path],"    virtual float FootRadius();", """    virtual float FootRadius();
    // Matched actual solver readback only, used inside xrPhysics exports.
    bool OXRMP_MotionGeometry(const Fvector& expected,float& wheel) const noexcept;
    u64 OXRMP_MotionBodyStep() const noexcept { return oxrmp_motion_body_step; }
    bool OXRMP_MotionSupportAt(u64 step) const noexcept { return step && step==oxrmp_motion_body_step && oxrmp_motion_support; }
    bool OXRMP_MotionImpulseActive() const noexcept { return b_external_impulse; }
private:
    u64 oxrmp_motion_body_step{},oxrmp_motion_ground_step{};
    bool oxrmp_motion_support{};
public:""", "native actual geometry + per-body support/solver proof")
    out[path]=data
    path=physics/"PHSimpleCharacter.cpp"
    data=replace(prior[path],'#include "StdAfx.h"','#include "StdAfx.h"\n#include <cmath>','finite native geometry/contact proof')
    data=replace(data,"void CPHSimpleCharacter::CreateCore(dVector3 sizes, bool deferred)\n{", "void CPHSimpleCharacter::CreateCore(dVector3 sizes, bool deferred)\n{\n    oxrmp_motion_body_step=0;oxrmp_motion_ground_step=0;oxrmp_motion_support=false;", "new actual body lifetime resets old solver contact stamp")
    data=replace(data,"void CPHSimpleCharacter::PhDataUpdate(dReal /**step**/)\n{", """void CPHSimpleCharacter::PhDataUpdate(dReal /**step**/)
{
    // Real ordinary stock world calls this AFTER IslandStep and BEFORE it
    // clears the collision contact flags below. A frozen stance probe or
    // disabled/sleeping body cannot masquerade as a newly solved body.
    if(CastActorCharacter()&&ph_world&&ph_world->Processing()&&!ph_world->IsFreezed()&&m_body&&dBodyIsEnabled(m_body)){
        oxrmp_motion_body_step=ph_world->m_steps_num;
        oxrmp_motion_support=oxrmp_motion_ground_step==oxrmp_motion_body_step&&b_valide_ground_contact&&!b_jumping&&std::isfinite(m_ground_contact_normal[1])&&
            m_ground_contact_normal[1]>M_SQRT1_2&&m_ground_contact_normal[1]<=1.001f;
    }""", "actual same-step native body/contact evidence before reset")
    ground=b"            b_valide_ground_contact = true;"
    if data.count(ground)!=2: raise SystemExit("Unexpected stock native ground-contact branches")
    data=data.replace(ground,ground+b"\n            if(CastActorCharacter()&&ph_world&&ph_world->Processing()&&!ph_world->IsFreezed())oxrmp_motion_ground_step=ph_world->m_steps_num;",2)
    out[path]=data+b'\n#include "native_guest_motion_shape.inc"\n'
    path=game/"Actor.h"
    data=replace(prior[path],"class CActor : public CEntityAlive", "namespace oxrmp::guest_motion { class HostController; }\n\nclass CActor : public CEntityAlive", "closed native host movement owner")
    data=replace(data,"    friend class CActorCondition;", "    friend class CActorCondition;\n    friend class oxrmp::guest_motion::HostController;", "actual root/body/wish access only for typed host owner")
    out[path]=data
    path=game/"PHMovementControl.h"
    data=replace(prior[path],"class CPHMovementControl : public IPHMovementControl\n{", "namespace oxrmp::guest_motion { class HostController; }\n\nclass CPHMovementControl : public IPHMovementControl\n{\n    friend class oxrmp::guest_motion::HostController;", "read solved native body into actual controller cache without SetPosition")
    out[path]=data
    path=game/"ActorCondition.h"
    data=replace(prior.get(path,path.read_bytes()),"    CActor* m_object;", "    CActor* m_object;\n    const void* oxrmp_motion_settings{}; // actual stock LoadCondition completion only", "native condition resource witness")
    data=replace(data,"    virtual void LoadCondition(LPCSTR section);", "    virtual void LoadCondition(LPCSTR section);\n    bool OXRMP_MotionConditionLoaded(const CActor* owner) const noexcept;", "read-only loaded movement condition owner")
    out[path]=data
    path=game/"ActorCondition.cpp"
    data=replace(prior.get(path,path.read_bytes()),'#include "pch_script.h"','#include "pch_script.h"\n#include <cmath>',"actual finite loaded condition check")
    data=replace(data,"void CActorCondition::LoadCondition(LPCSTR entity_section)\n{", "void CActorCondition::LoadCondition(LPCSTR entity_section)\n{\n    oxrmp_motion_settings=nullptr;", "invalidate before real condition loading")
    data=replace(data,"    VERIFY(!fis_zero(m_max_power_restore_speed));\n}","""    VERIFY(!fis_zero(m_max_power_restore_speed));
    if(entity_section&&!xr_stricmp(entity_section,"actor"))oxrmp_motion_settings=pSettings;
}
bool CActorCondition::OXRMP_MotionConditionLoaded(const CActor* owner) const noexcept
{
    if(!owner||owner!=m_object||!oxrmp_motion_settings||oxrmp_motion_settings!=pSettings)return false;
    const auto finite=[](float v){return std::isfinite(v);};
    return finite(m_fCantWalkPowerBegin)&&finite(m_fCantWalkPowerEnd)&&m_fCantWalkPowerBegin>=0&&m_fCantWalkPowerBegin<=m_fCantWalkPowerEnd&&m_fCantWalkPowerEnd<=1.f&&
        finite(m_fLimpingPowerBegin)&&finite(m_fLimpingPowerEnd)&&m_fLimpingPowerBegin>=0&&m_fLimpingPowerBegin<=m_fLimpingPowerEnd&&m_fLimpingPowerEnd<=1.f&&
        finite(m_fLimpingHealthBegin)&&finite(m_fLimpingHealthEnd)&&m_fLimpingHealthBegin>=0&&m_fLimpingHealthBegin<=m_fLimpingHealthEnd&&m_fLimpingHealthEnd<=1.f&&
        finite(m_MaxWalkWeight)&&m_MaxWalkWeight>0&&finite(m_fJumpPower)&&m_fJumpPower>=0&&finite(m_fJumpWeightPower)&&m_fJumpWeightPower>=0&&
        finite(m_fOverweightJumpK)&&m_fOverweightJumpK>=0;
}""", "actual stock-local condition completion and finite movement/power thresholds")
    out[path]=data
    path=game/"Actor_Movement.cpp"
    out[path]=prior.get(path,path.read_bytes())+b'\n#include "native_guest_motion_actor.inc"\n'
    return out

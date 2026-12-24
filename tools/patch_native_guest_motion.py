"""Matched host future admitted native controller input only; no admission/stock packet/callback hook."""
from patch_prepared_guest_actor import replace

def edits(root, prior):
    out={};game=root/"src/xrGame";physics=root/"src/xrPhysics"
    path=physics/"IPHWorld.h"
    out[path]=replace(prior[path],"XRPHYSICS_API bool oxrmp_refresh_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& prior, const Fvector& next_foot);",
        "XRPHYSICS_API bool oxrmp_refresh_prepared_body(u64 serial, const CObjectSpace* os, const CObjectList* lo, CPHCharacter* body, IPhysicsShellHolder* owner, const OXRMPPreparedBodyParams& prior, const Fvector& next_foot);\nXRPHYSICS_API bool oxrmp_active_guest_motion_body(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, u64& step) noexcept;", "actual active solver/body witness, not PreparedOnly")
    path=physics/"PHWorld.h"
    out[path]=replace(prior[path],"    bool RefreshPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&);",
        "    bool RefreshPreparedBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, const OXRMPPreparedBodyParams&, const Fvector&);\n    bool ActiveGuestMotionBody(const CObjectSpace*, const CObjectList*, CPHCharacter*, IPhysicsShellHolder*, u64& step) noexcept;", "read-only exact active native physics owner")
    path=physics/"PHWorld.h"
    out[path]=replace(out[path],"    bool oxrmp_frame_registered{};", "    bool oxrmp_frame_registered{};\n    bool oxrmp_frame_mt{}; // actual Device.AddSeqFrame registration mode", "exclude actual stock MT solver from owner-thread motion")
    path=physics/"PHWorld.cpp"
    data=replace(prior[path],"    if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; }", "    if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; oxrmp_frame_mt = mt; }", "record actual registered solver sequence")
    data=replace(data,"    if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; }", "    if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; oxrmp_frame_mt = false; }", "clear native solver sequence on actual destruction")
    out[path]=data+b'\n#include "native_guest_motion_world.inc"\n'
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

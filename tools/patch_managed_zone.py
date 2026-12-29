"""Exact original primary/secondary anomaly callbacks, no private Feel::Touch enrollment."""
def edits(engine,prior):
    zone=engine/'src/xrGame/CustomZone.cpp'
    zone_header=engine/'src/xrGame/CustomZone.h'
    hairs=engine/'src/xrGame/HairsZone.cpp'
    hairs_header=engine/'src/xrGame/HairsZone.h'
    mincer=engine/'src/xrGame/Mincer.cpp'
    mincer_header=engine/'src/xrGame/Mincer.h'
    gravi=engine/'src/xrGame/GraviZone.cpp'
    gravi_header=engine/'src/xrGame/GraviZone.h'
    radio=engine/'src/xrGame/RadioactiveZone.cpp'
    radio_header=engine/'src/xrGame/RadioactiveZone.h'
    mosquito=engine/'src/xrGame/MosquitoBald.cpp'
    header=engine/'src/xrGame/MosquitoBald.h'
    # Witness the real Lua-native-derived CSE type at the same stock TUs
    # that instantiate each Luabind wrapper. No network, script or class
    # layout change; only an exact RTTI query on an already borrowed row.
    server=engine/'src/xrServerEntities'
    zone_classes=server/'xrServer_Objects_ALife_Monsters.h'
    anom_script=server/'xrServer_Objects_ALife_Monsters_script.cpp'
    visual_script=server/'xrServer_Objects_ALife_Monsters_script3.cpp'
    def patch(path,changes):
        data=prior.get(path,path.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in changes:
            old=old.replace(b'\n',nl);new=new.replace(b'\n',nl)
            if data.count(old)!=1:raise SystemExit('Unexpected stock managed zone context: '+str(path))
            data=data.replace(old,new,1)
        return data
    affect=b'''void CMosquitoBald::Affect(SZoneObjectInfo* O)
{
    CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>(O->object);
    if (!pGameObject)
        return;

    if (O->zone_ignore)
        return;

    Fvector P;
    XFORM().transform_tiny(P, GetCForm()->getSphere().P);

    Fvector hit_dir;
    hit_dir.set(::Random.randF(-.5f, .5f), ::Random.randF(.0f, 1.f), ::Random.randF(-.5f, .5f));
    hit_dir.normalize();

    Fvector position_in_bone_space;

    VERIFY(!pGameObject->getDestroy());

    float dist = pGameObject->Position().distance_to(P) - pGameObject->Radius();
    float power = Power(dist > 0.f ? dist : 0.f, Radius());
    float impulse = m_fHitImpulseScale * power * pGameObject->GetMass();

    if (power > 0.01f)
    {
        position_in_bone_space.set(0.f, 0.f, 0.f);
        CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);
        PlayHitParticles(pGameObject);
    }
}'''
    secondary=b'''void CMosquitoBald::UpdateSecondaryHit()
{
    if (m_dwAffectFrameNum == Device.dwFrame)
        return;

    m_dwAffectFrameNum = Device.dwFrame;
    if (Device.dwPrecacheFrame)
        return;

    for (auto it = m_ObjectInfoMap.begin(); m_ObjectInfoMap.end() != it; ++it)
    {
        if (!(*it).object->getDestroy())
        {
            CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>((&(*it))->object);
            if (!pGameObject)
                return;

            if ((&(*it))->zone_ignore)
                return;
            Fvector P;
            XFORM().transform_tiny(P, GetCForm()->getSphere().P);

            Fvector hit_dir;
            hit_dir.set(::Random.randF(-.5f, .5f), ::Random.randF(.0f, 1.f), ::Random.randF(-.5f, .5f));
            hit_dir.normalize();

            Fvector position_in_bone_space;

            VERIFY(!pGameObject->getDestroy());

            float dist = pGameObject->Position().distance_to(P) - pGameObject->Radius();
            float power = m_fSecondaryHitPower * RelativePower(dist > 0.f ? dist : 0.f, Radius());
            if (power < 0.0f)
                return;

            float impulse = m_fHitImpulseScale * power * pGameObject->GetMass();
            position_in_bone_space.set(0.f, 0.f, 0.f);
            CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);
        }
    }
}'''
    hairs_affect=b'''void CHairsZone::Affect(SZoneObjectInfo* O)
{
    CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>(O->object);
    if (!pGameObject)
        return;

    if (O->zone_ignore)
        return;

    Fvector P;
    XFORM().transform_tiny(P, GetCForm()->getSphere().P);

    Fvector hit_dir;
    hit_dir.set(::Random.randF(-.5f, .5f), ::Random.randF(.0f, 1.f), ::Random.randF(-.5f, .5f));
    hit_dir.normalize();

    Fvector position_in_bone_space;

    P.y = pGameObject->Position().y;

    float power = Power(pGameObject->Position().distance_to(P), Radius());
    float impulse = m_fHitImpulseScale * power * pGameObject->GetMass();

    if (power > 0.01f)
    {
        position_in_bone_space.set(0.f, 0.f, 0.f);

        CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);

        PlayHitParticles(pGameObject);
    }
}'''
    hairs_awake=b'''void CHairsZone::CheckForAwaking()
{
    for (auto it = m_ObjectInfoMap.begin(); m_ObjectInfoMap.end() != it; ++it)
    {
        IGameObject* pObject = (*it).object;
        if (!pObject)
            continue;

        CEntityAlive* pEnt = smart_cast<CEntityAlive*>(pObject);
        if (pEnt)
        {
            float sp = pEnt->character_physics_support()->movement()->GetVelocityActual();
            if (sp > m_min_speed_to_react)
            {
                SwitchZoneState(eZoneStateAwaking);
                return;
            }
        }
    }
}'''
    return {
        zone_classes:patch(zone_classes,[(b'class CSE_ALifeCreatureAbstract : public CSE_ALifeDynamicObjectVisual',b"""// Exact existing Luabind-derived native server class observations.
#define OXRMP_ZONE_WRAPPER_WITNESS_PRESENT 1
namespace oxrmp::managed_zone_stock {
bool OXRMP_ManagedAnomalyScriptWrapper(const CSE_ALifeAnomalousZone&) noexcept;
bool OXRMP_ManagedVisualZoneScriptWrapper(const CSE_ALifeAnomalousZone&) noexcept;
}
class CSE_ALifeCreatureAbstract : public CSE_ALifeDynamicObjectVisual""")]),
        anom_script:patch(anom_script,[(b'#include "xrServer_script_macroses.h"',b'#include "xrServer_script_macroses.h"\n#include <typeinfo>'),
            (b'void CSE_ALifeAnomalousZone::script_register(lua_State* luaState)',b"""namespace oxrmp::managed_zone_stock {
bool OXRMP_ManagedAnomalyScriptWrapper(const CSE_ALifeAnomalousZone& entity) noexcept
{
    return typeid(entity)==typeid(CWrapperAbstractDynamicALife<CSE_ALifeAnomalousZone>);
}
}
void CSE_ALifeAnomalousZone::script_register(lua_State* luaState)""")]),
        visual_script:patch(visual_script,([] if b'#include <typeinfo>' in prior.get(visual_script,visual_script.read_bytes()) else [(b'#include "xrServer_script_macroses.h"',b'#include "xrServer_script_macroses.h"\n#include <typeinfo>')])+[
            (b'void CSE_ALifeZoneVisual::script_register(lua_State* luaState)',b"""namespace oxrmp::managed_zone_stock {
bool OXRMP_ManagedVisualZoneScriptWrapper(const CSE_ALifeAnomalousZone& entity) noexcept
{
    return typeid(entity)==typeid(CWrapperAbstractDynamicALife<CSE_ALifeZoneVisual>);
}
}
void CSE_ALifeZoneVisual::script_register(lua_State* luaState)""")]),
        gravi_header:patch(gravi_header,[(b'#include "ai/monsters/telekinesis.h"',b'#include "ai/monsters/telekinesis.h"\nclass CActor;'),
            (b'    virtual void Affect(SZoneObjectInfo* O);',b'''    virtual void Affect(SZoneObjectInfo* O);
    bool OXRMP_ManagedGravityPlan(CActor&,Fvector&,float&,float&,bool&);
    Fvector OXRMP_LivingPull(const Fvector&,float);''')]),
        gravi:patch(gravi,[(b'#include "GraviZone.h"',b'#include "GraviZone.h"\n#include "Actor.h"\n#include <cmath>'),
            (b'''void CBaseGraviZone::AffectPullAlife(CEntityAlive* EA, const Fvector& throw_in_dir, float dist)
{
    float rel_power = RelativePower(dist, Radius());
    float throw_power = m_fThrowInImpulseAlive * rel_power * rel_power * rel_power * rel_power * rel_power;

    Fvector vel;
    vel.set(throw_in_dir);
    vel.mul(throw_power);
    EA->character_physics_support()->movement()->AddControlVel(vel);
}''',b'''Fvector CBaseGraviZone::OXRMP_LivingPull(const Fvector& throw_in_dir,float dist)
{
    float rel_power = RelativePower(dist, Radius());
    float throw_power = m_fThrowInImpulseAlive * rel_power * rel_power * rel_power * rel_power * rel_power;
    Fvector vel;
    vel.set(throw_in_dir);
    vel.mul(throw_power);
    return vel;
}
void CBaseGraviZone::AffectPullAlife(CEntityAlive* EA, const Fvector& throw_in_dir, float dist)
{
    EA->character_physics_support()->movement()->AddControlVel(OXRMP_LivingPull(throw_in_dir,dist));
}

bool CBaseGraviZone::OXRMP_ManagedGravityPlan(CActor& actor,Fvector& value,float& power,float& impulse,bool& pull)
{
    // The independently proven protected owner is the authoritative local
    // actor-equivalent for this narrow receiver only; never change Local().
    // Live actors have no shell. CTeleWhirlwindObject::raise/keep/release
    // all require an active shell, so no telekinetic membership is needed.
    if(!actor.g_Alive()||actor.PPhysicsShell()||actor.Local()||!OXRMP_ManagedActivationReady(false)||
       !std::isfinite(m_fThrowInImpulseAlive)||m_fThrowInImpulseAlive<=0.f||m_fThrowInImpulseAlive>1000.f||
       !std::isfinite(Radius())||Radius()<=0.f)return false;
    const float fraction=BlowoutRadiusPercent(&actor);
    if(!std::isfinite(fraction)||fraction<=0.f||fraction>1.f)return false;
    Fvector center,body;
    ThrowInCenter(center);actor.Center(body);value.sub(center,body);
    const float dist=value.magnitude();if(!_valid(value)||!std::isfinite(dist))return false;
    if(!fis_zero(dist))value.mul(1.f/dist);else value.set(0.f,1.f,0.f);
    const bool outer=CheckAffectField(&actor,dist/Radius());
    const bool explosion=m_dwBlowoutExplosionTime>=u32(m_iPreviousStateTime)&&m_dwBlowoutExplosionTime<u32(m_iStateTime);
    power=0.f;impulse=0.f;pull=outer||!explosion;
    if(pull){value=OXRMP_LivingPull(value,outer?dist:fraction*Radius());return _valid(value);}
    power=Power(dist,Radius());impulse=m_fHitImpulseScale*power*actor.GetMass();
    return std::isfinite(power)&&std::isfinite(impulse)&&_valid(value);
}''')]),
        mincer_header:patch(mincer_header,[(b'    virtual bool BlowoutState();',b'    virtual bool BlowoutState();\n    bool OXRMP_ManagedGravityPulse(u32,oxrmp::managed_zone_native::StockPulse&);')]),
        mincer:patch(mincer,[(b'#include "Mincer.h"',b'#include "Mincer.h"\n#include <cmath>'),
            (b'bool CMincer::BlowoutState()',b'''bool CMincer::OXRMP_ManagedGravityPulse(u32 frame,oxrmp::managed_zone_native::StockPulse& pulse)
{
    // CBaseGraviZone invokes AffectObjects at every BlowoutState, not just
    // the explosion interval. Its original once-per-frame fence is shared.
    if(m_dwAffectFrameNum!=frame||Device.dwFrame!=frame||Device.dwPrecacheFrame||
       m_eZoneState!=eZoneStateBlowout||m_iPreviousStateTime<0||m_iStateTime<m_iPreviousStateTime||
       m_eHitTypeBlowout!=ALife::eHitTypeStrike||!OXRMP_ManagedActivationReady(false)||
       !std::isfinite(m_fThrowInImpulseAlive)||m_fThrowInImpulseAlive<=0.f||m_fThrowInImpulseAlive>1000.f||
       !std::isfinite(m_fActorBlowoutRadiusPercent)||m_fActorBlowoutRadiusPercent<=0.f||m_fActorBlowoutRadiusPercent>1.f)return false;
    pulse={u32(m_iPreviousStateTime),u32(m_iStateTime),m_dwBlowoutExplosionTime,u16(m_eHitTypeBlowout),
        !!m_zone_flags.test(eIgnoreSmall),{m_fMaxPower,m_fAttenuation,m_fEffectiveRadius,m_fHitImpulseScale},false,u8(m_eZoneState),
        {m_fThrowInImpulseAlive,m_fActorBlowoutRadiusPercent}};
    return true;
}

bool CMincer::BlowoutState()''')]),
        zone_header:patch(zone_header,[(b'#include "xrEngine/Feel_Touch.h"',b'#include "xrEngine/Feel_Touch.h"\n#include "managed_zone_hooks.hpp"'),
            (b'    virtual void shedule_Update(u32 dt);',b'    virtual void shedule_Update(u32 dt);\n    float shedule_Scale() const override;'),
            (b'    IC ALife::EHitType GetHitType() { return m_eHitTypeBlowout; }',b'''    IC ALife::EHitType GetHitType() { return m_eHitTypeBlowout; }
    // Read-only actual stock geometry/phase/recipe shared by exact supported
    // concrete classes, called only after independent host CSE/role proof.
    bool OXRMP_ManagedTouch(CActor& target);
    bool OXRMP_ManagedActivationReady(bool allow_secondary);
    bool OXRMP_ManagedPrimaryPulse(u32 frame,oxrmp::managed_zone_native::StockPulse& pulse) const;''')]),
        hairs_header:patch(hairs_header,[(b'#include "ZoneVisual.h"',b'#include "ZoneVisual.h"\nclass CPhysicsShellHolder;'),(b'    virtual void Affect(SZoneObjectInfo* O);',b'''    virtual void Affect(SZoneObjectInfo* O);
    bool OXRMP_ManagedHairsContact(CActor& target,bool awakens,float actual_speed);
    bool OXRMP_HairsHit(CPhysicsShellHolder& target,Fvector& hit_dir,float& power,float& impulse);''')]),
        hairs:patch(hairs,[(b'#include "HairsZone.h"',b'#include "HairsZone.h"\n#include "Actor.h"\n#include "managed_zone_hooks.hpp"\n#include <cmath>'),
            (hairs_awake,hairs_awake[:-1]+b'''    // The original moving-object decision above is unchanged. The
    // exact current private native body may be an additional eligible
    // genuine stock contact, never inserted into this map.
    if(oxrmp::managed_zone_native::hairs_awaking_contact(*this))
        SwitchZoneState(eZoneStateAwaking);
}'''),
            (hairs_affect,b'''bool CHairsZone::OXRMP_ManagedHairsContact(CActor& target,bool awakens,float actual_speed)
{
    if(!OXRMP_ManagedActivationReady(false)||!OXRMP_ManagedTouch(target)||
       !std::isfinite(m_min_speed_to_react)||m_min_speed_to_react<0.f)return false;
    // The ordinary active census is independent of motion. Only the
    // original CheckForAwaking override requires this stock velocity test.
    return !awakens||(std::isfinite(actual_speed)&&actual_speed>=0.f&&actual_speed>m_min_speed_to_react);
}

bool CHairsZone::OXRMP_HairsHit(CPhysicsShellHolder& target,Fvector& hit_dir,float& power,float& impulse)
{
    Fvector P;
    XFORM().transform_tiny(P, GetCForm()->getSphere().P);
    hit_dir.set(::Random.randF(-.5f,.5f),::Random.randF(.0f,1.f),::Random.randF(-.5f,.5f));
    hit_dir.normalize();
    // Exactly CHairsZone's stock horizontal power falloff, NOT common
    // mosquito-bald distance minus target radius.
    P.y=target.Position().y;
    power=Power(target.Position().distance_to(P),Radius());
    impulse=m_fHitImpulseScale*power*target.GetMass();
    return power>0.01f;
}

void CHairsZone::Affect(SZoneObjectInfo* O)
{
    CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>(O->object);
    if (!pGameObject)
        return;

    if (O->zone_ignore)
        return;

    Fvector hit_dir;
    float power,impulse;
    if(OXRMP_HairsHit(*pGameObject,hit_dir,power,impulse))
    {
        Fvector position_in_bone_space;
        position_in_bone_space.set(0.f, 0.f, 0.f);
        CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);
        PlayHitParticles(pGameObject);
    }
}''')]),
        header:patch(header,[(b'#include "CustomZone.h"',b'#include "CustomZone.h"\n#include "managed_zone_hooks.hpp"\nclass CPhysicsShellHolder;'),
            (b'    virtual void Affect(SZoneObjectInfo* O);',b'''    virtual void Affect(SZoneObjectInfo* O);
    // Shared original primary hit calculation; managed path only consumes the
    // exact condition receipt, never stock events, impulses, particles or map.
    bool OXRMP_PrimaryHit(CPhysicsShellHolder& target, Fvector& hit_dir, float& power, float& impulse);
    bool OXRMP_ManagedBlowout(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const;
    bool OXRMP_ManagedActiveContact(CActor& target);
    bool OXRMP_SecondaryHit(CPhysicsShellHolder& target,Fvector& hit_dir,float& power,float& impulse);
    bool OXRMP_ManagedSecondaryPulse(u32 frame,oxrmp::managed_zone_native::StockPulse& pulse) const;'''),(b'    bool m_bLastBlowoutUpdate;',b'''    bool m_bLastBlowoutUpdate;
    // Local witness minted only after the actual stock secondary loop returns
    // normally. It is not a timer, network state or serialized grant.
    u32 m_oxrmp_secondary_frame{};
    u32 m_oxrmp_secondary_time{};
    bool m_oxrmp_secondary_completed{};''')]),
        radio_header:patch(radio_header,[(b'    float nearest_shape_radius(SZoneObjectInfo* O);',b'    float nearest_shape_radius(SZoneObjectInfo* O);\n    float OXRMP_FieldPower(const CGameObject&,float nearest_radius);')]),
        radio:patch(radio,[(b'void CRadioactiveZone::Affect(SZoneObjectInfo* O)',b'''float CRadioactiveZone::OXRMP_FieldPower(const CGameObject& target,float nearest_radius)
{
    Fvector pos;
    XFORM().transform_tiny(pos,GetCForm()->getSphere().P);
    return Power(target.Position().distance_to(pos),nearest_radius);
}

void CRadioactiveZone::Affect(SZoneObjectInfo* O)'''),
            (b'''    Fvector pos;
    XFORM().transform_tiny(pos, GetCForm()->getSphere().P);

    Fvector dir = {0, 0, 0};
    float power = Power(O->object->Position().distance_to(pos), nearest_shape_radius(O));''',b'''    Fvector dir = {0, 0, 0};
    float power = OXRMP_FieldPower(*O->object,nearest_shape_radius(O));''')]),
        zone:patch(zone,[(b'#include "CustomZone.h"',b'#include "CustomZone.h"\n#include "managed_zone_hooks.hpp"\n#include "CharacterPhysicsSupport.h"\n#include "PHMovementControl.h"\n#include "xrPhysics/IPHWorld.h"\n#include <algorithm>\n#include <cmath>'),
            (b'// called as usual\nvoid CCustomZone::shedule_Update(u32 dt)',b"""float CCustomZone::shedule_Scale() const
{
    return oxrmp::managed_zone_native::schedule_scale(*this,inherited::shedule_Scale());
}

// called as usual
void CCustomZone::shedule_Update(u32 dt)"""),
            (b'if (cam_distance > FASTMODE_DISTANCE && !m_zone_flags.test(eAlwaysFastmode))',
             b'if (cam_distance > FASTMODE_DISTANCE && !m_zone_flags.test(eAlwaysFastmode) &&\n            !oxrmp::managed_zone_native::fast_near(*this, FASTMODE_DISTANCE))'),
            (b'bool CCustomZone::feel_touch_contact(IGameObject* O)',b'''bool CCustomZone::OXRMP_ManagedActivationReady(bool allow_secondary)
{
    // Do not awaken moving, scripted, one-shot or artefact-spawning
    // behavior. Exact type/ALife and current solved owner are checked by
    // the separate native bridge.
    if (!IsEnabled() || m_owner_id != u32(-1) || Device.dwPrecacheFrame ||
        m_bBlowoutOnce || m_zone_flags.test(eSpawnBlowoutArtefacts) ||
        m_zone_flags.test(eUseOnOffTime))
        return false;
    // Only the installed primary recipe which the existing condition lane
    // can subsequently recognize (the real finite stock explosion interval).
    if (!std::isfinite(m_fMaxPower) || m_fMaxPower <= 0.f || m_fMaxPower > 1000.f ||
        !std::isfinite(m_fAttenuation) || m_fAttenuation < 0.f ||
        !std::isfinite(m_fEffectiveRadius) || m_fEffectiveRadius <= 0.f || m_fEffectiveRadius > 1000.f ||
        !std::isfinite(m_fHitImpulseScale) || m_fHitImpulseScale < 0.f ||
        m_StateTime[eZoneStateAwaking] < 0 || m_StateTime[eZoneStateBlowout] <= 0 ||
        m_StateTime[eZoneStateAccumulate] < 0 || m_dwBlowoutExplosionTime >= u32(m_StateTime[eZoneStateBlowout]))
        return false;
    if (m_zone_flags.test(eUseSecondaryHit) && (!allow_secondary || !std::isfinite(m_fSecondaryHitPower) ||
        m_fSecondaryHitPower < 0.f || m_fSecondaryHitPower > 1000.f))
        return false;
    switch (m_eHitTypeBlowout)
    {
    case ALife::eHitTypeBurn:
    case ALife::eHitTypeLightBurn:
    case ALife::eHitTypeChemicalBurn:
    case ALife::eHitTypeShock:
    case ALife::eHitTypeStrike: // exact common CoP weak gravity lane, verified by bridge
    case ALife::eHitTypeTelepatic:
    case ALife::eHitTypeRadiation: break;
    default: return false;
    }
    return true;
}

bool CCustomZone::OXRMP_ManagedTouch(CActor& target)
{
    // The managed native companion is intentionally NOT stock Ready,
    // spawned, Local, enabled or spatially registered as an ordinary actor.
    // Requiring ordinary getReady() here made every authentic companion
    // fail the contact probe. Do not flip any stock flag: independently
    // prove the exact protected map-only row and live native solver body.
    if (!IsEnabled() || !g_pGameLevel || !Level().bReady || !g_actor || &target == g_actor ||
        !target.g_Alive() || target.getDestroy() || target.getReady() || target.is_spawned() ||
        target.Local() || target.getEnabled() || target.getVisible() || target.H_Parent() ||
        target.spatial.node_ptr || !target.Visual() || !target.GetCForm() ||
        !target.ID() || target.ID()==u16(-1) || Level().Objects.net_Find(target.ID()) ||
        !Level().Objects.OXRMP_ExactHostParticipant(&target) ||
        Level().CurrentEntity()==&target || Level().CurrentControlEntity()==&target ||
        !physics_world() || physics_world()->Processing())
        return false;
    auto* const scene=g_pGameLevel;
    auto* const world=physics_world();
    auto* support=target.character_physics_support();
    auto* movement=support?support->movement():nullptr;
    auto* character=movement?movement->PHCharacter():nullptr;
    u64 step{};
    if (!character || !oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,character,&target,step) ||
        !step || step!=physics_world()->StepsNum())
        return false;
    const float radius = target.Radius();
    if (!std::isfinite(radius) || radius <= 0.f ||
        (m_zone_flags.test(eIgnoreSmall) && radius < SMALL_OBJECT_RADIUS))
        return false;
    // The ordinary touch pass just expired its deny list. Never bypass a
    // current stock exclusion and never duplicate an existing ordinary row.
    for (const auto& denied : feel_touch_disable)
        if (denied.O == &target) return false;
    if (std::find(feel_touch.begin(), feel_touch.end(), &target) != feel_touch.end())
        return false;
    for (const auto& row : m_ObjectInfoMap)
        if (row.object == &target) return false;
    auto* form = dynamic_cast<CCF_Shape*>(GetCForm());
    if (!form || form->Owner() != this) return false;
    Fsphere sphere = form->getSphere(), body;
    XFORM().transform_tiny(sphere.P, form->getSphere().P);
    target.Center(body.P);body.R = radius;
    // Same exact nearest sphere and both original CCF_Shape/Actor contact
    // predicates, using the current solved native transform rather than an
    // absent private spatial index. No enter_Zone/exit_Zone or raw events.
    if (!_valid(body.P) || !sphere.intersect(body) || !feel_touch_contact(&target))
        return false;
    u64 still{};
    return g_pGameLevel==scene && physics_world()==world && Level().Objects.OXRMP_ExactHostParticipant(&target) &&
        oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,character,&target,still) &&
        still==step && physics_world() && !physics_world()->Processing() && physics_world()->StepsNum()==step;
}

bool CCustomZone::OXRMP_ManagedPrimaryPulse(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const
{
    if (m_dwAffectFrameNum != frame || Device.dwFrame != frame || Device.dwPrecacheFrame ||
        m_eZoneState != eZoneStateBlowout || m_owner_id != u32(-1) ||
        m_iPreviousStateTime < 0 || m_iStateTime <= m_iPreviousStateTime ||
        m_dwBlowoutExplosionTime < u32(m_iPreviousStateTime) || m_dwBlowoutExplosionTime >= u32(m_iStateTime))
        return false;
    // Only the original no-wound stock condition types. Telepathic admission
    // additionally requires the exact durable psychic-health owner.
    switch (m_eHitTypeBlowout)
    {
    case ALife::eHitTypeBurn:
    case ALife::eHitTypeLightBurn:
    case ALife::eHitTypeChemicalBurn:
    case ALife::eHitTypeShock:
    case ALife::eHitTypeStrike: // exact common CoP weak gravity lane, verified by bridge
    case ALife::eHitTypeTelepatic:
    case ALife::eHitTypeRadiation: break;
    default: return false;
    }
    pulse = {u32(m_iPreviousStateTime), u32(m_iStateTime), m_dwBlowoutExplosionTime, u16(m_eHitTypeBlowout),
        !!m_zone_flags.test(eIgnoreSmall), {m_fMaxPower, m_fAttenuation, m_fEffectiveRadius, m_fHitImpulseScale}, false, u8(m_eZoneState)};
    return true;
}

bool CCustomZone::feel_touch_contact(IGameObject* O)'''),
            (b'''        if (eZoneStateIdle == m_eZoneState)
            CheckForAwaking();''',b'''        // Stock contact census starts fresh every schedule pass. The
        // protected companion is never entered in Feel::Touch or ObjectInfoMap.
        // A genuine current accepted contact contributes only the ordinary
        // native active flag. The original state machine owns all phase events.
        // Radiation keeps a stock per-contact clock even when an ordinary
        // actor already activated the zone. Observe its private contact on
        // the SAME ordinary stock schedule after the actual contact census.
        const bool oxrmp_radio=oxrmp::managed_zone_native::radioactive_contact(*this);
        if (!m_zone_flags.test(eZoneIsActive) && (oxrmp_radio || oxrmp::managed_zone_native::active_contact(*this)))
            m_zone_flags.set(eZoneIsActive, TRUE);

        if (eZoneStateIdle == m_eZoneState)
            CheckForAwaking();'''),
            (b'''        if (!(*it).object->getDestroy())
            Affect(&(*it));
    }
}

void CCustomZone::UpdateBlowout()''',b'''        if (!(*it).object->getDestroy())
            Affect(&(*it));
    }
    // Same real stock phase/frame pulse, after all ordinary stock objects.
    // The local native companion is never added to m_ObjectInfoMap.
    oxrmp::managed_zone_native::pulse(*this);
}

void CCustomZone::UpdateBlowout()''')]),
        mosquito:patch(mosquito,[(b'#include "PhysicsShellHolder.h"',b'#include "PhysicsShellHolder.h"\n#include "Actor.h"\n#include <algorithm>\n#include <cmath>'),(affect,b'''bool CMosquitoBald::OXRMP_ManagedActiveContact(CActor& target)
{
    return OXRMP_ManagedActivationReady(true)&&OXRMP_ManagedTouch(target);
}

bool CMosquitoBald::OXRMP_ManagedBlowout(u32 frame,oxrmp::managed_zone_native::StockPulse& pulse) const
{
    if(m_oxrmp_secondary_completed&&m_oxrmp_secondary_frame==frame&&m_oxrmp_secondary_time==Device.dwTimeGlobal)return false;
    return OXRMP_ManagedPrimaryPulse(frame,pulse);
}

bool CMosquitoBald::OXRMP_ManagedSecondaryPulse(u32 frame,oxrmp::managed_zone_native::StockPulse& pulse) const
{
    // Only the real completed stock workload callback minted this witness.
    // A prior primary pulse blocks secondary at the ORIGINAL shared gate.
    if (!m_oxrmp_secondary_completed || m_oxrmp_secondary_frame != frame ||
        m_oxrmp_secondary_time != Device.dwTimeGlobal || m_dwAffectFrameNum != frame ||
        Device.dwFrame != frame || Device.dwPrecacheFrame || m_owner_id != u32(-1) ||
        !m_zone_flags.test(eUseSecondaryHit) || m_iPreviousStateTime < 0 || m_iStateTime < m_iPreviousStateTime ||
        (m_eZoneState != eZoneStateAwaking && m_eZoneState != eZoneStateBlowout && m_eZoneState != eZoneStateAccumulate))
        return false;
    switch (m_eHitTypeBlowout)
    {
    case ALife::eHitTypeBurn:
    case ALife::eHitTypeLightBurn:
    case ALife::eHitTypeChemicalBurn:
    case ALife::eHitTypeShock:
    case ALife::eHitTypeStrike: // exact common CoP weak gravity lane, verified by bridge
    case ALife::eHitTypeTelepatic:
    case ALife::eHitTypeRadiation: break;
    default: return false;
    }
    pulse = {u32(m_iPreviousStateTime), u32(m_iStateTime), m_dwBlowoutExplosionTime, u16(m_eHitTypeBlowout),
        !!m_zone_flags.test(eIgnoreSmall), {m_fSecondaryHitPower, m_fAttenuation, m_fEffectiveRadius, m_fHitImpulseScale},
        true, u8(m_eZoneState)};
    return true;
}

bool CMosquitoBald::OXRMP_PrimaryHit(CPhysicsShellHolder& target, Fvector& hit_dir, float& power, float& impulse)
{
    Fvector P;
    XFORM().transform_tiny(P, GetCForm()->getSphere().P);
    hit_dir.set(::Random.randF(-.5f, .5f), ::Random.randF(.0f, 1.f), ::Random.randF(-.5f, .5f));
    hit_dir.normalize();
    VERIFY(!target.getDestroy());
    float dist = target.Position().distance_to(P) - target.Radius();
    power = Power(dist > 0.f ? dist : 0.f, Radius());
    impulse = m_fHitImpulseScale * power * target.GetMass();
    return power > 0.01f;
}

void CMosquitoBald::Affect(SZoneObjectInfo* O)
{
    CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>(O->object);
    if (!pGameObject)
        return;

    if (O->zone_ignore)
        return;

    Fvector hit_dir;
    float power, impulse;
    if (OXRMP_PrimaryHit(*pGameObject, hit_dir, power, impulse))
    {
        Fvector position_in_bone_space;
        position_in_bone_space.set(0.f, 0.f, 0.f);
        CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);
        PlayHitParticles(pGameObject);
    }
}'''),
            (b'void CMosquitoBald::Load(LPCSTR section) { inherited::Load(section); }',
             b'void CMosquitoBald::Load(LPCSTR section) { m_oxrmp_secondary_completed=false; inherited::Load(section); }'),
            (secondary,b'''bool CMosquitoBald::OXRMP_SecondaryHit(CPhysicsShellHolder& target,Fvector& hit_dir,float& power,float& impulse)
{
    Fvector P;
    XFORM().transform_tiny(P, GetCForm()->getSphere().P);
    hit_dir.set(::Random.randF(-.5f, .5f), ::Random.randF(.0f, 1.f), ::Random.randF(-.5f, .5f));
    hit_dir.normalize();
    VERIFY(!target.getDestroy());
    float dist = target.Position().distance_to(P) - target.Radius();
    power = m_fSecondaryHitPower * RelativePower(dist > 0.f ? dist : 0.f, Radius());
    if (power < 0.0f)
        return false;
    impulse = m_fHitImpulseScale * power * target.GetMass();
    return true;
}

void CMosquitoBald::UpdateSecondaryHit()
{
    if (m_dwAffectFrameNum == Device.dwFrame)
        return;

    m_dwAffectFrameNum = Device.dwFrame;
    m_oxrmp_secondary_completed = false;
    if (Device.dwPrecacheFrame)
        return;

    for (auto it = m_ObjectInfoMap.begin(); m_ObjectInfoMap.end() != it; ++it)
    {
        if (!(*it).object->getDestroy())
        {
            CPhysicsShellHolder* pGameObject = smart_cast<CPhysicsShellHolder*>((&(*it))->object);
            if (!pGameObject)
                return;

            if ((&(*it))->zone_ignore)
                return;

            Fvector hit_dir;
            float power, impulse;
            // Keep the original secondary calculation, normal object order,
            // early return and ordinary stock event exactly as before.
            if (!OXRMP_SecondaryHit(*pGameObject,hit_dir,power,impulse))
                return;
            Fvector position_in_bone_space;
            position_in_bone_space.set(0.f, 0.f, 0.f);
            CreateHit(pGameObject->ID(), ID(), hit_dir, power, 0, position_in_bone_space, impulse, m_eHitTypeBlowout);
        }
    }
    // A real normal completion (possibly an empty ordinary census) and
    // its original frame gate are the only source of a private secondary hit.
    m_oxrmp_secondary_frame=Device.dwFrame;
    m_oxrmp_secondary_time=Device.dwTimeGlobal;
    m_oxrmp_secondary_completed=true;
    oxrmp::managed_zone_native::secondary_pulse(*this);
}''')])
    }

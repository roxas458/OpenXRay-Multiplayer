"""One stock primary anomaly pulse, no ordinary private Feel::Touch enrollment."""
def edits(engine,prior):
    zone=engine/'src/xrGame/CustomZone.cpp'
    mosquito=engine/'src/xrGame/MosquitoBald.cpp'
    header=engine/'src/xrGame/MosquitoBald.h'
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
    return {
        header:patch(header,[(b'#include "CustomZone.h"',b'#include "CustomZone.h"\n#include "managed_zone_hooks.hpp"\nclass CPhysicsShellHolder;'),
            (b'    virtual void Affect(SZoneObjectInfo* O);',b'''    virtual void Affect(SZoneObjectInfo* O);
    // Shared original primary hit calculation; managed path only consumes the
    // exact condition receipt, never stock events, impulses, particles or map.
    bool OXRMP_PrimaryHit(CPhysicsShellHolder& target, Fvector& hit_dir, float& power, float& impulse);
    bool OXRMP_ManagedBlowout(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const;
    bool OXRMP_ManagedActiveContact(CActor& target);''')]),
        zone:patch(zone,[(b'#include "CustomZone.h"',b'#include "CustomZone.h"\n#include "managed_zone_hooks.hpp"'),
            (b'''        if (eZoneStateIdle == m_eZoneState)
            CheckForAwaking();''',b'''        // Stock contact census starts fresh every schedule pass. The
        // protected companion is never entered in Feel::Touch or ObjectInfoMap.
        // A genuine current accepted contact contributes only the ordinary
        // native active flag. The original state machine owns all phase events.
        if (!m_zone_flags.test(eZoneIsActive) && oxrmp::managed_zone_native::active_contact(*this))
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
    // Do not awaken the broader moving, scripted, one-shot, artefact-spawning
    // or secondary-hit behavior with a protected target. Exact type/ALife and
    // current solved owner are checked by the separate native bridge.
    if (!IsEnabled() || m_owner_id != u32(-1) || Device.dwPrecacheFrame ||
        m_bBlowoutOnce || (m_zone_flags.test(eUseSecondaryHit) || m_zone_flags.test(eSpawnBlowoutArtefacts) || m_zone_flags.test(eUseOnOffTime)) ||
        !target.g_Alive() || target.getDestroy() || !target.getReady() || target.H_Parent())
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
    switch (m_eHitTypeBlowout)
    {
    case ALife::eHitTypeBurn:
    case ALife::eHitTypeLightBurn:
    case ALife::eHitTypeChemicalBurn:
    case ALife::eHitTypeShock: break;
    default: return false;
    }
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
    return _valid(body.P) && sphere.intersect(body) && feel_touch_contact(&target);
}

bool CMosquitoBald::OXRMP_ManagedBlowout(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const
{
    if (m_dwAffectFrameNum != frame || Device.dwFrame != frame || Device.dwPrecacheFrame ||
        m_eZoneState != eZoneStateBlowout || m_owner_id != u32(-1) ||
        m_iPreviousStateTime < 0 || m_iStateTime <= m_iPreviousStateTime ||
        m_dwBlowoutExplosionTime < u32(m_iPreviousStateTime) || m_dwBlowoutExplosionTime >= u32(m_iStateTime))
        return false;
    // Only the original no-wound health/power stock condition types.
    switch (m_eHitTypeBlowout)
    {
    case ALife::eHitTypeBurn:
    case ALife::eHitTypeLightBurn:
    case ALife::eHitTypeChemicalBurn:
    case ALife::eHitTypeShock: break;
    default: return false;
    }
    pulse = {u32(m_iPreviousStateTime), u32(m_iStateTime), m_dwBlowoutExplosionTime, u16(m_eHitTypeBlowout),
        !!m_zone_flags.test(eIgnoreSmall), {m_fMaxPower, m_fAttenuation, m_fEffectiveRadius, m_fHitImpulseScale}};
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
}''')])
    }

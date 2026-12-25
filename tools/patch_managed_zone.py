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
    bool OXRMP_ManagedBlowout(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const;''')]),
        zone:patch(zone,[(b'#include "CustomZone.h"',b'#include "CustomZone.h"\n#include "managed_zone_hooks.hpp"'),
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
        mosquito:patch(mosquito,[(affect,b'''bool CMosquitoBald::OXRMP_ManagedBlowout(u32 frame, oxrmp::managed_zone_native::StockPulse& pulse) const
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

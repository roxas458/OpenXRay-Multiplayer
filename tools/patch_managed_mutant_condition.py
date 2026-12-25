"""Composed stock mutant condition lane; no generic private attacker/kill."""
def edits(engine, prior):
    game=engine/'src/xrGame'
    out={}
    def edit(name, old, new):
        path=game/name
        data=out.get(path,prior.get(path,path.read_bytes()))
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        a=old.replace(b'\n',nl);b=new.replace(b'\n',nl)
        if data.count(a)!=1:raise SystemExit('Unexpected managed mutant condition context: '+str(path))
        out[path]=data.replace(a,b,1)
    edit('GameObject.h',b'    void clear_callbacks() const;',b'''    void clear_callbacks() const;
    bool OXRMP_NoCombatCallbacks() const;''')
    edit('GameObject.cpp',b'void CGameObject::clear_callbacks() const',b'''bool CGameObject::OXRMP_NoCombatCallbacks() const
{
    if (!m_callbacks) return false;
    for (const auto type : {GameObject::eHit, GameObject::eDeath, GameObject::eActorBeforeDeath})
    {
        const auto it=m_callbacks->find(type);
        if (it!=m_callbacks->end() && it->second) return false;
    }
    return true;
}

void CGameObject::clear_callbacks() const''')
    edit('EntityCondition.h',b'struct SHit;',b'''struct SHit;
class CBaseMonster;
namespace oxrmp::managed_projectile {struct MutantCondition;}
''')
    edit('EntityCondition.h',b'    bool m_use_limping_state;',b'''    friend class CBaseMonster;
    bool OXRMP_PreviewMutantNoWound(const CEntityAlive&,const SHit&,float,float,oxrmp::managed_projectile::MutantCondition&) const;
    bool OXRMP_CommitMutantNoWound(CEntityAlive&,SHit&,const oxrmp::managed_projectile::MutantCondition&);
    bool m_use_limping_state;''')
    edit('EntityCondition.cpp',b'#include "EntityCondition.h"',b'''#include "EntityCondition.h"
#include "managed_projectile_stamp.hpp"''')
    edit('EntityCondition.cpp',b'CWound* CEntityCondition::ConditionHit(SHit* pHDS)',b'''bool CEntityCondition::OXRMP_PreviewMutantNoWound(const CEntityAlive& target,const SHit& hit,float hs,float ws,oxrmp::managed_projectile::MutantCondition& out) const
{
    if (m_object!=&target || typeid(*this)!=typeid(CEntityCondition) || !target.g_Alive() || !target.Local() ||
        !CanBeHarmed() || hit.hit_type!=ALife::eHitTypeFireWound || hit.who || hit.whoID || hit.weaponID || hit.add_wound ||
        hit.impulse!=0.f || m_pWho || m_iWhoID || !m_WoundVector.empty() || m_bIsBleeding || m_fRadiation!=0.f ||
        !m_booster_influences.empty() || m_fBoostFireWoundImmunity!=0.f ||
        m_fDeltaHealth!=0.f || m_fDeltaPower!=0.f || m_fDeltaRadiation!=0.f || m_fDeltaPsyHealth!=0.f ||
        m_fDeltaCircumspection!=0.f || m_fDeltaEntityMorale!=0.f ||
        !std::isfinite(Device.fTimeGlobal) || !std::isfinite(m_fInvulnerableTime) || Device.fTimeGlobal<=m_fInvulnerableTime)
        return false;
    // Same stock outfit path, no new armor/wear callbacks.
    if (auto* owner=smart_cast<CInventoryOwner*>(m_object))
        if (owner->inventory().ItemFromSlot(OUTFIT_SLOT) || owner->inventory().ItemFromSlot(HELMET_SLOT)) return false;
    const float hp=GetHealth(), power=GetPower(), health_max=GetMaxHealth(), power_max=GetMaxPower();
    const float immunity=GetHitImmunity(ALife::eHitTypeFireWound)-m_fBoostFireWoundImmunity;
    if (!std::isfinite(hp)||!std::isfinite(power)||!std::isfinite(health_max)||!std::isfinite(power_max)||
        hp<=0.f||hp>health_max||power<0.f||power>power_max||power_max<=0.f||
        !std::isfinite(immunity)||immunity<=0.f||!std::isfinite(m_fHealthHitPart)||m_fHealthHitPart<=0.f||
        !std::isfinite(m_fPowerHitPart)||m_fPowerHitPart<0.f||!std::isfinite(hs)||hs<=0.f||!std::isfinite(ws)||ws<0.f||
        !std::isfinite(hit.power)||hit.power<=0.f||!std::isfinite(hit.armor_piercing)||hit.armor_piercing<0.f) return false;
    // Pinned ConditionHit FireWound case in exact multiplication order.
    // Preview only; actual mutation always calls ConditionHit.
    float effective=hit.power; effective*=immunity;
    const float lost=effective*m_fHealthHitPart*hs, power_loss=effective*m_fPowerHitPart;
    const float after_hp=hp-lost, after_power=std::max(0.f,power-power_loss);
    if (!std::isfinite(lost)||!std::isfinite(power_loss)||lost<=0.f||power_loss<0.f||!std::isfinite(after_hp)||after_hp<=0.f||after_hp>=hp||!std::isfinite(after_power)) return false;
    out={hp,power,after_hp,after_power,hit.power,hit.armor_piercing,hs,ws,lost,power_loss};
    return out.valid();
}

bool CEntityCondition::OXRMP_CommitMutantNoWound(CEntityAlive& target,SHit& hit,const oxrmp::managed_projectile::MutantCondition& expected)
{
    oxrmp::managed_projectile::MutantCondition now{};
    if (!OXRMP_PreviewMutantNoWound(target,hit,expected.hit_scale,expected.wound_scale,now)||!now.same(expected)) return false;
    const float old_hit=m_fHitBoneScale,old_wound=m_fWoundBoneScale,old_lost=m_fHealthLost,old_dt=m_fDeltaTime,old_invul=m_fInvulnerableTime;
    const auto restore=[&]{
        // Preflight verified no existing wounds/pending effects. No stock
        // StartBloodDrops or callback was invoked, so new local state has inverse.
        ClearWounds();m_pWho=nullptr;m_iWhoID=0;m_fDeltaHealth=0.f;m_fDeltaPower=0.f;
        SetHealth(now.before_health);m_fPower=now.before_power;m_fHitBoneScale=old_hit;
        m_fWoundBoneScale=old_wound;m_fHealthLost=old_lost;m_fDeltaTime=old_dt;m_fInvulnerableTime=old_invul;
    };
    // First write: native stock condition path. Never invoke generic
    // CEntity::Hit/Die, Lua or persistent protected attacker attribution.
    m_fHitBoneScale=now.hit_scale; m_fWoundBoneScale=now.wound_scale;
    CWound* wound=ConditionHit(&hit);
    if (wound || !m_WoundVector.empty() || m_pWho || m_iWhoID || m_fHealthLost!=now.health_loss ||
        m_fDeltaHealth!=-now.health_loss || m_fDeltaPower!=-now.power_loss) {restore();return false;}
    SetConditionDeltaTime(0.f);
    OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    if (!target.g_Alive()||GetHealth()!=now.after_health||GetPower()!=now.after_power||m_pWho||m_iWhoID||!m_WoundVector.empty()){restore();return false;}
    return true;
}

CWound* CEntityCondition::ConditionHit(SHit* pHDS)''')
    edit('ai/monsters/basemonster/base_monster.h',b'class anti_aim_ability;',b'''class anti_aim_ability;
namespace oxrmp::managed_projectile {struct MutantCondition;enum class MutantCommit : unsigned char;}
namespace oxrmp::managed_projectile_native {class TargetReceiver;}''')
    edit('ai/monsters/basemonster/base_monster.h',b'    bool has_protections_sect{};',b'''    bool has_protections_sect{};
    friend class oxrmp::managed_projectile_native::TargetReceiver;
    void OXRMP_StockSkin(SHit*);
    bool OXRMP_PlanGuestCondition(const SHit&,oxrmp::managed_projectile::MutantCondition&);
    oxrmp::managed_projectile::MutantCommit OXRMP_CommitGuestCondition(const SHit&,const oxrmp::managed_projectile::MutantCondition&);''')
    edit('ai/monsters/basemonster/base_monster.cpp',b'#include "base_monster.h"',b'''#include "base_monster.h"
#include "managed_projectile_stamp.hpp"
#include "ai/monsters/boar/boar.h"
#include "Include/xrRender/Kinematics.h"''')
    # Share exact pinned ordinary Hit skin calculation, preserve stock order.
    start=b'    if (pHDS->hit_type == ALife::eHitTypeFireWound && has_protections_sect)'
    stop=b'    inherited::Hit(pHDS);\n}'
    target=game/'ai/monsters/basemonster/base_monster.cpp'
    data=out[target]
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    s=data.index(start); e=data.index(stop.replace(b'\n',nl),s)
    skin=data[s:e]
    if data.count(skin)!=1:raise SystemExit('Unexpected stock skin block')
    out[target]=data.replace(skin,b'    OXRMP_StockSkin(pHDS);'+nl,1)
    edit('ai/monsters/basemonster/base_monster.cpp',b'void CBaseMonster::PHHit(SHit& H)',b'''void CBaseMonster::OXRMP_StockSkin(SHit* pHDS)
{
'''+skin.replace(nl,b'\n')+b'''}

bool CBaseMonster::OXRMP_PlanGuestCondition(const SHit& actual,oxrmp::managed_projectile::MutantCondition& result)
{
    // Closed native class; special species override Hit. No bypass of an
    // active stock critical-wound accumulator.
    if (typeid(*this)!=typeid(CAI_Boar) || !is_spawned() || !Local() || !getReady() || getDestroy() || !g_Alive() ||
        invulnerable() || critically_wounded() || !std::isfinite(m_critical_wound_threshold) || m_critical_wound_threshold>=0.f ||
        story_id()!=INVALID_STORY_ID || !OXRMP_NoCombatCallbacks() || actual.hit_type!=ALife::eHitTypeFireWound ||
        actual.who || actual.whoID || actual.weaponID || actual.impulse!=0.f || !actual.add_wound ||
        !std::isfinite(actual.power)||actual.power<=0.f||!std::isfinite(actual.armor_piercing)||actual.armor_piercing<0.f ||
        !has_protections_sect||!std::isfinite(m_fSkinArmor)||m_fSkinArmor<0.f||!std::isfinite(m_fHitFracMonster)||m_fHitFracMonster<0.f||m_fHitFracMonster>1.f) return false;
    auto* rig=Visual()?Visual()->dcast_PKinematics():nullptr;
    if (!rig || actual.boneID>=rig->LL_BoneCount() || !rig->LL_GetBoneVisible(actual.boneID)) return false;
    SHit hit=actual;OXRMP_StockSkin(&hit);
    if (hit.add_wound) return false; // penetration/wound/bleed needs separate durable attribution
    float hs{},ws{};CDamageManager::HitScale(hit.boneID,hs,ws,hit.aim_bullet);
    return conditions().OXRMP_PreviewMutantNoWound(*this,hit,hs,ws,result);
}

oxrmp::managed_projectile::MutantCommit CBaseMonster::OXRMP_CommitGuestCondition(const SHit& actual,const oxrmp::managed_projectile::MutantCondition& expected)
{
    using namespace oxrmp::managed_projectile;
    MutantCondition current{};
    if (!OXRMP_PlanGuestCondition(actual,current)||!current.same(expected)) return MutantCommit::denied;
    SHit hit=actual;OXRMP_StockSkin(&hit);
    // Only the future exact owner-frame TargetReceiver may call this,
    // after reserving the genuine source/target transaction. Fault != retry.
    return conditions().OXRMP_CommitMutantNoWound(*this,hit,current)?MutantCommit::applied:MutantCommit::fault;
}

void CBaseMonster::PHHit(SHit& H)''')
    return out

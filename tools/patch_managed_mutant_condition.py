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
    for (const auto type : {GameObject::eHit, GameObject::eDeath, GameObject::eActorBeforeDeath, GameObject::eSound})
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
        !std::isfinite(hit.impulse)||hit.impulse<0.f || m_pWho || m_iWhoID || !m_WoundVector.empty() || m_bIsBleeding || m_fRadiation!=0.f ||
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
    const float raw_hp=hp-lost;
    if(!std::isfinite(lost)||!std::isfinite(power_loss)||lost<=0.f||power_loss<0.f||!std::isfinite(raw_hp)||
       !std::isfinite(m_fKillHitTreshold)||!std::isfinite(m_fLastChanceHealth)||!std::isfinite(m_fInvulnerableTimeDelta)||
       m_fInvulnerableTimeDelta<0.f)return false;
    // The pinned stock OXRMP_CommitHealthPowerDeltas branch may leave
    // last-chance health instead of death; reflect it, never infer from
    // raw projectile power. Apply the same stock health/power clamps.
    float expected_health=raw_hp;
    if(hp>m_fKillHitTreshold&&raw_hp<0.f){
        if(!std::isfinite(Device.fTimeGlobal+m_fInvulnerableTimeDelta))return false;
        expected_health=m_fLastChanceHealth;
    }
    const float after_hp=(std::max)(MIN_HEALTH,(std::min)(health_max,expected_health)), after_power=(std::max)(0.f,power-power_loss);
    if(!std::isfinite(after_hp)||after_hp>=hp||!std::isfinite(after_power))return false;
    out={hp,power,after_hp,after_power,hit.power,hit.armor_piercing,hs,ws,lost,power_loss,hit.impulse};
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
    if (bool(target.g_Alive())==now.terminal()||GetHealth()!=now.after_health||GetPower()!=now.after_power||m_pWho||m_iWhoID||!m_WoundVector.empty()){restore();return false;}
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
#include "managed_mutant_species_native.hpp"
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
    // Closed original factory classes sharing the same native Hit.
    // No bypass of special/scripted controls or critical-wound accumulator.
    if (!oxrmp::managed_projectile_native::mutant_species::ready(*this) || !is_spawned() || !Local() || !getReady() || getDestroy() || !g_Alive() ||
        invulnerable() || critically_wounded() || !std::isfinite(m_critical_wound_threshold) || m_critical_wound_threshold>=0.f ||
        story_id()!=INVALID_STORY_ID || !OXRMP_NoCombatCallbacks() || actual.hit_type!=ALife::eHitTypeFireWound ||
        actual.who || actual.whoID || actual.weaponID || !std::isfinite(actual.impulse)||actual.impulse<0.f || !actual.add_wound || !_valid(actual.dir)||!_valid(actual.p_in_bone_space)||!fsimilar(actual.dir.square_magnitude(),1.f,EPS_L) ||
        !std::isfinite(actual.power)||actual.power<=0.f||!std::isfinite(actual.armor_piercing)||actual.armor_piercing<0.f ||
        !has_protections_sect||!std::isfinite(m_fSkinArmor)||m_fSkinArmor<0.f||!std::isfinite(m_fHitFracMonster)||m_fHitFracMonster<0.f||m_fHitFracMonster>1.f) return false;
    if(!m_pPhysics_support||!m_pPhysics_support->OXRMP_ManagedNonlethalReady(this)||!m_anim_base||!anim().OXRMP_ManagedHitFXReady()||!_valid(XFORM()))return false;
    Fvector cross;cross.crossproduct(XFORM().i,XFORM().j);const float det=cross.dotproduct(XFORM().k);
    if(!std::isfinite(det)||std::abs(det)<=EPS_L)return false;
    auto* rig=Visual()?Visual()->dcast_PKinematics():nullptr;
    if (!rig || actual.boneID>=rig->LL_BoneCount() || !rig->LL_GetBoneVisible(actual.boneID)) return false;
    SHit hit=actual;OXRMP_StockSkin(&hit);
    if (hit.add_wound) return false; // penetration/wound/bleed needs separate durable attribution
    float hs{},ws{};CDamageManager::HitScale(hit.boneID,hs,ws,hit.aim_bullet);
    return conditions().OXRMP_PreviewMutantNoWound(*this,hit,hs,ws,result)&&
        (!result.terminal()||(oxrmp::managed_projectile_native::mutant_species::terminal(*this)&&OXRMP_ManagedFatalReady()));
}

oxrmp::managed_projectile::MutantCommit CBaseMonster::OXRMP_CommitGuestCondition(const SHit& actual,const oxrmp::managed_projectile::MutantCondition& expected)
{
    using namespace oxrmp::managed_projectile;
    MutantCondition current{};
    if (!OXRMP_PlanGuestCondition(actual,current)||!current.same(expected)) return MutantCommit::denied;
    SHit hit=actual;OXRMP_StockSkin(&hit);
    // Only the future exact owner-frame TargetReceiver may call this,
    // after reserving the genuine source/target transaction. Fault != retry.
    if(current.terminal())OXRMP_SetManagedFatalPending(true);
    if(!conditions().OXRMP_CommitMutantNoWound(*this,hit,current)||!m_pPhysics_support||!OXRMP_NoCombatCallbacks()){
        // Stock condition restored a living body or the admitted actual
        // terminal state is unresolved; never synthesize its killer.
        if(g_Alive()&&current.terminal())OXRMP_SetManagedFatalPending(false);
        return MutantCommit::fault;
    }
    if(current.terminal()){
        // Complete the original physical death immediately, before the stock
        // scheduler can misattribute the dead body to itself. No generic Die.
        const bool observed=OXRMP_CommitGuestFatalLifecycle(hit)&&conditions().GetPower()==current.after_power;
        if(observed)OXRMP_SetManagedFatalPending(false);
        return observed?MutantCommit::applied:MutantCommit::fault;
    }
    if(!m_pPhysics_support->OXRMP_ManagedNonlethalReady(this))return MutantCommit::fault;
    // Exact ordinary CEntity::Hit ordering, sanitized source only. Stock
    // inherited HitSignal plays actual damage FX/sound, morale and null hit memory;
    // stock PHHit stores the actual sanitized hit for native physics.
    Fmatrix inv;inv.invert(XFORM());Fvector local;inv.transform_dir(local,hit.dir);local.invert();
    if(!_valid(local))return MutantCommit::fault;
    HitSignal(current.health_loss,local,nullptr,hit.boneID);
    if(!g_Alive()||!m_pPhysics_support->OXRMP_ManagedNonlethalReady(this))return MutantCommit::fault;
    PHHit(hit);
    return g_Alive()&&GetfHealth()==current.after_health&&conditions().GetPower()==current.after_power&&m_pPhysics_support->OXRMP_ManagedNonlethalObserved(this,hit)?MutantCommit::applied:MutantCommit::fault;
}

void CBaseMonster::PHHit(SHit& H)''')
    edit('CharacterPhysicsSupport.h',b'    void in_Hit(SHit& H, bool is_killing = false);',b'''    void in_Hit(SHit& H, bool is_killing = false);
    bool OXRMP_ManagedNonlethalReady(const CEntityAlive*) const noexcept;
    bool OXRMP_ManagedNonlethalObserved(const CEntityAlive*,const SHit&) const noexcept;''')
    edit('CharacterPhysicsSupport.cpp',b'void CCharacterPhysicsSupport::in_Hit(SHit& H, bool is_killing)',b'''bool CCharacterPhysicsSupport::OXRMP_ManagedNonlethalReady(const CEntityAlive* owner) const noexcept
{
    return owner==&m_EntityAlife&&owner->g_Alive()&&m_eType==etBitting&&m_eState==esAlive&&
        !m_flags.test(fl_block_hit)&&!m_flags.test(fl_death_anim_on)&&!m_pPhysicsShell&&!m_interactive_motion&&
        m_PhysicMovementControl&&m_PhysicMovementControl->CharacterExist();
}

bool CCharacterPhysicsSupport::OXRMP_ManagedNonlethalObserved(const CEntityAlive* owner,const SHit& h) const noexcept
{
    const auto& a=m_sv_hit;
    return OXRMP_ManagedNonlethalReady(owner)&&a.is_valide()&&!a.who&&!a.whoID&&!a.weaponID&&
        a.hit_type==h.hit_type&&a.power==h.power&&a.impulse==h.impulse&&a.boneID==h.boneID&&a.armor_piercing==h.armor_piercing&&a.add_wound==h.add_wound&&a.aim_bullet==h.aim_bullet&&
        a.dir.x==h.dir.x&&a.dir.y==h.dir.y&&a.dir.z==h.dir.z&&a.p_in_bone_space.x==h.p_in_bone_space.x&&a.p_in_bone_space.y==h.p_in_bone_space.y&&a.p_in_bone_space.z==h.p_in_bone_space.z;
}

void CCharacterPhysicsSupport::in_Hit(SHit& H, bool is_killing)''')
    edit('ai/monsters/control_animation_base.h',b'    void FX_Play(EHitSide side, float amount);',b'''    void FX_Play(EHitSide side, float amount);
    bool OXRMP_ManagedHitFXReady() const;''')
    edit('ai/monsters/control_animation_base.cpp',b'void CControlAnimationBase::FX_Play(EHitSide side, float amount)',b'''bool CControlAnimationBase::OXRMP_ManagedHitFXReady() const
{
    const auto index=static_cast<std::size_t>(cur_anim_info().get_motion());
    if(!m_object||index>=m_anim_storage.size()||!m_anim_storage[index]||!m_object->Visual())return false;
    auto* rig=smart_cast<IKinematicsAnimated*>(m_object->Visual());if(!rig)return false;
    const auto& fx=m_anim_storage[index]->fxs;
    for (const auto* name : {fx.front.c_str(),fx.back.c_str(),fx.left.c_str(),fx.right.c_str()})
        if(name&&*name&&!rig->ID_FX_Safe(name).valid())return false;
    return true;
}

void CControlAnimationBase::FX_Play(EHitSide side, float amount)''')
    # Separate stock corpse mechanics from the generic raw killer event.
    # No ordinary death path changes; the native receiver is still unarmed.
    edit('Entity.h',b'private:\n    bool m_registered_member;',b'''protected:
    void OXRMP_StockDeathBody();
    bool OXRMP_DeathBodyReady() const;
    bool OXRMP_DeathBodyObserved() const;
    bool OXRMP_ManagedFatalPending() const noexcept{return m_oxrmp_fatal_pending;}
    void OXRMP_SetManagedFatalPending(bool pending) noexcept{m_oxrmp_fatal_pending=pending;}
private:
    bool m_oxrmp_fatal_pending=false; // only this actual body; never serialized
    bool OXRMP_DeathMembership(bool expected) const;
    bool m_registered_member;''')
    edit('Entity.cpp',b'void CEntity::Die(IGameObject* who)\n{',b'''bool CEntity::OXRMP_DeathMembership(bool expected) const
{
    if (!IsGameTypeSingle() || !g_pGameLevel || m_registered_member!=expected ||
        g_Team()<0 || g_Squad()<0 || g_Group()<0) return false;
    const auto& teams=Level().seniority_holder().teams();
    const auto t=static_cast<size_t>(g_Team()),s=static_cast<size_t>(g_Squad()),g=static_cast<size_t>(g_Group());
    if(t>=teams.size()||!teams[t])return false;
    const auto& squads=teams[t]->squads();
    if(s>=squads.size()||!squads[s])return false;
    const auto& groups=squads[s]->groups();
    if(g>=groups.size()||!groups[g])return false;
    const auto& members=groups[g]->members();
    return std::count(members.begin(),members.end(),this)==(expected?1:0);
}
bool CEntity::OXRMP_DeathBodyReady() const
{
    return Local() && !getDestroy() && getReady() && !GetLevelDeathTime() && !GetGameDeathTime() &&
        m_killer_id==u16(-1) && Device.dwTimeGlobal && OXRMP_DeathMembership(true);
}
bool CEntity::OXRMP_DeathBodyObserved() const
{
    return Local() && !getDestroy() && getReady() && !g_Alive() && GetfHealth()==-1.f &&
        GetLevelDeathTime() && GetGameDeathTime() && m_killer_id==u16(-1) && OXRMP_DeathMembership(false);
}
void CEntity::Die(IGameObject* who)
{
    OXRMP_StockDeathBody();
}
void CEntity::OXRMP_StockDeathBody()
{''')
    # The protected CoP companion never enters stock net_Spawn or a stock
    # seniority group. Initialize its native death metadata at construction;
    # normal constructors and public stock KillEntity/Die/GE_DIE are unchanged.
    edit('Entity.h',b'class CEntity :',b'namespace oxrmp::native_guest { class HostParticipant; }\nclass CEntity :')
    edit('Entity.h',b'    ALife::_OBJECT_ID m_killer_id;',b'''    friend class oxrmp::native_guest::HostParticipant;
    bool OXRMP_CoPSurgeTerminalReady() const;
    bool OXRMP_CoPSurgeSelfDeath();
    void OXRMP_StockKillerAndTime(u16);
    void OXRMP_StockTerminalHealth();
    ALife::_OBJECT_ID m_killer_id;''')
    edit('Entity.cpp',b'    m_killer_id = whoID;\n\n    set_death_time();',b'    OXRMP_StockKillerAndTime(whoID);')
    edit('Entity.cpp',b'    set_ready_to_save();\n    SetfHealth(-1.f);',b'    set_ready_to_save();\n    OXRMP_StockTerminalHealth();')
    edit('Entity.cpp',b'void CEntity::OXRMP_StockDeathBody()',b'''void CEntity::OXRMP_StockKillerAndTime(u16 whoID)
{
    m_killer_id = whoID;
    set_death_time();
}
void CEntity::OXRMP_StockTerminalHealth()
{
    SetfHealth(-1.f);
}
bool CEntity::OXRMP_CoPSurgeTerminalReady() const
{
    // A privately registered real solver body is deliberately NOT a public
    // stock actor. No host death callback, public corpse or global GE_DIE.
    return g_pGameLevel && Level().bReady && g_actor && g_actor!=this &&
        Level().Objects.OXRMP_ExactHostParticipant(this) && Level().Objects.net_Find(ID())==nullptr &&
        !getReady() && !getDestroy() && !is_spawned() && !m_registered_member &&
        !psActorFlags.test(AF_GODMODE) && g_Alive() && !GetLevelDeathTime() && !GetGameDeathTime() &&
        m_killer_id==u16(-1) && ID()!=0 && ID()!=u16(-1) && Device.dwTimeGlobal &&
        ai().get_alife() && ai().alife().time_manager().game_time() && OXRMP_NoCombatCallbacks();
}
bool CEntity::OXRMP_CoPSurgeSelfDeath()
{
    if(!OXRMP_CoPSurgeTerminalReady())return false;
    // The same killer/timestamp and health operations as stock self-kill.
    // The existing exact terminal ACK immediately requests whole-party
    // rollback; don't drop items or send a death packet for an invisible ID.
    OXRMP_StockKillerAndTime(ID());
    OXRMP_StockTerminalHealth();
    return !g_Alive() && GetfHealth()==-1.f && m_killer_id==ID() && !m_registered_member &&
        GetLevelDeathTime()==Device.dwTimeGlobal && GetGameDeathTime()==ai().alife().time_manager().game_time();
}
void CEntity::OXRMP_StockDeathBody()''')
    # If the admitted native terminal operation faults after HP crossed
    # zero but before the original local death timestamp, preserve its
    # uncertainty. The ordinary self-kill fallback must not manufacture a
    # killer while the previous verified checkpoint is required.
    edit('Entity.cpp',b'    if (Local() && !g_Alive() && !AlreadyDie() && (m_killer_id == ALife::_OBJECT_ID(-1)))',b'    if (Local() && !g_Alive() && !AlreadyDie() && !OXRMP_ManagedFatalPending() && (m_killer_id == ALife::_OBJECT_ID(-1)))')
    edit('Entity.cpp',b'    m_level_death_time = 0;\n    m_game_death_time = 0;',b'    m_level_death_time = 0;\n    m_game_death_time = 0;\n    m_oxrmp_fatal_pending=false;')
    edit('entity_alive.cpp',b'    if (Local() && !g_Alive() && !AlreadyDie())',b'    if (Local() && !g_Alive() && !AlreadyDie() && !OXRMP_ManagedFatalPending())')
    edit('entity_alive.h',b'    virtual void Die(IGameObject* who);',b'''    virtual void Die(IGameObject* who);
protected:
    void OXRMP_StockDeathPhysical();
public:''')
    edit('entity_alive.cpp',b'    // disable react to sound\n    ISpatial* self = smart_cast<ISpatial*>(this);',b'''    OXRMP_StockDeathPhysical();
}
void CEntityAlive::OXRMP_StockDeathPhysical()
{
    // disable react to sound
    ISpatial* self = smart_cast<ISpatial*>(this);''')
    # Original scenes keep their scheduler policy, bounds and work budget.
    # This fixture only narrows the stock camera-based distance for living
    # authoritative creatures in a current party, before the next AI tick.
    edit('CustomMonster.h',b'    virtual void shedule_Update(u32 DT);',b'''    virtual void shedule_Update(u32 DT);
    float shedule_Scale() const override;''')
    edit('CustomMonster.cpp',b'#include "CustomMonster.h"',b'''#include "CustomMonster.h"
#include "managed_ai_attention_hooks.hpp"''')
    edit('CustomMonster.cpp',b'void CCustomMonster::shedule_Update(u32 DT)',b'''float CCustomMonster::shedule_Scale() const
{
    return oxrmp::managed_ai_attention_native::schedule_scale(*this,inherited::shedule_Scale());
}

void CCustomMonster::shedule_Update(u32 DT)''')
    edit('CustomMonster.h',b'    virtual void Die(IGameObject* who);',b'''    virtual void Die(IGameObject* who);
protected:
    void OXRMP_StockDeathVisibility();
public:''')
    edit('CustomMonster.cpp',b'    inherited::Die(who);\n    // Level().RemoveMapLocationByID(this->ID());',b'''    inherited::Die(who);
    OXRMP_StockDeathVisibility();
}
void CCustomMonster::OXRMP_StockDeathVisibility()
{
    // Level().RemoveMapLocationByID(this->ID());''')
    edit('ai/monsters/ai_monster_squad.h',b'    void RemoveMember(CEntity* pE);',b'''    void RemoveMember(CEntity* pE);
    bool OXRMP_MemberState(const CEntity*,bool expected) const;''')
    edit('ai/monsters/ai_monster_squad.cpp',b'void CMonsterSquad::RemoveMember(CEntity* pE)',b'''bool CMonsterSquad::OXRMP_MemberState(const CEntity* e,bool expected) const
{
    const bool goal=m_goals.find(const_cast<CEntity*>(e))!=m_goals.end();
    const bool command=m_commands.find(e)!=m_commands.end();
    return e && goal==expected && command==expected && (expected||leader!=e);
}

void CMonsterSquad::RemoveMember(CEntity* pE)''')
    edit('ai/monsters/ai_monster_squad_manager.h',b'    void remove_member(u8 team_id, u8 squad_id, u8 group_id, CEntity* e);',b'''    void remove_member(u8 team_id, u8 squad_id, u8 group_id, CEntity* e);
    bool OXRMP_MemberState(const CEntity*,bool expected) const;''')
    edit('ai/monsters/ai_monster_squad_manager.cpp',b'void CMonsterSquadManager::remove_member(u8 team_id, u8 squad_id, u8 group_id, CEntity* e)',b'''bool CMonsterSquadManager::OXRMP_MemberState(const CEntity* e,bool expected) const
{
    if(!e||e->g_Team()<0||e->g_Squad()<0||e->g_Group()<0)return false;
    const auto t=static_cast<size_t>(e->g_Team()),s=static_cast<size_t>(e->g_Squad()),g=static_cast<size_t>(e->g_Group());
    return t<team.size()&&s<team[t].size()&&g<team[t][s].size()&&team[t][s][g]&&
        team[t][s][g]->OXRMP_MemberState(e,expected);
}

void CMonsterSquadManager::remove_member(u8 team_id, u8 squad_id, u8 group_id, CEntity* e)''')
    edit('CharacterPhysicsSupport.h',b'    bool OXRMP_ManagedNonlethalObserved(const CEntityAlive*,const SHit&) const noexcept;',b'''    bool OXRMP_ManagedNonlethalObserved(const CEntityAlive*,const SHit&) const noexcept;
    bool OXRMP_ManagedFatalReady(const CEntityAlive*) const noexcept;
    bool OXRMP_ManagedFatalPrime(const CEntityAlive*,SHit&) noexcept;
    bool OXRMP_ManagedFatalObserved(const CEntityAlive*) const noexcept;''')
    edit('CharacterPhysicsSupport.cpp',b'const u32 hit_valide_time = 1000;',b'''const u32 hit_valide_time = 1000;
bool CCharacterPhysicsSupport::OXRMP_ManagedFatalReady(const CEntityAlive* owner) const noexcept
{
    auto* world=physics_world();
    if(!world||world->Processing()||psDeviceFlags.test(mtPhysics)||!OXRMP_ManagedNonlethalReady(owner)||
        !Device.dwTimeGlobal||Device.dwTimeGlobal>u32(-1)-hit_valide_time||
        m_EntityAlife.animation_movement_controlled()||!m_EntityAlife.Visual())return false;
    // Ordinary stock CreateShell lazily constructs the physics skeleton.
    // Prove the existing actual rig; do not require a separate prebuilt corpse.
    auto* bones=m_EntityAlife.Visual()->dcast_PKinematics();
    auto* rig=m_EntityAlife.Visual()->dcast_PKinematicsAnimated();
    return bones&&bones->LL_BoneCount()&&bones->LL_GetBoneRoot()<bones->LL_BoneCount()&&rig&&rig->ID_Cycle_Safe("death_init").valid();
}
bool CCharacterPhysicsSupport::OXRMP_ManagedFatalPrime(const CEntityAlive* owner,SHit& h) noexcept
{
    auto* world=physics_world();
    if(!world||world->Processing()||psDeviceFlags.test(mtPhysics)||owner!=&m_EntityAlife||owner->g_Alive()||
        m_eType!=etBitting||m_eState!=esAlive||m_pPhysicsShell||
        !m_PhysicMovementControl||!m_PhysicMovementControl->CharacterExist()||
        m_flags.test(fl_block_hit)||m_flags.test(fl_death_anim_on)||m_interactive_motion||
        !Device.dwTimeGlobal||Device.dwTimeGlobal>u32(-1)-hit_valide_time||
        h.who||h.whoID||h.weaponID||!h.is_valide()||h.hit_type!=ALife::eHitTypeFireWound)return false;
    // Stock in_Hit first stores the actual sanitized hit. Because native
    // condition is already dead, it does not apply a living-body impulse.
    in_Hit(h,false);
    return m_sv_hit.is_valide()&&!m_sv_hit.who&&!m_sv_hit.whoID&&!m_sv_hit.weaponID&&
        m_hit_valide_time==Device.dwTimeGlobal+hit_valide_time&&m_eState==esAlive&&!m_pPhysicsShell&&
        m_PhysicMovementControl->CharacterExist();
}
bool CCharacterPhysicsSupport::OXRMP_ManagedFatalObserved(const CEntityAlive* owner) const noexcept
{
    return owner==&m_EntityAlife&&!owner->g_Alive()&&m_eType==etBitting&&m_eState==esDead&&
        m_pPhysicsShell&&m_pPhysicsShell->isFullActive()&&!m_physics_skeleton&&
        m_PhysicMovementControl&&!m_PhysicMovementControl->CharacterExist()&&
        m_sv_hit.is_valide()&&!m_sv_hit.who&&!m_sv_hit.whoID&&!m_sv_hit.weaponID;
}''')
    edit('ai/monsters/basemonster/base_monster.h',b'    void OXRMP_StockSkin(SHit*);',b'''    void OXRMP_StockSkin(SHit*);
    void OXRMP_StockDeathBefore();
    void OXRMP_StockDeathAfter(bool anomaly);
    bool OXRMP_ManagedFatalReady();
    bool OXRMP_ManagedFatalObserved();
    bool OXRMP_CommitGuestFatalLifecycle(SHit&);''')
    edit('ai/monsters/basemonster/base_monster.cpp',b'void CBaseMonster::Die(IGameObject* who)\n{',b'''void CBaseMonster::Die(IGameObject* who)
{
    OXRMP_StockDeathBefore();
    inherited::Die(who);
    OXRMP_StockDeathAfter(is_special_killer(who));
}

void CBaseMonster::OXRMP_StockDeathBefore()
{''')
    edit('ai/monsters/basemonster/base_monster.cpp',b'    inherited::Die(who);\n\n    if (is_special_killer(who))',b'''}
void CBaseMonster::OXRMP_StockDeathAfter(bool anomaly)
{
    if (anomaly)''')
    edit('ai/monsters/basemonster/base_monster.cpp',b'void CBaseMonster::Hit(SHit* pHDS)',b'''bool CBaseMonster::OXRMP_ManagedFatalReady()
{
    if(!oxrmp::managed_projectile_native::mutant_species::terminal(*this)||
        !oxrmp::managed_projectile_native::mutant_species::ready(*this)||!g_Alive()||story_id()!=INVALID_STORY_ID||
        !OXRMP_NoCombatCallbacks()||!OXRMP_DeathBodyReady()||!StateMan||m_anti_aim||
        (m_controlled&&m_controlled->is_under_control())||!m_pPhysics_support||
        !g_monster_squad)return false;
    return m_pPhysics_support->OXRMP_ManagedFatalReady(this)&&monster_squad().OXRMP_MemberState(this,true);
}
bool CBaseMonster::OXRMP_ManagedFatalObserved()
{
    return oxrmp::managed_projectile_native::mutant_species::terminal(*this)&&OXRMP_NoCombatCallbacks()&&OXRMP_DeathBodyObserved()&&
        g_monster_squad&&monster_squad().OXRMP_MemberState(this,false)&&m_pPhysics_support&&
        m_pPhysics_support->OXRMP_ManagedFatalObserved(this);
}
bool CBaseMonster::OXRMP_CommitGuestFatalLifecycle(SHit& hit)
{
    // Only the eventual exact TargetReceiver may call this after the
    // actual stock condition crossed zero under a reserved transaction.
    // No synthesized killer event, actor0 credit, or invented death script.
    if(!oxrmp::managed_projectile_native::mutant_species::terminal(*this)||
        !oxrmp::managed_projectile_native::mutant_species::ordinary_controls(*this)||g_Alive()||story_id()!=INVALID_STORY_ID||
        !OXRMP_NoCombatCallbacks()||!OXRMP_DeathBodyReady()||!StateMan||m_anti_aim||
        (m_controlled&&m_controlled->is_under_control())||!m_pPhysics_support||
        !g_monster_squad||!monster_squad().OXRMP_MemberState(this,true)||
        !m_pPhysics_support->OXRMP_ManagedFatalPrime(this,hit))return false;
    OXRMP_StockDeathBefore();
    OXRMP_StockDeathBody();
    OXRMP_StockDeathPhysical();
    OXRMP_StockDeathVisibility();
    OXRMP_StockDeathAfter(false);
    return OXRMP_ManagedFatalObserved();
}

void CBaseMonster::Hit(SHit* pHDS)''')
    return out

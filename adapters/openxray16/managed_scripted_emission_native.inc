#include "managed_scripted_emission.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::scripted_emission_ready(const CCustomOutfit* armor){
    auto* level=anchor();return level&&level->game&&OnServer()&&GameID()==eGameIDSingle&&active_body_intact()&&actor_&&
        actor_->GetOutfit()==armor&&(!armor||armor==committed_jacket())&&
        (!wound_clock_bound_||damage_wound_owner(armor))&&prepare_damage_difficulty()&&actor_->conditions().OXRMP_ScriptedEmissionReady(actor_,wound_clock_bound_,armor);
}
bool HostParticipant::apply_scripted_emission(float loss,managed_scripted_emission::Readback& out){
    return scripted_emission_ready()&&actor_->conditions().OXRMP_CommitScriptedEmission(actor_,loss,out.before,out.after,out.invulnerable,wound_clock_bound_);
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
bool HostParticipant::cop_terminal_ready(u64 step){
#ifdef ACTOR_BEFORE_DEATH_CALLBACK
    // Do not skip modded actor-before-death logic which can veto the kill.
    (void)step;return false;
#else
    u64 actual{};return step&&body_native_exact(actual)&&step==actual&&scripted_emission_ready(committed_jacket())&&
        actor_->OXRMP_CoPSurgeTerminalReady();
#endif
}
bool HostParticipant::apply_cop_terminal(u64 step,managed_scripted_emission::Readback& out){
    if(!cop_terminal_ready(step))return false;
    out.before=actor_->GetfHealth();out.invulnerable=actor_->conditions().m_fInvulnerableTime;
    if(!std::isfinite(out.invulnerable)||!actor_->OXRMP_CoPSurgeSelfDeath())return false;
    out.after=actor_->GetfHealth();return !actor_->g_Alive()&&out.after==-1.f&&actor_->killer_id()==actor_->ID()&&
        actor_->GetLevelDeathTime()==Device.dwTimeGlobal&&actor_->GetGameDeathTime()!=0;
}
bool HostParticipant::cop_marked_ready(u64 step){
    namespace se=managed_scripted_emission;
    u64 actual{};
    if(!step||!body_native_exact(actual)||step!=actual||!scripted_emission_ready(committed_jacket())||GodMode())return false;
    const auto info=capture_survival_info(step);
    if(!info||!info->has_value()||!(**info).marked||(**info).anabiotic)return false;
    const auto& c=actor_->conditions();
    return se::cop_marked_delta(actor_->GetfHealth()).has_value()&&
        c.m_fDeltaCircumspection==0.f&&c.m_fDeltaEntityMorale==0.f;
}
bool HostParticipant::apply_cop_marked(u64 step,managed_scripted_emission::Readback& out){
    namespace se=managed_scripted_emission;
    if(!cop_marked_ready(step))return false;
    const auto before_info=capture_survival_info(step);
    if(!before_info||!before_info->has_value()||!(**before_info).marked||(**before_info).anabiotic)return false;
    auto& c=actor_->conditions();
    const auto hp=c.GetHealth(),power=c.GetPower();
    const auto invulnerability=c.m_fInvulnerableTime;
    const auto now=Device.fTimeGlobal;const bool god=GodMode()!=FALSE;
    const auto delta=se::cop_marked_delta(hp);
    const auto expected=se::cop_marked_expected(hp,now,invulnerability,god);
    if(!delta||!expected||god)return false;
    // The pinned script property itself adds the argument to the stock
    // pending health; it does not assign that value as absolute HP.
    // The detached actor cannot run the global CActor update/UI. Reuse its
    // exact condition delta and clamp, not another host sleep/time advance.
    c.ChangeHealth(*delta);
    if(c.m_fDeltaHealth!=*delta||c.m_fDeltaPower!=0.f)return false;
    c.OXRMP_CommitHealthPowerDeltas();c.m_fDeltaHealth=0.f;c.m_fDeltaPower=0.f;c.OXRMP_ClampHealthPower();
    out={hp,c.GetHealth(),c.m_fInvulnerableTime,true};
    const auto after_info=capture_survival_info(step);
    return out.after==expected->after&&out.invulnerable==invulnerability&&actor_->g_Alive()&&
        c.GetPower()==power&&c.m_fDeltaHealth==0.f&&c.m_fDeltaPower==0.f&&after_info==before_info&&
        Device.fTimeGlobal==now&&(GodMode()!=FALSE)==god;
}
#endif
bool HostParticipant::scripted_telepatic_ready(const CCustomOutfit* armor){
    if(!(psy_clock_bound_&&metabolism_clock_bound_&&wound_clock_bound_&&scripted_emission_ready(armor)))return false;
    if(!armor)return prepare_zone_damage(ALife::eHitTypeTelepatic);
#if !defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return false;
#else
    // Only the original repeat surge is allowed to use the exact committed
    // native ArmorImpact path. The ordinary anomaly/weapon lane stays closed.
    u64 step{};
    return !GodMode()&&g_actor&&actor_&&actor_->OXRMP_NoCombatCallbacks()&&armor==committed_jacket()&&body_native_exact(step)&&
        prepare_damage_bones(armor)&&capture_metabolism(step,armor)&&capture_psy(step,armor)&&
        actor_->conditions().GetHitImmunity(ALife::eHitTypeTelepatic)==g_actor->conditions().GetHitImmunity(ALife::eHitTypeTelepatic)&&
        actor_->conditions().OXRMP_ZoneDamageReady(actor_,ALife::eHitTypeTelepatic,wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,armor,true);
#endif
}
bool HostParticipant::apply_scripted_telepatic(float power,managed_scripted_emission::Readback& out,bool first_wave,
        const managed_projectile::ArmorImpact* armor,bool* attempted,bool protected_zero){
    if(attempted)*attempted=false;
    if(protected_zero){
        // Only a genuinely protected current CoP native owner can receive
        // the original clamped zero repeat. Legacy or ordinary hit paths
        // never infer protection from the host or a zero damage packet.
        u64 step{};
        if(first_wave||power!=0.f||!actor_||!body_native_exact(step)||!step||GodMode())return false;
        const auto info=capture_survival_info(step);
        if(!info||!info->has_value()||!managed_scripted_emission::cop_protected_zero(actor_->GetfHealth(),
            bool((**info).marked||(**info).anabiotic)))return false;
    }
    if(armor&&(first_wave||!attempted||!armor->outfit||!armor->adds_wound))return false;
    return scripted_telepatic_ready(armor?armor->outfit:nullptr)&&actor_->conditions().OXRMP_CommitScriptedTelepatic(actor_,power,out.before,out.after,out.invulnerable,
        wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,first_wave,armor,attempted,protected_zero);
}
}
bool CActorCondition::OXRMP_ScriptedEmissionReady(const CActor* owner,bool durable_wounds,const CCustomOutfit* armor) noexcept{
    return OXRMP_ProjectileDamageReady(owner,durable_wounds,false,armor)&&!m_curr_medicine_influence.InProcess()&&std::isfinite(m_fKillHitTreshold)&&
        m_fKillHitTreshold>=0.f&&m_fKillHitTreshold<=1.f&&std::isfinite(m_fLastChanceHealth)&&m_fLastChanceHealth>=0.f&&
        m_fLastChanceHealth<=m_fKillHitTreshold&&std::isfinite(m_fInvulnerableTimeDelta)&&m_fInvulnerableTimeDelta>=0.f;
}
bool CActorCondition::OXRMP_CommitScriptedEmission(CActor* owner,float loss,float& before,float& after,float& invulnerable,bool durable_wounds) noexcept{
    if(!OXRMP_ScriptedEmissionReady(owner,durable_wounds))return false;
    namespace se=oxrmp::managed_scripted_emission;
    const auto checked=se::expected({GetHealth(),Device.fTimeGlobal,m_fInvulnerableTime,m_fKillHitTreshold,
        m_fLastChanceHealth,m_fInvulnerableTimeDelta,CanBeHarmed(),GodMode()!=FALSE},loss);
    if(!checked)return false;
    before=GetHealth();const auto old_power=GetPower();
    // The pinned CScriptGameObject health setter uses ChangeHealth(delta).
    // The managed actor's stock condition has no global SP UpdateCondition,
    // UI, Lua, wound, radiation or death callbacks. Use exactly the shared
    // health/power commit and clamp from that stock condition instead.
    if(!GodMode()){
        ChangeHealth(-loss);
        OXRMP_CommitHealthPowerDeltas();m_fDeltaHealth=0.f;m_fDeltaPower=0.f;OXRMP_ClampHealthPower();
    }
    after=GetHealth();invulnerable=m_fInvulnerableTime;
    return std::isfinite(after)&&std::abs(after-checked->after)<.00001f&&invulnerable==checked->invulnerable&&
        GetPower()==old_power&&m_fDeltaHealth==0.f&&m_fDeltaPower==0.f&&owner->g_Alive()==(after>0.f);
}
bool CActorCondition::OXRMP_CommitScriptedTelepatic(CActor* owner,float power,float& before,float& after,float& invulnerable,
        bool durable_wounds,bool durable_metabolism,bool durable_psy,bool first_wave,const oxrmp::managed_projectile::ArmorImpact* armor,bool* attempted,bool protected_zero)noexcept{
    if(attempted)*attempted=false;
    const auto* outfit=armor?armor->outfit:nullptr;
    if((armor&&(first_wave||!attempted||!outfit||!armor->adds_wound||GodMode()))||!OXRMP_ScriptedEmissionReady(owner,durable_wounds,outfit)||!std::isfinite(power)||power<0.f||(power==0.f)!=protected_zero||(protected_zero&&first_wave)||(first_wave?power!=2.5f:power>1.f)||
       !OXRMP_ZoneDamageReady(owner,ALife::eHitTypeTelepatic,durable_wounds,durable_metabolism,durable_psy,outfit,true))return false;
    before=GetHealth();
    // Pinned script_hit default empty bone is the original stock bone 0.
    // The original surge direction is (0,0,1), zero impulse. Reuse only
    // the shared exact condition receiver, never GE_HIT, CActor::Hit or
    // host Lua/UI callback, and never label a synthetic zone event.
    if(!GodMode()&&!OXRMP_ApplyZoneDamage(owner,ALife::eHitTypeTelepatic,0,power,Fvector().set(0.f,0.f,1.f),
        durable_wounds,durable_metabolism,durable_psy,false,1,true,first_wave,armor,attempted,protected_zero))return false;
    after=GetHealth();invulnerable=m_fInvulnerableTime;
    return std::isfinite(after)&&std::isfinite(invulnerable)&&owner->g_Alive()==(after>0.f);
}

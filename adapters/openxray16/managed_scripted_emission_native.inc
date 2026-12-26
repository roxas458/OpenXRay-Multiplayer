#include "managed_scripted_emission.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::scripted_emission_ready(){
    auto* level=anchor();return level&&level->game&&OnServer()&&GameID()==eGameIDSingle&&active_body_intact()&&actor_&&
        (!wound_clock_bound_||damage_wound_owner())&&prepare_damage_difficulty()&&actor_->conditions().OXRMP_ScriptedEmissionReady(actor_,wound_clock_bound_);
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
    u64 actual{};return step&&body_native_exact(actual)&&step==actual&&scripted_emission_ready()&&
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
#endif
bool HostParticipant::scripted_telepatic_ready(){
    return psy_clock_bound_&&metabolism_clock_bound_&&wound_clock_bound_&&scripted_emission_ready()&&
        prepare_zone_damage(ALife::eHitTypeTelepatic);
}
bool HostParticipant::apply_scripted_telepatic(float power,managed_scripted_emission::Readback& out,bool first_wave){
    return scripted_telepatic_ready()&&actor_->conditions().OXRMP_CommitScriptedTelepatic(actor_,power,out.before,out.after,out.invulnerable,
        wound_clock_bound_,metabolism_clock_bound_,psy_clock_bound_,first_wave);
}
}
bool CActorCondition::OXRMP_ScriptedEmissionReady(const CActor* owner,bool durable_wounds) noexcept{
    return OXRMP_ProjectileDamageReady(owner,durable_wounds)&&!m_curr_medicine_influence.InProcess()&&std::isfinite(m_fKillHitTreshold)&&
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
        bool durable_wounds,bool durable_metabolism,bool durable_psy,bool first_wave)noexcept{
    if(!OXRMP_ScriptedEmissionReady(owner,durable_wounds)||!std::isfinite(power)||power<=0.f||(first_wave?power!=2.5f:power>1.f)||
       !OXRMP_ZoneDamageReady(owner,ALife::eHitTypeTelepatic,durable_wounds,durable_metabolism,durable_psy))return false;
    before=GetHealth();
    // Pinned script_hit default empty bone is the original stock bone 0.
    // The original surge direction is (0,0,1), zero impulse. Reuse only
    // the shared exact condition receiver, never GE_HIT, CActor::Hit or
    // host Lua/UI callback, and never label a synthetic zone event.
    if(!GodMode()&&!OXRMP_ApplyZoneDamage(owner,ALife::eHitTypeTelepatic,0,power,Fvector().set(0.f,0.f,1.f),
        durable_wounds,durable_metabolism,durable_psy,false,1,true,first_wave))return false;
    after=GetHealth();invulnerable=m_fInvulnerableTime;
    return std::isfinite(after)&&std::isfinite(invulnerable)&&owner->g_Alive()==(after>0.f);
}

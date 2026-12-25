#include "managed_scripted_emission.hpp"
namespace oxrmp::native_guest {
bool HostParticipant::scripted_emission_ready(){
    auto* level=anchor();return level&&level->game&&OnServer()&&GameID()==eGameIDSingle&&active_body_intact()&&actor_&&
        (!wound_clock_bound_||damage_wound_owner())&&prepare_damage_difficulty()&&actor_->conditions().OXRMP_ScriptedEmissionReady(actor_,wound_clock_bound_);
}
bool HostParticipant::apply_scripted_emission(float loss,managed_scripted_emission::Readback& out){
    return scripted_emission_ready()&&actor_->conditions().OXRMP_CommitScriptedEmission(actor_,loss,out.before,out.after,out.invulnerable,wound_clock_bound_);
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

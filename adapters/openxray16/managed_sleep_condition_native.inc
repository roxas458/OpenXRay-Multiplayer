// Reviewed original CoP dream_callback uses a single change_game_time and
// Lua db.actor.power=1. The bound script property is ChangePower(+1), then
// the next genuine condition update applies that delta. This private native
// owner executes only the local stock standing condition portions, under the
// exact original cooperative sleep transaction; never full UpdateCondition
// (host camera/tutorial/UI/scripts) or invented time/healing packets.
#include "CustomOutfit.h"
namespace {
// Stock UpdateArtefactsOnBeltAndOutfit is a separate scheduled contribution.
// A supported neutral original worn outfit has no such condition delta.
// The exact native Medusa is the only supported belt effect; its per-owner
// delayed radiation contribution is settled independently of the stock outfit.
bool sleep_stock_equipment(const CActor* owner,const CCustomOutfit* armor)noexcept{
    return owner&&owner->GetOutfit()==armor&&oxrmp::managed_supply::private_medusa_belt_rate(owner).has_value()&&
        (!armor||(armor->m_fHealthRestoreSpeed==0.f&&armor->m_fRadiationRestoreSpeed==0.f&&armor->m_fSatietyRestoreSpeed==0.f&&
                  armor->m_fPowerRestoreSpeed==0.f&&armor->m_fBleedingRestoreSpeed==0.f));
}
}
std::optional<oxrmp::managed_sleep_condition::Source> CActorCondition::OXRMP_ReadSleepCondition(CActor* owner,const CCustomOutfit* armor)noexcept{
    namespace sleep=oxrmp::managed_sleep_condition;
    try{
        if(!sleep_stock_equipment(owner,armor))return {};
        const auto wounds=OXRMP_CaptureWounds(owner,armor);const auto metabolism=OXRMP_CaptureMetabolism(owner,armor);
        const auto psyche=OXRMP_CapturePsyHealth(owner,armor);
        if(!wounds||!metabolism||!psyche||!wounds->rows.empty()||wounds->bleeding||BleedingSpeed()!=0.f||
           !OXRMP_MetabolismClockReady(owner,armor)||!OXRMP_PsyClockReady(owner,armor)||(owner->MovingState()&mcAnyAction)||
           !OnServer()||GameID()!=eGameIDSingle||!CanBeHarmed()||GodMode()||psActorFlags.test(AF_GODMODE_RT)||
           m_fAlcohol!=0.f||m_fPsyHealthMax!=1.f||m_fEntityMorale!=1.f||m_fEntityMoraleMax!=1.f||
           m_fDeltaCircumspection!=0.f||m_fDeltaEntityMorale!=0.f||m_fDeltaTime!=0.f||m_death_effector||
           !std::isfinite(Device.fTimeGlobal)||!std::isfinite(m_fInvulnerableTime)||Device.fTimeGlobal<=m_fInvulnerableTime||
           owner->GetPDA()||GetInjuriousMaterialDamage()!=0.f)return {};
        sleep::Source source{*metabolism,GetHealth(),owner->inventory().TotalWeight(),owner->MaxCarryWeight(),
            m_fStandPower,m_fPowerLeakSpeed,m_fV_Satiety,m_fSatietyCritical,m_fV_SatietyHealth,m_fV_SatietyPower,
            m_change_v.m_fV_HealthRestore,m_fV_Alcohol,m_change_v.m_fV_PsyHealth,*psyche};
        return sleep::valid(source)?std::optional<sleep::Source>{source}:std::nullopt;
    }catch(...){return {};}
}
bool CActorCondition::OXRMP_CommitSleepCondition(CActor* owner,const oxrmp::managed_sleep_condition::Source& source,
    u64 elapsed,const oxrmp::managed_sleep_condition::Result& expected,const CCustomOutfit* armor,float medusa_due)noexcept{
    namespace sleep=oxrmp::managed_sleep_condition;namespace mw=oxrmp::managed_wound;
    try{
        const auto current=OXRMP_ReadSleepCondition(owner,armor);const auto preview=sleep::project(source,elapsed);
        if(!current||!(*current==source)||!preview||!(*preview==expected)||!oxrmp::managed_medusa_belt::valid_due(medusa_due))return false;
        // Exact stock SP UpdateConditionTime converts the entire observed
        // game-time interval to one float. ConditionStand and max-power leak
        // precede the stock satiety, health and queued power commit.
        const float seconds=float(elapsed)/1000.f;
        SetConditionDeltaTime(seconds);
        ChangePower(1.f); // actual CScriptGameObject::SetPower property binding
        ConditionStand(source.weight/source.carry);
        const float factor=1.f+(std::min)(source.weight,source.carry)/source.carry+(std::max)(0.f,(source.weight-source.carry)/10.f);
        SetMaxPower(GetMaxPower()-m_fPowerLeakSpeed*m_fDeltaTime*factor);
        m_fAlcohol+=m_fV_Alcohol*m_fDeltaTime;clamp(m_fAlcohol,0.f,1.f);
        UpdateSatiety();
        // Source proves no active medicine/boosts, wounds/rad and no
        // death/critical effect. The pinned actor health-loss callbacks
        // return without action in SP; no global tutorial or engine event.
        CEntityCondition::UpdateHealth();CEntityCondition::UpdatePower();
        // This is the one signed stock dose that was pending BEFORE sleep,
        // not a new effect proportional to elapsed time. The original sleep
        // script forbids nonzero current radiation, so it clamps to zero.
        if(medusa_due!=0.f)ChangeRadiation(medusa_due);
        CEntityCondition::UpdateRadiation();
        CEntityCondition::UpdatePsyHealth();CEntityCondition::UpdateEntityMorale();
        OXRMP_CommitHealthPowerDeltas();
        m_fPsyHealth+=m_fDeltaPsyHealth;m_fEntityMorale+=m_fDeltaEntityMorale;m_fRadiation+=m_fDeltaRadiation;
        m_fDeltaHealth=0.f;m_fDeltaPower=0.f;m_fDeltaRadiation=0.f;m_fDeltaPsyHealth=0.f;
        m_fDeltaCircumspection=0.f;m_fDeltaEntityMorale=0.f;
        OXRMP_ClampHealthPower();clamp(m_fRadiation,0.f,m_fRadiationMax);
        clamp(m_fEntityMorale,0.f,m_fEntityMoraleMax);clamp(m_fPsyHealth,0.f,m_fPsyHealthMax);
        CEntityCondition::UpdateWounds();SetConditionDeltaTime(0.f);
        const auto actual=OXRMP_ReadSleepCondition(owner,armor);
        return actual&&actual->metabolism==expected.metabolism&&mw::bits(actual->health)==expected.health&&
            actual->psy_health_bits==expected.psy_health_bits;
    }catch(...){return false;}
}
namespace oxrmp::native_guest {
bool HostParticipant::prepare_sleep(u64 step,u8 hours,u64 before_game,std::optional<u32> saved_psy,u16 belt,const std::optional<managed_medusa_belt::Clock>& clock)noexcept{
    namespace sleep=managed_sleep_condition;
    try{
        if(sleep_condition_||!actor_||!ruck_||hours<1||hours>24||
           !metabolism_clock_bound_||!wound_clock_bound_||!wound_clock_current(step)||wound_medicine_.active())return false;
        auto* level=anchor();const auto body=active_body_witness();
        if(!level||!level->game||!body||!active_role_.alive()||!active_sample_||active_sample_->step!=step||
           before_game<wound_clock_game_||before_game-wound_clock_game_>sleep::drift_ms)return false;
        const auto now=level->GetGameTime();if(now<before_game||now-before_game>sleep::drift_ms)return false;
        const auto* armor=committed_jacket();
        // Reborrow the same captured per-owner V13/V14 clock and exact native
        // belt child, including a paid dose after unclipping the artifact.
        const auto belt_clock=ruck_->capture_medusa_clock();
        if(!belt_clock||*belt_clock!=clock||!sleep_stock_equipment(actor_,armor)||
           (belt&&(!clock||ruck_->exact_active_medusa_belt()!=std::optional<u16>{belt})))return false;
        const auto source=actor_->conditions().OXRMP_ReadSleepCondition(actor_,armor);
        // Preserve V5/older unknown psyche as unknown. Only an independently
        // known V6 private clock and exact bag/native word can recover a
        // depleted guest. A legacy full-psyche sleeper remains full/unknown.
        if(!source||psy_clock_bound_!=saved_psy.has_value()||
           source->psy_health_bits!=saved_psy.value_or(managed_metabolism::one))return false;
        const auto elapsed=before_game-wound_clock_game_+sleep::hour_ms*hours;
        // Before the original stock mutation, prove the condition source
        // and both ends of a bounded ordinary clock-read drift. Commit
        // repeats the prediction at the genuinely observed exact interval.
        const auto lo=ruck_->plan_medusa_tick(float(elapsed)/1000.f,hours);
        const auto hi=ruck_->plan_medusa_tick(float(elapsed+sleep::drift_ms)/1000.f,hours);
        if(!lo||!hi||lo->belt!=belt||hi->belt!=belt||lo->before!=clock||hi->before!=clock||
           !sleep::project(*source,elapsed)||!sleep::project(*source,elapsed+sleep::drift_ms))return false;
        sleep_condition_=SleepCondition{*body,active_role_,step,before_game,wound_clock_game_,hours,*source,saved_psy.has_value(),belt,clock,armor};
        return true;
    }catch(...){return false;}
}
bool HostParticipant::commit_sleep(u64 step,u64 before_game,u64 after_game,std::optional<u32>& resulting_psy,std::optional<managed_medusa_belt::Clock>& resulting_clock)noexcept{
    namespace sleep=managed_sleep_condition;
    // Single-use even on refusal; coordinator fences the old checkpoint
    // after any irreversible stock time boundary. Never rerun sleep.
    resulting_psy.reset();resulting_clock.reset();
    if(!sleep_condition_)return false;
    const auto staged=*sleep_condition_;sleep_condition_.reset();
    try{
        auto* level=anchor();const auto body=active_body_witness();u64 actual_step{};
        if(!level||!level->game||!actor_||!ruck_||!body||!body->same(staged.body)||!active_role_.same(staged.role)||
           !body_native_exact(actual_step)||actual_step!=step||staged.step!=step||staged.before!=before_game||
           !active_sample_||active_sample_->step!=step||!wound_clock_bound_||!metabolism_clock_bound_||
           wound_clock_step_!=step||wound_clock_game_!=staged.consumed||wound_medicine_.active()||psy_clock_bound_!=staged.durable_psy||
           !sleep::jump(staged.hours,before_game,after_game)||after_game<staged.consumed)return false;
        const auto now=level->GetGameTime();if(now<after_game||now-after_game>sleep::drift_ms)return false;
        const auto* armor=committed_jacket();const auto belt_clock=ruck_->capture_medusa_clock();
        if(armor!=staged.armor||!belt_clock||*belt_clock!=staged.belt_clock||!sleep_stock_equipment(actor_,armor))return false;
        const auto elapsed=after_game-staged.consumed;
        const auto tick=ruck_->plan_medusa_tick(float(elapsed)/1000.f,staged.hours);
        if(!tick||tick->before!=staged.belt_clock||tick->belt!=staged.belt||
           (staged.belt&&ruck_->exact_active_medusa_belt()!=std::optional<u16>{staged.belt}))return false;
        const auto expected=sleep::project(staged.source,elapsed);
        if(!expected||(!staged.durable_psy&&expected->psy_health_bits!=managed_metabolism::one)||
           !actor_->conditions().OXRMP_CommitSleepCondition(actor_,staged.source,elapsed,*expected,armor,tick->due))return false;
        if(!ruck_->commit_medusa_tick(*tick))return false;
        const auto readback=ruck_->capture_medusa_clock();
        if(!readback||*readback!=tick->next)return false;
        resulting_clock=tick->next;
        // The real private condition consumed this exact original time skip.
        // Leave any subsequent ordinary elapsed drift to its next solve.
        // Coordinator still owns complete bag and CSE mirror readback and
        // releases its sleep/checkpoint fence only after the stock callback.
        wound_clock_game_=after_game;wound_clock_step_=step;
        if(staged.durable_psy)resulting_psy=expected->psy_health_bits;
        return true;
    }catch(...){return false;}
}
}

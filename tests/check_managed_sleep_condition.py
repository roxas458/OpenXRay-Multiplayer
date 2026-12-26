"""Pinned stock sleep physiology and exact one-shot native private owner boundary."""
from pathlib import Path
import sys
import re
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(path):return (root/path).read_text(encoding="utf-8")
def stock(path):return (engine/"src/xrGame"/path).read_text(encoding="utf-8",errors="replace")
def ordered(s,*tokens):
    i=0
    for t in tokens:
        i=s.index(t,i)+len(t)
sleep=(engine/"res/gamedata/scripts/ui_sleep_dialog.script").read_text(encoding="utf-8")
ordered(sleep,"function sleep_dialog:TestAndShow()","db.actor.bleeding>0 or db.actor.radiation>0","function dream_callback()",
        "level.change_game_time(0,hours,0)","forced_weather_change()","time_forwarded = true","db.actor.power = 1")
bind=stock("script_game_object.cpp")
assert "CScriptGameObject::SetPower, CEntityAlive, conditions().ChangePower" in bind
assert "CScriptGameObject::GetBleeding, CEntityAlive, conditions().BleedingSpeed" in bind
ec=stock("EntityCondition.cpp")
ordered(ec,"void CEntityCondition::UpdateConditionTime()","Level().GetGameTime()","float(_cur_time - m_iLastTimeCalled) / 1000.0f","SetConditionDeltaTime(x)")
assert "void CEntityCondition::ChangePower(const float value) { m_fDeltaPower += value; }" in ec
ordered(ec,"void CEntityCondition::UpdateCondition()","UpdateHealth();","UpdatePower();","UpdateRadiation();","UpdatePsyHealth();",
        "UpdateEntityMorale();","m_fPower += m_fDeltaPower;","m_fPsyHealth += m_fDeltaPsyHealth;","m_fEntityMorale += m_fDeltaEntityMorale;",
        "m_fRadiation += m_fDeltaRadiation;","m_fDeltaHealth = 0;","clamp(m_fPower, 0.0f, m_fPowerMax);")
ac=stock("ActorCondition.cpp")
ordered(ac,"void CActorCondition::UpdateCondition()","ConditionStand(cur_weight / base_weight)",
        "std::min(cur_weight, base_weight) / base_weight + std::max(0.0f, (cur_weight - base_weight) / 10.0f)",
        "SetMaxPower(GetMaxPower() - m_fPowerLeakSpeed * m_fDeltaTime * k_max_power)",
        "m_fAlcohol += m_fV_Alcohol * m_fDeltaTime;","UpdateSatiety();","UpdateBoosters();","inherited::UpdateCondition();")
ordered(ac,"void CActorCondition::ConditionStand(float weight)","float power = m_fStandPower;","power *= m_fDeltaTime;","m_fPower -= power;")
ordered(ac,"void CActorCondition::UpdateSatiety()","m_fSatiety -= m_fV_Satiety * m_fDeltaTime",
        "m_fSatiety - m_fSatietyCritical","m_fDeltaHealth += m_fV_SatietyHealth * satiety_health_koef * m_fDeltaTime",
        "m_fDeltaPower += m_fV_SatietyPower * m_fSatiety * m_fDeltaTime")
ordered(stock("Actor_Network.cpp"),"void CActor::OnHitHealthLoss(float NewHealth)","if (GameID() == eGameIDSingle || !OnServer())","return;")
assert "return (ai().alife().time_manager().game_time());" in stock("game_cl_single.cpp")
native=read("adapters/openxray16/managed_sleep_condition_native.inc")
ordered(native,"OXRMP_ReadSleepCondition(CActor* owner)","OXRMP_CaptureWounds(owner)","OXRMP_CaptureMetabolism(owner)","!wounds->rows.empty()",
        "BleedingSpeed()!=0.f","OXRMP_MetabolismClockReady(owner)","(owner->MovingState()&mcAnyAction)","GodMode()",
        "m_fAlcohol!=0.f","m_fPsyHealth!=1.f","m_fEntityMorale!=1.f","m_fDeltaCircumspection!=0.f","m_fDeltaTime!=0.f",
        "owner->GetPDA()","GetInjuriousMaterialDamage()!=0.f","owner->inventory().TotalWeight()","owner->MaxCarryWeight()")
ordered(native,"OXRMP_CommitSleepCondition(CActor* owner","OXRMP_ReadSleepCondition(owner)","sleep::project(source,elapsed)",
        "SetConditionDeltaTime(seconds);","ChangePower(1.f);","ConditionStand(source.weight/source.carry)",
        "SetMaxPower(GetMaxPower()-m_fPowerLeakSpeed*m_fDeltaTime*factor)","m_fAlcohol+=m_fV_Alcohol*m_fDeltaTime","UpdateSatiety();",
        "CEntityCondition::UpdateHealth();","CEntityCondition::UpdatePower();","CEntityCondition::UpdateRadiation();",
        "CEntityCondition::UpdatePsyHealth();","CEntityCondition::UpdateEntityMorale();","OXRMP_CommitHealthPowerDeltas();",
        "OXRMP_ClampHealthPower();","CEntityCondition::UpdateWounds();","SetConditionDeltaTime(0.f);",
        "OXRMP_ReadSleepCondition(owner)","actual->metabolism==expected.metabolism","mw::bits(actual->health)==expected.health")
ordered(native,"HostParticipant::prepare_sleep(","sleep_condition_||","!metabolism_clock_bound_","!wound_clock_current(step)",
        "wound_medicine_.active()","active_body_witness()","active_sample_->step!=step","before_game-wound_clock_game_>sleep::drift_ms",
        "OXRMP_ReadSleepCondition(actor_)","sleep::project(*source,elapsed)","sleep::project(*source,elapsed+sleep::drift_ms)",
        "sleep_condition_=SleepCondition{*body,active_role_,step,before_game,wound_clock_game_,hours,*source}")
ordered(native,"HostParticipant::commit_sleep(","if(!sleep_condition_)return false;","sleep_condition_.reset()",
        "body->same(staged.body)","active_role_.same(staged.role)","body_native_exact(actual_step)","actual_step!=step",
        "staged.before!=before_game","wound_clock_game_!=staged.consumed","wound_medicine_.active()",
        "sleep::jump(staged.hours,before_game,after_game)","sleep::project(staged.source,elapsed)",
        "OXRMP_CommitSleepCondition(actor_,staged.source,elapsed,*expected)","wound_clock_game_=after_game;wound_clock_step_=step;")
assert not re.search(r"(?<![A-Za-z_])(?:SetPower|SetHealth|UpdateCondition|ChangeGameTime)\s*\(",native), "no arbitrary absolute or global stock operation"
proj=read("adapters/openxray16/managed_sleep_condition.hpp")
ordered(proj,"hours>=1&&hours<=24","after>=before","after-before>=hour_ms*hours","after-before-hour_ms*hours<=drift_ms")
ordered(proj,"inline std::optional<Result> project(","float(elapsed)/1000.f","power-=stand","s.leak*seconds*weight_factor",
        "satiety-=s.satiety_decay*seconds","float delta_power=1.f;delta_power+=","s.health+delta_health<=0.f",
        "hp<.05f","managed_metabolism::capture(satiety,0.f,power,maximum)")
patch=read("tools/patch_host_body.py")
assert "('m_fDeltaCircumspection','m_fDeltaEntityMorale','m_fDeltaTime')" in patch
assert "'    float '+field+'{};'" in patch
assert "OXRMP_ReadSleepCondition(CActor*)" in patch
assert "cancel_sleep();" in read("adapters/openxray16/native_host_body_owner.inc")
assert '#include "managed_sleep_condition_native.inc"' in read("adapters/openxray16/native_host_participant.inc")
print("MANAGED_SLEEP_CONDITION_SOURCE_OK exact original queued power delta, one native stock SP elapsed tick, exact private body and no unsupported clock write")

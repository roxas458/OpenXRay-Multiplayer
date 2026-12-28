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
ordered(stock("Actor.cpp"),"void CActor::UpdateArtefactsOnBeltAndOutfit()", "static float update_time = 0", "for (auto& it : inventory().m_belt)",
        "CCustomOutfit* outfit = GetOutfit()", "outfit->m_fBleedingRestoreSpeed","outfit->m_fHealthRestoreSpeed","outfit->m_fPowerRestoreSpeed",
        "outfit->m_fSatietyRestoreSpeed","outfit->m_fRadiationRestoreSpeed")
ordered(native,"sleep_stock_equipment","owner->GetOutfit()==armor","private_medusa_belt_rate(owner).has_value()","armor->m_fHealthRestoreSpeed==0.f",
        "armor->m_fRadiationRestoreSpeed==0.f","armor->m_fSatietyRestoreSpeed==0.f","armor->m_fPowerRestoreSpeed==0.f","armor->m_fBleedingRestoreSpeed==0.f",
        "OXRMP_ReadSleepCondition(CActor* owner,const CCustomOutfit* armor)","sleep_stock_equipment(owner,armor)","OXRMP_CaptureWounds(owner,armor)","OXRMP_CaptureMetabolism(owner,armor)","OXRMP_CapturePsyHealth(owner,armor)","!wounds->rows.empty()",
        "BleedingSpeed()!=0.f","OXRMP_MetabolismClockReady(owner,armor)","OXRMP_PsyClockReady(owner,armor)","(owner->MovingState()&mcAnyAction)","GodMode()",
        "m_fAlcohol!=0.f","m_fPsyHealthMax!=1.f","m_fEntityMorale!=1.f","m_fDeltaCircumspection!=0.f","m_fDeltaTime!=0.f",
        "owner->GetPDA()","GetInjuriousMaterialDamage()!=0.f","owner->inventory().TotalWeight()","owner->MaxCarryWeight()")
ordered(native,"OXRMP_CommitSleepCondition(CActor* owner","OXRMP_ReadSleepCondition(owner,armor)","sleep::project(source,elapsed)",
        "SetConditionDeltaTime(seconds);","ChangePower(1.f);","ConditionStand(source.weight/source.carry)",
        "SetMaxPower(GetMaxPower()-m_fPowerLeakSpeed*m_fDeltaTime*factor)","m_fAlcohol+=m_fV_Alcohol*m_fDeltaTime","UpdateSatiety();",
        "CEntityCondition::UpdateHealth();","CEntityCondition::UpdatePower();","CEntityCondition::UpdateRadiation();",
        "CEntityCondition::UpdatePsyHealth();","CEntityCondition::UpdateEntityMorale();","OXRMP_CommitHealthPowerDeltas();",
        "OXRMP_ClampHealthPower();","CEntityCondition::UpdateWounds();","SetConditionDeltaTime(0.f);",
        "OXRMP_ReadSleepCondition(owner,armor)","actual->metabolism==expected.metabolism","mw::bits(actual->health)==expected.health","actual->psy_health_bits==expected.psy_health_bits")
ordered(native,"HostParticipant::prepare_sleep(","sleep_condition_||","!metabolism_clock_bound_","!wound_clock_current(step)",
        "wound_medicine_.active()","active_body_witness()","active_sample_->step!=step","before_game-wound_clock_game_>sleep::drift_ms",
        "committed_jacket()","ruck_->capture_medusa_clock()","!belt_clock||*belt_clock!=clock","sleep_stock_equipment(actor_,armor)",
        "OXRMP_ReadSleepCondition(actor_,armor)","psy_clock_bound_!=saved_psy.has_value()","source->psy_health_bits!=saved_psy.value_or(managed_metabolism::one)","ruck_->plan_medusa_tick(float(elapsed)/1000.f,hours)","lo->before!=clock||hi->before!=clock","sleep::project(*source,elapsed)","sleep::project(*source,elapsed+sleep::drift_ms)",
        "sleep_condition_=SleepCondition{*body,active_role_,step,before_game,wound_clock_game_,hours,*source,saved_psy.has_value(),belt,clock,armor}")
ordered(native,"HostParticipant::commit_sleep(","resulting_psy.reset();","if(!sleep_condition_)return false;","sleep_condition_.reset()",
        "body->same(staged.body)","active_role_.same(staged.role)","body_native_exact(actual_step)","actual_step!=step",
        "staged.before!=before_game","wound_clock_game_!=staged.consumed","wound_medicine_.active()","psy_clock_bound_!=staged.durable_psy",
        "sleep::jump(staged.hours,before_game,after_game)","committed_jacket()","ruck_->capture_medusa_clock()","armor!=staged.armor","*belt_clock!=staged.belt_clock",
        "sleep_stock_equipment(actor_,armor)","sleep::project(staged.source,elapsed)","!staged.durable_psy&&expected->psy_health_bits!=managed_metabolism::one",
        "OXRMP_CommitSleepCondition(actor_,staged.source,elapsed,*expected,armor,tick->due)","ruck_->commit_medusa_tick(*tick)","*readback!=tick->next","wound_clock_game_=after_game;wound_clock_step_=step;","if(staged.durable_psy)resulting_psy=expected->psy_health_bits;")
assert not re.search(r"(?<![A-Za-z_])(?:SetPower|SetHealth|UpdateCondition|ChangeGameTime)\s*\(",native), "no arbitrary absolute or global stock operation"
proj=read("adapters/openxray16/managed_sleep_condition.hpp")
ordered(proj,"hours>=1&&hours<=24","after>=before","after-before>=hour_ms*hours","after-before-hour_ms*hours<=drift_ms")
ordered(proj,"inline std::optional<Result> project(","float(elapsed)/1000.f","power-=stand","s.leak*seconds*weight_factor",
        "satiety-=s.satiety_decay*seconds","float delta_power=1.f;delta_power+=","s.health+delta_health<=0.f",
        "hp<.05f","mw::value(s.psy_health_bits)","delta_psy+=s.psy_rate*seconds;psyche+=delta_psy","managed_metabolism::capture_psy(psyche)","managed_metabolism::capture(satiety,0.f,power,maximum)")
patch=read("tools/patch_host_body.py")
assert "('m_fDeltaCircumspection','m_fDeltaEntityMorale','m_fDeltaTime')" in patch
assert "'    float '+field+'{};'" in patch
assert "OXRMP_ReadSleepCondition(CActor*,const CCustomOutfit* armor=nullptr)" in patch
assert "cancel_sleep();" in read("adapters/openxray16/native_host_body_owner.inc")
assert '#include "managed_sleep_condition_native.inc"' in read("adapters/openxray16/native_host_participant.inc")
print("MANAGED_SLEEP_CONDITION_SOURCE_OK exact original queued power delta, one native stock SP elapsed tick, exact private body and no unsupported clock write")

# Original sleep dialog does not require full psychic health. The actual
# pinned stock condition tick loads the active unsuffixed change rate and
# separately applies/clamps it after the one original elapsed time jump.
test_show=sleep.split('function sleep_dialog:TestAndShow()',1)[1].split('function sleep_dialog:Update()',1)[0]
assert 'db.actor.bleeding>0 or db.actor.radiation>0' in test_show and 'psy' not in test_show.lower()
assert 'm_change_v.load(section, "");' in ec
assert 'void CEntityCondition::UpdatePsyHealth() { m_fDeltaPsyHealth += m_change_v.m_fV_PsyHealth * m_fDeltaTime; }' in ec
assert 'clamp(m_fPsyHealth, 0.0f, m_fPsyHealthMax);' in ec
assert 'State source' not in native and 'm_fPsyHealth!=1.f' not in native
assert 'm_change_v.m_fV_PsyHealth,*psyche' in native and 'managed_metabolism::valid_psy(s.psy_health_bits)' in proj
assert 'psy_health_bits==x.psy_health_bits' in proj and 'psy_rate>=0.f' in proj
assert 'return Result{*metabolism,mw::bits((std::min)(1.f,hp)),*psyche_word}' in proj
reg=read('adapters/openxray16/managed_sleep_registry.inc')
ordered(reg,'bag->wounds->rows.empty()','bag->metabolism->radiation_bits','bag->belt&&!bag->medusa_clock','bool(bag->native_worn)!=bool(row->participant->committed_jacket())','row->managed->psy_known!=bag->psy_health_bits.has_value()',
        'prepare_sleep(step,hours,before_game,bag->psy_health_bits,bag->belt,bag->medusa_clock)','std::optional<u32> resulting_psy;',
        'row->managed->psy_known!=prepared.bag.psy_health_bits.has_value()','commit_sleep(step,before_game,after_game,resulting_psy,resulting_clock)',
        'native_hp=row->participant->actor_->GetfHealth()','living_health(native_hp)','get_killer_id()!=UINT16_MAX','set_health(native_hp)',
        'row->actor->get_health()!=native_hp',
        'sleep_inventory(*row,step)','resulting_psy.has_value()!=prepared.bag.psy_health_bits.has_value()',
        'actual->psy_health_bits!=resulting_psy','expected.psy_health_bits=resulting_psy','expected.medusa_clock=resulting_clock','*actual==expected')
assert 'psy_health_bits.reset()' not in reg
assert 'pending_inventory::managed_checkpoint_state(*state)' in reg
assert 'set_health(*hp*.001f)' not in reg
assert 'row->actor->get_health()==row->participant->actor_->GetfHealth()' in reg
assert 'const CCustomOutfit* armor{}' in read("adapters/openxray16/native_host_participant.hpp")
registry=read("adapters/openxray16/native_guest_registry.hpp")
ordered(registry,"void apply_pose(const Seed& seed)","void apply(const Seed& seed){apply_pose(seed);set_health(seed.body.health*.001f);}",
        "bool apply(const Seed& seed,float actual_hp)","guest_motion::living_health(actual_hp)","*word!=seed.body.health","get_killer_id()!=UINT16_MAX",
        "apply_pose(seed);set_health(actual_hp);return get_health()==actual_hp")
frame=read("adapters/openxray16/native_guest_managed_frame.inc")
ordered(frame,"const auto hp=r->participant->actor_->GetfHealth()","guest_motion::living_health(hp)","set_health(hp)","get_health()!=hp",
        "frame_managed","native_hp=r->participant->actor_->GetfHealth()","r->actor->apply({actual->body,actual->pitch},native_hp)","r->managed->solved=*solved")
remote=read("adapters/openxray16/remote_active_role_registry.inc")
ordered(remote,"frame_authenticated_managed","native_hp=r->participant->actor_->GetfHealth()","r->actor->apply({actual->body,actual->pitch},native_hp)",
        "r->managed->solved=*solved","remote_live_checkpoint_images","native_hp=r->participant->actor_->GetfHealth()","set_health(native_hp)","get_health()!=native_hp")
print('MANAGED_SLEEP_WORN_SOURCE_OK neutral original worn outfit is reborrowed before/after the stock time skip, exact unchanged equipment, same real CActor/CSE health, only verified per-owner belt clock')
print('MANAGED_SLEEP_PSY_SOURCE_OK exact original elapsed stock psyche recovery for each known durable V6 guest, same private consumed clock, no legacy profile upgrade')

# Optional original user-provided archives: inspect in place only. The
# pinned upstream script can differ cosmetically from retail, so verify
# the actual private original TestAndShow/dream callback and config identity.
if len(sys.argv)>2:
    import hashlib,zipfile
    assert len(sys.argv)==6 and sys.argv[2]=='--scripts' and sys.argv[4]=='--configs'
    with zipfile.ZipFile(sys.argv[3]) as archive:
        raw=archive.read('scripts/ui_sleep_dialog.script')
    assert hashlib.sha256(raw).hexdigest()=='9a2cae5399a961caff0ba9b6ae08fe1e75b1184ac56b2de300f2495a43168b13'
    retail=raw.decode('cp1251');show=retail.split('function sleep_dialog:TestAndShow()',1)[1].split('function sleep_dialog:Update()',1)[0]
    assert 'db.actor.bleeding>0 or db.actor.radiation>0' in show and 'psy' not in show.lower()
    dream=retail.split('function dream_callback()',1)[1].split('function dream_callback2()',1)[0]
    assert dream.count('level.change_game_time(0,hours,0)')==1 and 'db.actor.power = 1' in dream and 'psy' not in dream.lower()
    with zipfile.ZipFile(sys.argv[5]) as archive:
        raw=archive.read('configs/creatures/actor.ltx')
    assert hashlib.sha256(raw).hexdigest()=='8ac876c7e88fe4070313b761bc788f28aa6f66122a5c6cb61ba195a5ed2295e5'
    cfg='\n'.join(line.split(';',1)[0].strip() for line in raw.decode('cp1251').splitlines())
    rate=re.search(r'^psy_health_v\s*=\s*([0-9.]+)$',cfg,re.M)
    assert rate and float(rate.group(1))>0.0
    assert re.search(r'^psy_health_v_sleep\s*=\s*0(?:\.0+)?$',cfg,re.M)
    print('PRIVATE_COP_SLEEP_PSY_ORACLE_OK exact original sleep predicate/callback and active ordinary actor condition rate; _sleep suffix not used by pinned stock loader')

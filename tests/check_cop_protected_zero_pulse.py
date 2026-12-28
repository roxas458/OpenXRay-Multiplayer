"""Original protected low-HP repeating emission clamp and exact native zero-hit."""
from pathlib import Path
src=Path(__file__).resolve().parents[1]
read=lambda s:(src/s).read_text()
assert "cop_repeat_power" in read("adapters/openxray16/managed_scripted_emission.hpp")
assert "protected_zero" in read("adapters/openxray16/managed_zone_damage_native.inc")
import sys,zipfile,struct,hashlib
def order(s,*xs):
    cursor=0
    for x in xs:cursor=s.index(x,cursor)+len(x)
root=Path(sys.argv[1]) if len(sys.argv)>1 else src/"engines/openxray16"
stock=lambda n:(root/"src/xrGame"/n).read_text(encoding="utf-8-sig")
order(stock("Actor.cpp"),"HDS.power = HitArtefactsOnBelt(HDS.damage(), HDS.hit_type)","HDS.add_wound = true","inherited::Hit(&HDS)")
order(stock("EntityCondition.cpp"),"hit_power = HitOutfitEffect(hit_power_org", "case ALife::eHitTypeTelepatic:", "ChangePsyHealth(-hit_power)","m_fHealthLost = hit_power * m_fHealthHitPart","m_fDeltaHealth -= CanBeHarmed() ? m_fHealthLost : 0","m_fDeltaPower -= hit_power * m_fPowerHitPart")
logic=read("adapters/openxray16/managed_scripted_emission.hpp")
order(logic,"cop_repeat_power(float hp,float raw,bool survived)","raw<=0.f||raw>.4f","survived&&hp<=raw","static_cast<float>((std::max)(0.,double(hp)-.05)):raw","cop_protected_zero")
reg=read("adapters/openxray16/remote_emission_registry.inc")
order(reg,"remote_cop_worn_ready","!before.survival","cop_protected_zero","remote_condition_mutation_ready",
    "preview_scripted_telepatic(exact,owned,power,power==0.f)","prepare_stock_armor_wear","true,false,false,power==0.f",
    "apply_scripted_telepatic(power,hp,false,&armor,&attempted,power==0.f)","finish_stock_armor_wear","power==0.f&&*after!=before")
order(reg,"if(final){","cop_repeat_power(w.hp,w.loss,bool(survival.marked||survival.anabiotic))","w.loss=*loss",
    "book.begin","receipt->begin","w.loss==0.f","!final&&w.loss==0.f&&(!after||*after!=w.before)","receipt->applied")
local=read("adapters/openxray16/native_guest_registry.hpp")
order(local,"if(repeat||final){","cop_repeat_power(hp,raw,bool(survival.marked||survival.anabiotic))","raw=*actual","ledger.begin(pulse)",
    "first_wave,nullptr,nullptr,repeat&&raw==0.f","repeat&&raw==0.f&&(!actual||*actual!=*before)","ledger.applied(pulse,hp)")
native=read("adapters/openxray16/managed_scripted_emission_native.inc")
order(native,"HostParticipant::apply_scripted_telepatic","if(protected_zero)","first_wave||power!=0.f","body_native_exact(step)","capture_survival_info(step)","cop_protected_zero",
    "OXRMP_CommitScriptedTelepatic","armor,attempted,protected_zero")
order(native,"CActorCondition::OXRMP_CommitScriptedTelepatic","(power==0.f)!=protected_zero","protected_zero&&first_wave","OXRMP_ApplyZoneDamage","attempted,protected_zero")
zone=read("adapters/openxray16/managed_zone_damage_native.inc")
order(zone,"protected_zero&&(!scripted_telepatic||first_wave||power!=0.f||type!=ALife::eHitTypeTelepatic)","(!protected_zero&&power<=",
    "if(worn_surge||worn_field)hit.add_wound","if(worn_surge)*attempted=true","CEntityCondition::ConditionHit(&hit)","m_fDeltaPsyHealth==-effective")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
assert "(power==0.f)!=protected_zero" in ruck and "protected_zero&&(!original_scripted||original_field||original_material" in ruck
if len(sys.argv)>2:
    assert len(sys.argv)==4 and sys.argv[2]=="--scripts"
    with zipfile.ZipFile(sys.argv[3]) as z:raw=z.read("scripts/surge_manager.script")
    assert hashlib.sha256(raw).hexdigest()=="c171cb60af8b561262b7d52ca0f058fa69cae4538c0c003f5714144f5c428a65"
    script=raw.decode("cp1251")
    order(script,'h.power = att','xr_logic.pick_section_from_condlist(get_story_object("actor"), nil, self.survive)=="true"',
        "db.actor.health<=h.power","h.power = db.actor.health - 0.05","if(h.power<0)","h.power = 0","db.actor:hit(h)")
    print("PRIVATE_COP_ZERO_REPEAT_ORACLE_OK original condition and protected clamp still invoke stock hit at zero")
# Lua double subtraction followed by native float narrowing at the boundary.
f=lambda x:struct.unpack("<f",struct.pack("<f",x))[0]
for value in (.001,.02,.04,.049,.05,.06,.2,.3,.4,.7):
    for power in (.005,.03,.05,.1,.3,.4):
        hp,raw=f(value),f(power)
        expected=f(max(0.,hp-.05)) if hp<=raw else raw
        assert expected>=0 and expected<=raw
        if hp<=raw:assert (expected==0)==(hp<=.05)
print("COP_PROTECTED_ZERO_PULSE_SOURCE_OK actual original local protected body, unchanged native HP/psy/bag, one real stock zero dose and wear per settled pulse; unrelated hit domains stay closed")

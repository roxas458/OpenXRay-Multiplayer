"""Actual native material source, separately owned wear/condition receipt; no build."""
from pathlib import Path
src=Path(__file__).resolve().parents[1]
read=lambda s:(src/s).read_text()
assert "radiation_material" in read("adapters/openxray16/managed_jacket_wear_receipt.hpp")
assert "worn_material" in read("adapters/openxray16/managed_material_native.inc")
def order(s,*xs):
    cursor=0
    for x in xs:cursor=s.index(x,cursor)+len(x)
receipt=read("adapters/openxray16/managed_jacket_wear_receipt.hpp")
assert "kind_<=Kind::radiation_material" in receipt and "||kind==Kind::radiation_material" in receipt
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
order(ruck,"bool original_material=false","case ALife::eHitTypeRadiation:","original_field==original_material","kind=original_material?K::radiation_material:K::radiation_field",
    "(original_field&&original_material)","original_material!=(kind==K::radiation_material)","begin_stock_wear")
handoff=read("adapters/openxray16/managed_supply_checkpoint.hpp").split("bool note_jacket_wear",1)[1].split("bool echo_activation_source",1)[0]
order(handoff,"Kind::radiation_field||receipt.kind_==armor_wear::Kind::radiation_material","audited.metabolism->radiation_bits<expected.metabolism->radiation_bits",
    "expected.metabolism->radiation_bits=audited.metabolism->radiation_bits","}else{","expected.health=audited.health","expected.metabolism->power_bits=audited.metabolism->power_bits",
    "if(!(expected==audited))return false")
native=read("adapters/openxray16/managed_material_native.inc")
order(native,"OXRMP_CommitMaterialRadiation","index>=count","m_f_time_affected!=old_time","Device.fTimeGlobal!=now","GetInjuriousMaterialDamage()!=speed",
    "plan->affected!=next","armor->effective>plan->dose","delta=(armor?armor->effective:plan->dose)*immunity","direction.set(0.f,1.f,0.f)",
    "if(armor)hit.add_wound=armor->adds_wound","for(u8 i=0;i<(armor?1:count);++i)","if(armor)*attempted=true",
    "CEntityCondition::ConditionHit(&hit)","GetHealth()!=hp","OXRMP_CapturePsyHealth(owner,outfit)!=psychic",
    "if(!armor||index+1==count)m_f_time_affected=next")
order(native,"HostParticipant::apply_material_radiation","source=read()","committed_jacket()!=outfit","prepare_zone_damage(ALife::eHitTypeRadiation,outfit,outfit!=nullptr)",
    "!custody||!custody()","const auto checked=read()","material_radiation_step_=step; // no second application",
    "for(u8 index=0;index<plan->count;++index)","const MaterialDose mutate","if(committed||!actual","armor.outfit!=outfit",
    "prepare_zone_damage(ALife::eHitTypeRadiation,outfit,true)","prepared_again=read()","committed=true","OXRMP_CommitMaterialRadiation",
    "&armor,&attempted,index","worn_material(plan->dose,mutate)","still=read()","index+1==plan->count?plan->affected:previous")
reg=read("adapters/openxray16/remote_zone_registry.inc")
order(reg,"remote_worn_stock_dose","!remote_condition_health","remote_worn_field_ready","prepare_stock_armor_wear","false,!material,material",
    "mutate(armor,attempted)","if(!attempted)bag.cancel_stock_armor_wear","finish_stock_armor_wear","remote_jacket_condition_settle",
    "remote_worn_field_state","if(settled)*settled=*after")
order(reg,"bool remote_material_radiation","remote_fault_load_","remote_worn_field_ready(r,step,*before,ALife::eHitTypeRadiation)",
    "remote_worn_stock_dose(r,power,ALife::eHitTypeRadiation,step,true,mutate,&worn_after)",
    "r.managed->role_life.mark().same(role)","if(worn)","*actual==*worn_after")
assert "managed_zone_damage::Impact" not in native and "CreateHit(" not in native and "u_EventSend(" not in native
print("WORN_MATERIAL_RADIATION_SOURCE_OK actual physical material, distinct same-owner wear per paid stock dose, single consumed role/step and HP/psy/bag unchanged")

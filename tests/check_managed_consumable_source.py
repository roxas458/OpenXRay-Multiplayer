"""Source-only audit of a paid ordinary instant native recipe and V5 result."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1];stock=a.engine/'src/xrGame'
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
e=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig');actor=(stock/'ActorCondition.cpp').read_text(encoding='utf-8-sig')
ordered(e,'bool CEntityCondition::ApplyInfluence','ChangeHealth(V.fHealth)','ChangePower(V.fPower)','ChangeSatiety(V.fSatiety)','ChangeRadiation(V.fRadiation)','ChangeBleeding(V.fWoundsHeal)','SetMaxPower(GetMaxPower() + V.fMaxPowerUp)','ChangeAlcohol(V.fAlcohol)','void SMedicineInfluenceValues::Load','"eat_health"','"eat_power"','"eat_satiety"','"eat_radiation"','"wounds_heal_perc"','"eat_max_power"','"eat_alcohol"','"apply_time_sec"')
ordered(actor,'bool CActorCondition::ApplyInfluence','m_curr_medicine_influence.InProcess()','Level().CurrentViewEntity()','V.fTimeTotal < 0.0f','inherited::ApplyInfluence(V, sect)','m_curr_medicine_influence = V')
ordered((stock/'eatable_item.cpp').read_text(encoding='utf-8-sig'),'bool CEatableItem::UseBy','V.Load(','entity_alive->conditions().ApplyInfluence','ef_boosters_section_names[i]','ApplyBooster','--m_iRemainingUses')
assert '_G.CInventory__eat' in (stock/'Inventory.cpp').read_text(encoding='utf-8-sig')
script=(a.engine/'src/xrScriptEngine/script_engine.cpp').read_text(encoding='utf-8-sig')
assert 'if (xr_strcmp(name_space, GlobalNamespace))' in script and 'while (lua_next(lua(), -2))' in script
h=read('adapters/openxray16/managed_consumable_native.hpp');n=read('adapters/openxray16/managed_consumable_native.inc')
ordered(h,'inline bool instant','v.fTimeTotal<0.f','v.fTimeCurrent==-1.f','v.fAlcohol==0.f','v.fHealth>=0.f','unhooked_read','lua_pushliteral(vm,"_G")','lua_rawget','lua_rawequal','lua_pushliteral(vm,"CInventory__eat")','lua_rawget','lua_isnil','ordinary_script_domain','lua_gethook','lua_cpcall','lua_settop','installed_recipe','NativeSupply::private_recipe(kind)','ordinary_script_domain','values.Load(name)','!instant(values)','eBoostMaxCount','SBooster booster','booster.Load','booster.fBoostValue==0.f','if(timed||stock->cls!=resident_inventory::NativeSupply::cop_food)','eBoostRadiationRestore','eBoostHpRestore','if(!managed_medkit::valid(effect))','values.fRadiation>=0.f)):values.fSatiety<=0.f','selected_recipe','smart_cast<CAntirad*>','smart_cast<CFoodItem*>','GetRemainingUses()!=1','!concrete->CanDelete()','installed_recipe(kind)')
ordered(n,'OXRMP_PreviewMetabolismSupply','OXRMP_CaptureMetabolism','OXRMP_CaptureWounds','OXRMP_MetabolismClockReady','GodMode()','m_fAlcohol!=0.f','value.fSatiety','value.fRadiation','value.fMaxPowerUp','value.fPower','value.fHealth','value.fWoundsHeal','mw::valid(*wounds)','OXRMP_CommitMetabolismSupply','OXRMP_PreviewMetabolismSupply','CEntityCondition::ApplyInfluence(v,section)','CEntityCondition::UpdateWounds','OXRMP_CommitHealthPowerDeltas','m_fRadiation+=m_fDeltaRadiation','OXRMP_CaptureMetabolism','OXRMP_CaptureWounds','*metabolism==expected.metabolism','*wounds==expected.wounds','mw::bits(GetHealth())==expected.health_bits','HostParticipant::preview_metabolism_supply','metabolism_clock_bound_','wound_clock_current(step)','auto staged=wound_medicine_','staged.apply_stock(*r.timed)','HostParticipant::apply_metabolism_supply','OXRMP_CommitMetabolismSupply')
assert 'UseBy(' not in n and 'CInventory::Eat(' not in n and 'CActorCondition::ApplyInfluence(' not in n
reg=read('adapters/openxray16/managed_medkit_registry.inc')
ordered(reg,'MetabolismSupplyResult consume_managed_metabolism_supply','managed_medkit_inventory(r)','!before->metabolism','!before->wounds','metabolism_known','wound_known','damage_wound_owner','world_drop_blocked','bag.debit_plan(*before,kind,1','object->ID()!=plan->units.front().native','m_pInventory!=','selected_recipe(*object,kind)','preview_metabolism_supply(step,*recipe)','expected.metabolism=expected_effect->metabolism','expected.wounds=expected_effect->wounds','spending=true','bag.commit_debit','apply_metabolism_supply','r.actor->set_health','*actual==expected','count_kind(*actual,kind)+1!=count','Status::applied')
assert 'r.managed->medkit_fault=true;r.managed->wound_capture_fault=true' in reg
assert 'managed_consumable_native.inc' in read('adapters/openxray16/native_host_participant.inc')
assert 'OXRMP_CommitMetabolismSupply' in read('tools/patch_host_body.py')
print('MANAGED_CONSUMABLE_SOURCE_OK actual paid CFoodItem/CAntirad instant native effect, complete V5+wounds postcondition, only checked paid original HP/radiation booster lanes; unknown effects refused')

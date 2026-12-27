"""Read-only actual native bandage treatment provider; no speculative wire verb."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'ADD(CMedkit, CSE_ALifeItem, CLSID_IITEM_BANDAGE' in factory and 'ADD(CMedkit, CSE_ALifeItem, CLSID_IITEM_MEDKIT' in factory
catalog=(root/'adapters/openxray16/resident_medkit.hpp').read_text()
assert '{personal::Kind::bandage,"bandage",CLSID_IITEM_BANDAGE}' in catalog
native=(root/'adapters/openxray16/managed_medkit_native.hpp').read_text()
ordered(native,'installed_recipe(personal::Kind kind,bool durable_wounds)','kind==personal::Kind::bandage','bandage&&!durable_wounds','NativeSupply::private_recipe(kind)','section=native->section','values.Load(actual_section)','values.fTimeTotal>=0&&(durable_wounds','result.bleeding_rate=booster.fBoostValue','bandage&&!(result.wounds>0.f||result.bleeding_rate>0.f)','valid(result)','selected_medicine(CPhysicsShellHolder* object','smart_cast<CFoodItem*>','smart_cast<CMedkit*>','recipe(CEatableItemObject& item','item.cNameSect()!=native->section','item.GetClassId()!=native->cls','GetRemainingUses()!=1','installed_recipe(kind,durable_wounds)')
registry=(root/'adapters/openxray16/managed_medkit_registry.inc').read_text()
provider=registry[registry.index('consume_managed_medkit(Row& r,personal::Kind kind='):]
ordered(provider,'managed_medkit_inventory(r)','world_drop::count_kind(*before,kind)','known=r.managed->wound_known,bandage=kind==personal::Kind::bandage','bandage&&(!known||!before->wounds||before->wounds->rows.empty()||count>UINT8_MAX)','wound_medicine_.active()','known!=before->wounds.has_value()','damage_wound_owner()','bag.debit_plan(*before,kind,1,exact,owned)','selected_medicine(object,kind)','object->H_Parent()!=r.participant->actor_','recipe(*item,known,kind)','can_use(*medicine','medkit_treatment_ready(*medicine)','wound_capture_fault=true','bag.commit_debit','apply_medkit_treatment(*medicine)','expected.wounds=**actual','world_drop::count_kind(*after,kind)!=count-1','*after==expected','outcome.native_bandage_before=static_cast<std::uint8_t>(count)')
# K uses the same accepted exact next-solver treatment path, not the
# world drop/pick verbs. Its cap is scoped to actual durable wound ownership.
ordered(registry,'managed_bandage_treatment_ready(','installed_recipe(personal::Kind::bandage,true)','verified_managed_motion_scope','acknowledged_motion','wound_bound','wound_known','damage_wound_owner()','managed_medkit_inventory(*r)','actual->wounds.has_value()','managed_action_caps(','use_bandage_cap|native_guest_action::refresh_weapon_cap')
ordered(registry,'set_native_guest_action_host(lease,action_caps&~na::use_bandage_cap,false)','set_native_guest_treatment_host(lease,(action_caps&na::use_bandage_cap)!=0)','if(na::treatment_verb(verb))','na::bandage_treatment(verb)','caps&na::use_bandage_cap','medkit_request.emplace(accepted)','bool managed_medkit_step(','medkit_current(h,lease,binding,step,&accepted,&party)','na::bandage_treatment(verb)','na::treatment_verb(verb)?consume_managed_medkit(*live,treatment)')
for forbidden in ('UseBy(', 'ApplyInfluence(', 'ApplyBooster(', 'SetfHealth(', 'g_actor->'):
    assert forbidden not in '\n'.join(l.split('//',1)[0] for l in provider.splitlines())
print('MANAGED_BANDAGE_TREATMENT_SOURCE_OK actual exact bandage child debit and known durable wound treatment; separate exact next-solver typed treatment activation')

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
ordered(native,'personal::Kind kind=personal::Kind::medkit','kind==personal::Kind::bandage','bandage&&!durable_wounds','resident_inventory::recipe(kind)','NativeSupply::config(kind)','item.cNameSect()!=native->section','item.GetClassId()!=native->cls','GetRemainingUses()!=1','section=native->section','values.Load(item.cNameSect())','values.fTimeTotal>=0&&(durable_wounds','result.bleeding_rate=booster.fBoostValue','bandage&&!(result.wounds>0.f||result.bleeding_rate>0.f)','valid(result)')
registry=(root/'adapters/openxray16/managed_medkit_registry.inc').read_text()
provider=registry[registry.index('consume_managed_medkit(Row& r,personal::Kind kind='):]
ordered(provider,'managed_medkit_inventory(r)','world_drop::count_kind(*before,kind)','known=r.managed->wound_known,bandage=kind==personal::Kind::bandage','bandage&&(!known||!before->wounds||before->wounds->rows.empty())','wound_medicine_.active()','known!=before->wounds.has_value()','damage_wound_owner()','bag.debit_plan(*before,kind,1,exact,owned)','smart_cast<CMedkit*>(object)','object->H_Parent()!=r.participant->actor_','recipe(*item,known,kind)','can_use(*medicine','medkit_treatment_ready(*medicine)','wound_capture_fault=true','bag.commit_debit','apply_medkit_treatment(*medicine)','expected.wounds=**actual','world_drop::count_kind(*after,kind)!=count-1','*after==expected')
# A distinct use-bandage wire command must be explicitly negotiated later;
# legacy H-medkit, B-drop/N-pick, V/M-box semantics are unchanged.
assert 'consume_managed_medkit(*live)' in registry or 'consume_managed_medkit(*r)' in registry
assert 'use_bandage' not in (root/'core/include/oxrmp/native_guest_action.hpp').read_text()
for forbidden in ('UseBy(', 'ApplyInfluence(', 'ApplyBooster(', 'SetfHealth(', 'g_actor->'):
    assert forbidden not in '\n'.join(l.split('//',1)[0] for l in provider.splitlines())
print('MANAGED_BANDAGE_TREATMENT_SOURCE_OK actual exact bandage child debit and known durable wound treatment; separate future typed activation')

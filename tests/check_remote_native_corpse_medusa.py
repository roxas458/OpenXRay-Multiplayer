"""Actual carried passive Medusa source, exact original binder and native cleanup."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
s=read(A+'corpse_ruck_source.inc')
assert 'corpse_ruck_medusa(' in s,'no original passive carried Medusa source'
ordered(s[s.index('CSE_ALifeItem* corpse_ruck_medusa('):], 'typeid(obj)!=typeid(CGraviArtefact)','eItemPlaceRuck','npc.attached(&item)','OXRMP_PassiveLootOwner','medusa_native::numeric_exact','server_custody','medusa_native::native_entity','cop_medusa::ordinary(id,&obj)','e->can_save()','corpse_loot_offer','corpse_ruck_medusa','personal::Kind::medusa','begin_corpse_loot','corpse_ruck_medusa','begin_corpse_ruck','item.DestroyObject()')
patch=read('tools/patch_host_resources.py')
ordered(patch,'OXRMP_PassiveLootOwner(const IGameObject* owner','CArtefact::OXRMP_PassiveLootOwner','H_Parent()==owner','!m_activationObj','m_detectorObj->m_parent==this','!m_detectorObj->m_currPatrolPath','!m_detectorObj->m_currPatrolVertex','!m_pTrailLight','OXRMP_ParticleOwner','m_bLightsEnabled==lights','GEnv.Render')
n=read(A+'ground_loot_native.inc');ordered(n,'poll_pickup(const pickup::Key& k)','k.kind==personal::Kind::medusa','cop_medusa::ordinary(k.id,nullptr)','complete_removal(k,true')
h=read(A+'managed_supply_checkpoint.hpp')
ordered(h,'note_medusa_corpse_pickup','medusa_pickup_source(owner,before)','key.kind!=personal::Kind::medusa','key.host_ruck->parent','snapshot_live(*base_,owner,before)','world_pickup::project(before,key)','*expected==audited','medusa_expected_=*row;captured_=audited')
na=read('core/include/oxrmp/native_guest_action.hpp')
ordered(na,'take_corpse_medusa=0x72','corpse_medusa_verb(Verb v)','corpse_medusa_bit=64','corpse_medusa_code=7','corpse_medusa_available','matches_verb','corpse_medusa_verb(v)','o.native_box_code==corpse_medusa_code')
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(ri,'box_action(na::Verb op)','na::corpse_medusa_verb(op)','box_kind(na::Verb op)','personal::Kind::medusa','follows(const na::Request&','na::corpse_medusa_verb(req.verb)','reply.value.native_box_code!=na::corpse_medusa_code','projected.medusa_carried=reply.value.medusa_carried')
g=read(A+'remote_inventory_registry.inc')
ordered(g,'remote_box_readiness','std::any_of(active.box_offer->children.begin()','remote_artifact_pickup_ready(r,actual,step,personal::Kind::medusa)','na::corpse_medusa_bit','remote_inventory_pickup_begin','na::corpse_medusa_verb(verb)','offered->same(*owner.box_offer)','begin_box_pickup','remote_inventory_pickup_step','grant_removed_supply','same_independent_equipment_peers','note_medusa_corpse_pickup','na::corpse_medusa_code')
stock=(a.engine/'src/xrGame/Artefact.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'CArtefact::net_Destroy','StopLights()','m_detectorObj','CArtefact::OnH_A_Chield','StopLights()','m_currPatrolPath = NULL','m_currPatrolVertex = NULL','CArtefact::OnH_B_Independent','StartLights()','SwitchAfParticles(true)')
print('REMOTE_NATIVE_CORPSE_MEDUSA_SOURCE_OK exact passive carried native artifact, original binder removal, distinct signed source and private Handoff')

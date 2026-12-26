#!/usr/bin/env python3
"""Source-only proof for actual native/stock alias contact-only bodies."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
spawner=stock("xrServerEntities/object_factory_spawner.h")
factory=stock("xrServerEntities/object_factory_register.cpp")
host=read("adapters/openxray16/managed_stalker_contact_native.hpp")
physics=read("adapters/openxray16/native_host_primary_contact_world.inc")
classes=read("adapters/openxray16/native_host_contact_classes.hpp")
patch=read("tools/patch_host_primary_contact.py")
for kind,typ,cls,alias in (("stalker","CAI_Stalker","CLSID_AI_STALKER","AI_STL_S"),
    ("boar","CAI_Boar","CLSID_AI_BOAR","SM_BOARW"),("flesh","CAI_Flesh","CLSID_AI_FLESH","SM_FLESH"),
    ("blind_dog","CAI_Dog","CLSID_AI_DOG_RED","SM_DOG_S"),("zombie","CZombie","CLSID_AI_ZOMBIE","SM_ZOMBI"),
    ("snork","CSnork","CLSID_AI_SNORK","SM_SNORK"),("pseudodog","CAI_PseudoDog","CLSID_AI_DOG_BLACK","SM_P_DOG"),
    ("fracture","CFracture","CLSID_AI_FRACTURE","SM_IZLOM"),("tushkano","CTushkano","CLSID_AI_TUSHKANO","SM_TUSHK")):
    se="CSE_ALifeHumanStalker" if kind=="stalker" else "CSE_ALifeMonsterBase"
    assert f'ADD({typ}, {se}, {cls}' in factory,typ
    assert f'case make_clsid("{alias}"):' in spawner,alias
    assert f'case OXRMPHostContactKind::{kind}:return {{{cls},xray::make_clsid("{alias}")}};' in classes,kind
    assert f'typeid(*npc)==typeid({typ})' in host,typ
    assert f'case OXRMPHostContactKind::{kind}:' in physics,kind
assert "SM_DOG_F" not in classes and "CLSID_AI_DOG_PSY" not in classes
ordered(host,"scan.local_scan_complete","scan.epoch!=native::connection_epoch()","scan.level!=native::campaign_level()",
        "visit_managed_attention","step!=solved.step","const auto expected=host_contact_class(kind)",
        "expected.matches(cls)","source->birth(*npc,stalker)","scan.agents.same_birth(npc->ID(),birth)",
        "known->second.life!=AgentLife::alive","known->second.kind!=agent_kind","known->second.level!=scan.level",
        "stock->m_tClassID!=cls","stock->m_bALifeControl","stock->m_bOnline","stock->g_Alive()",
        "cls==expected.stock","HostAgentSource::stock_entity","HostAgentSource::census_entity",
        "native_body->CastAICharacter()","native_body->PhysicsRefObject()!=npc","native_body->b_exist","native_body->get_body()",
        "native_body->dSpace()","native_body->IsFreezed()","native_body->GetSpatialData().node_ptr","std::any_of(nearest.begin(),nearest.begin()+count","prior.id==npc->ID()||prior.row.body==native_body","const Candidate c{{native_body,npc,kind,cls}")
ordered(physics,"bool CPHWorld::HostStalkerCurrent","net_Find(row.id)!=row.object","row.object->GetClassId()!=row.cls",
        "host_contact_class(row.kind).matches(row.cls)","CastAICharacter()","body->m_creation_step!=row.creation",
        "row.owner->IsStalker()","body->RestrictionType()!=rtMonsterMedium",
        "d.node_ptr","SetHostStalkerContacts","rows[i].cls","HostStalkerCurrent(candidate)")
assert "u64 cls{}" in patch
assert "if(!managed_pair)obj2->near_callback(obj1);" in patch and "!managed_pair && usr_data_" in patch
assert "if(!suppress_pair_damage)" in patch and "RetireHostStalkerContact(this)" in patch
assert "m_steps_num-oxrmp_host_stalker_step>32" in physics and "HostPrimaryGeom(g.g1)" in physics
assert "CCharacterPhysicsSupport::etBitting, this" in stock("xrGame/ai/monsters/basemonster/base_monster.cpp")
support=stock("xrGame/CharacterPhysicsSupport.cpp")
assert "AllocateCharacterObject(CPHMovementControl::ai)" in support and "SetRestrictionType(rtMonsterMedium)" in support
assert "inherited::InitContact(c, do_collide" in stock("xrPhysics/PHAICharacter.cpp")
print("NATIVE_CONTACT_CANONICAL_CLASSES_SOURCE_OK exact canonical stock alias/body, actual native Tushkano geometry, no private callback/damage or broader mutation")

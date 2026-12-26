"""Exact optional stock contact-only source composition, not a retail test."""
from pathlib import Path
import argparse
import subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--engine",type=Path,required=True);p.add_argument("--mode",choices=("default","fixture"),required=True);a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(name):return (a.engine/"src"/name).read_text(encoding="utf-8-sig")
    world=read("xrPhysics/PHWorld.cpp");physics=read("xrPhysics/Physics.cpp");simple=read("xrPhysics/PHSimpleCharacter.cpp")
    if a.mode=="default":
        assert "HostPrimaryPairAllowed" not in physics and "native_host_primary_contact_world.inc" not in world
        return
    assert "native_host_primary_contact_world.inc" in world, "actual primary pair owner missing"
    # The physics target is created after xrGame in the pinned CMake tree.
    marker="target_compile_definitions(xrPhysics PRIVATE OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1)"
    assert marker in read("xrPhysics/CMakeLists.txt") and marker not in read("xrGame/CMakeLists.txt")
    assert "oxrmp_step_colliding=obj" in world and "EndStepContact" in world
    assert "HostPrimaryPairAllowed(obj1,obj2,o1,o2)" in physics
    assert "if (!managed_pair &&" in physics and "RecordHostPrimaryJoint" in physics and "EndHostPrimaryContact" in physics
    assert simple.count("if(!suppress_pair_damage)")==3 and "IsHostPrimaryContact(this,c)" in simple
    path=Path(__file__).resolve().parents[1]/"adapters"/"openxray16"
    native=(path/"native_host_primary_contact_world.inc").read_text()
    stance=native[native.index("bool CPHWorld::TryHostPrimaryStance"):native.index("bool oxrmp_try_host_primary_stance")]
    assert "ReadHostPrimaryPair(story_body,story_owner,contact)" in stance and "body_clearance(geometry,foot,envelope)" in stance
    assert stance.index("q_box(nearby")<stance.index("apply(resized)")<stance.index("apply(old)")
    assert "->SetPosition(" not in stance and "->Step(" not in stance and "->Freeze(" not in stance
    # Exact same ordinary stock contact joints, no callback or damage path
    # is opened for an arbitrary dynamic object, remote or model-only NPC.
    header=read("xrPhysics/PHWorld.h")
    assert "HostStalkerPair oxrmp_host_stalkers[8]" in header
    assert simple.index("RetireHostStalkerContact(this)")<simple.index("b_exist = false;",simple.index("void CPHSimpleCharacter::Destroy"))
    owner=(path/"managed_stalker_contact_native.hpp").read_text()
    runtime=(path/"runtime_impl.hpp").read_text()
    assert "visit_managed_attention" in owner and "step!=solved.step" in owner and "source->owns(*npc,stalker)" in owner
    assert "stock->m_bALifeControl" in owner and "stock->m_bOnline" in owner and "stock->g_Alive()" in owner
    assert "typeid(*npc)==typeid(CAI_Boar)" in owner and "typeid(*npc)==typeid(CAI_Flesh)" in owner
    assert "typeid(*stock)!=typeid(CSE_ALifeMonsterBase)" in owner and "stock->m_tClassID!=cls" in owner
    assert "row.object->cast_base_monster()" in native and "body->RestrictionType()!=rtMonsterMedium" in native
    assert "row.kind==OXRMPHostContactKind::boar?CLSID_AI_BOAR" in native
    assert "row.kind==OXRMPHostContactKind::blind_dog?CLSID_AI_DOG_RED:row.kind==OXRMPHostContactKind::zombie?CLSID_AI_ZOMBIE" in native
    assert "typeid(*npc)==typeid(CAI_Dog)" in owner and "typeid(*npc)==typeid(CZombie)" in owner
    assert "zombie->time_dead_start||zombie->com_man().ta_is_active()" in owner
    for kind,cls,factory_id in (("snork","CSnork","CLSID_AI_SNORK"),
            ("pseudodog","CAI_PseudoDog","CLSID_AI_DOG_BLACK"),("fracture","CFracture","CLSID_AI_FRACTURE")):
        assert "typeid(*npc)==typeid("+cls+")" in owner
        assert "kind=OXRMPHostContactKind::"+kind+";cls="+factory_id in owner
        assert "case OXRMPHostContactKind::"+kind+":" in native
    assert "mutant->com_man().is_jumping()||mutant->com_man().ta_is_active()||mutant->control().is_captured_pure()" in owner
    assert "row.kind==OXRMPHostContactKind::snork?CLSID_AI_SNORK:row.kind==OXRMPHostContactKind::pseudodog?CLSID_AI_DOG_BLACK:CLSID_AI_FRACTURE" in native
    assert 'CLSID_AI_DOG_PSY' not in native
    # Pinned stock factory and actual normal monster controller path, not
    # an invented or detached collision-only companion creature.
    factory=read("xrServerEntities/object_factory_register.cpp")
    assert 'ADD(CAI_Flesh, CSE_ALifeMonsterBase, CLSID_AI_FLESH' in factory
    assert 'ADD(CAI_Boar, CSE_ALifeMonsterBase, CLSID_AI_BOAR' in factory
    assert 'ADD(CAI_Dog, CSE_ALifeMonsterBase, CLSID_AI_DOG_RED' in factory and 'ADD(CZombie, CSE_ALifeMonsterBase, CLSID_AI_ZOMBIE' in factory
    assert 'ADD(CSnork, CSE_ALifeMonsterBase, CLSID_AI_SNORK' in factory
    assert 'ADD(CAI_PseudoDog, CSE_ALifeMonsterBase, CLSID_AI_DOG_BLACK' in factory
    assert 'ADD(CFracture, CSE_ALifeMonsterBase, CLSID_AI_FRACTURE' in factory
    assert "CCharacterPhysicsSupport::etBitting, this" in read("xrGame/ai/monsters/basemonster/base_monster.cpp")
    support=read("xrGame/CharacterPhysicsSupport.cpp")
    bitting=support[support.index("case etBitting:"):support.index("void CCharacterPhysicsSupport::SetRemoved")]
    assert "AllocateCharacterObject(CPHMovementControl::ai)" in bitting and "SetRestrictionType(rtMonsterMedium)" in bitting
    assert "managed_stalker_contact_native::clear();" in runtime and "managed_stalker_contact_native::refresh_owner_frame();" in runtime
    assert runtime.index("native_guest_host_runtime::update();")<runtime.index("managed_stalker_contact_native::refresh_owner_frame();")
    assert "net_Find(row.id)!=row.object" in native and "body->m_creation_step!=row.creation" in native and "body->get_body()!=row.ode" in native
    assert "row.owner->IsStalker()" in native and "CastAICharacter()" in native and "m_steps_num-oxrmp_host_stalker_step>32" in native
    assert "const auto* row=HostStalkerAllowed(other);" in native and "ordinary_outer==row->space&&HostPrimaryBodyCurrent" in native
    # The base CPHObject virtual is protected, while CPHSimpleCharacter's
    # override is public. Do not call it on an unchecked base pointer.
    base=read("xrPhysics/PHObject.h")
    method="virtual dGeomID dSpacedGeom()"
    assert base.rindex("protected:",0,base.index(method))>base.rindex("public:",0,base.index(method))
    simple_header=read("xrPhysics/PHSimpleCharacter.h")
    assert simple_header.rindex("public:",0,simple_header.index(method))>simple_header.rindex("protected:",0,simple_header.index(method))
    for wrong in ("a->dSpacedGeom()","b->dSpacedGeom()","body,body->get_body(),body->dSpacedGeom()"):
        assert wrong not in native
    assert "concrete->dSpacedGeom()" in native and "top=oxrmp_step_colliding==a?c1:c2" in native
    assert "if(oxrmp_host_contact.body==body)oxrmp_host_contact.revoked=true;" in native
    assert "return current&&ordinary_outer==p.body->dSpacedGeom();" in native
    assert "if(oxrmp_current_primary_other==oxrmp_host_contact.body)" in native # no NPC joint counted as actor0 receipt
    assert native.index("if(!HostPrimaryPairAllowed(top,counterpart")<native.index("!c1->HostPrimaryGeom(g.g1)")
    assert "ClearHostStalkerContacts();\n    oxrmp_host_contact={}" in native
    print("actual scoped primary actor0/stalker/boar/flesh/dog/zombie/snork/pseudodog/fracture contact-only route and collision-checked same-foot stance, ordinary pairs unchanged")
if __name__=="__main__":main()

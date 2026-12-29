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
    native=(path/"native_host_primary_contact_world.inc").read_text(encoding='utf-8-sig')
    stance=native[native.index("bool CPHWorld::TryHostPrimaryStance"):native.index("bool oxrmp_try_host_primary_stance")]
    assert "ReadHostPrimaryPair(body,owner,story_body,story_owner,contact)" in stance and "body_clearance(geometry,foot,envelope)" in stance
    assert stance.index("q_box(nearby")<stance.index("apply(resized)")<stance.index("apply(old)")
    assert "->SetPosition(" not in stance and "->Step(" not in stance and "->Freeze(" not in stance
    # Exact same ordinary stock contact joints, no callback or damage path
    # is opened for an arbitrary dynamic object, remote or model-only NPC.
    header=read("xrPhysics/PHWorld.h")
    assert "HostStalkerPair stalkers[8]" in header
    assert simple.index("RetireHostStalkerContact(this)")<simple.index("b_exist = false;",simple.index("void CPHSimpleCharacter::Destroy"))
    owner=(path/"managed_stalker_contact_native.hpp").read_text(encoding='utf-8-sig')
    runtime=(path/"runtime_impl.hpp").read_text(encoding='utf-8-sig')
    classes=(path/"native_host_contact_classes.hpp").read_text(encoding='utf-8-sig')
    assert "visit_managed_attention" in owner and "visit_managed_sensory_party" in owner and "step!=solved.step" in owner
    assert "HostStalkerCensusCurrent()" in native and "HostStalkerCensusPhase::committed" in native
    assert "source->birth(*npc,stalker)" in owner and "scan.agents.same_birth(npc->ID(),birth)" in owner and "scan.local_scan_complete" in owner
    assert "stock->m_bALifeControl" in owner and "stock->m_bOnline" in owner and "stock->g_Alive()" in owner
    assert "typeid(*npc)==typeid(CAI_Boar)" in owner and "typeid(*npc)==typeid(CAI_Flesh)" in owner
    assert "HostAgentSource::stock_entity(*stock,agent_kind)" in owner and "HostAgentSource::census_entity(*stock,agent_kind)" in owner and "stock->m_tClassID!=cls" in owner
    assert "row.object->cast_base_monster()" in native and "body->RestrictionType()!=rtMonsterMedium" in native
    assert "row.object->GetClassId()!=row.cls" in native and "host_contact_class(row.kind).matches(row.cls)" in native
    assert "rows[i].kind,rows[i].cls" in native and "u64 cls{}" in header
    assert "zombie->time_dead_start||zombie->com_man().ta_is_active()" in owner
    for kind,typ,factory_id,alias in (("stalker","CAI_Stalker","CLSID_AI_STALKER","AI_STL_S"),
            ("boar","CAI_Boar","CLSID_AI_BOAR","SM_BOARW"),("flesh","CAI_Flesh","CLSID_AI_FLESH","SM_FLESH"),
            ("blind_dog","CAI_Dog","CLSID_AI_DOG_RED","SM_DOG_S"),("zombie","CZombie","CLSID_AI_ZOMBIE","SM_ZOMBI"),
            ("snork","CSnork","CLSID_AI_SNORK","SM_SNORK"),("pseudodog","CAI_PseudoDog","CLSID_AI_DOG_BLACK","SM_P_DOG"),
            ("fracture","CFracture","CLSID_AI_FRACTURE","SM_IZLOM"),("tushkano","CTushkano","CLSID_AI_TUSHKANO","SM_TUSHK")):
        assert "typeid(*npc)==typeid("+typ+")" in owner
        assert "kind=OXRMPHostContactKind::"+kind+";" in owner
        assert "case OXRMPHostContactKind::"+kind+":" in native
        assert f'case OXRMPHostContactKind::{kind}:return {{{factory_id},xray::make_clsid("{alias}")}};' in classes
    assert "mutant->com_man().is_jumping()||mutant->com_man().ta_is_active()||mutant->control().is_captured_pure()" in owner
    assert "tushkano->is_under_control()||tushkano->GetScriptControl()||tushkano->anim().has_override_animation()" in owner
    assert 'CLSID_AI_DOG_PSY' not in classes and 'SM_DOG_F' not in classes
    # Pinned stock factory and actual normal monster controller path, not
    # an invented or detached collision-only companion creature.
    factory=read("xrServerEntities/object_factory_register.cpp")
    assert 'ADD(CAI_Flesh, CSE_ALifeMonsterBase, CLSID_AI_FLESH' in factory
    assert 'ADD(CAI_Boar, CSE_ALifeMonsterBase, CLSID_AI_BOAR' in factory
    assert 'ADD(CAI_Dog, CSE_ALifeMonsterBase, CLSID_AI_DOG_RED' in factory and 'ADD(CZombie, CSE_ALifeMonsterBase, CLSID_AI_ZOMBIE' in factory
    assert 'ADD(CSnork, CSE_ALifeMonsterBase, CLSID_AI_SNORK' in factory
    assert 'ADD(CAI_PseudoDog, CSE_ALifeMonsterBase, CLSID_AI_DOG_BLACK' in factory
    assert 'ADD(CFracture, CSE_ALifeMonsterBase, CLSID_AI_FRACTURE' in factory
    assert 'ADD(CTushkano, CSE_ALifeMonsterBase, CLSID_AI_TUSHKANO' in factory
    assert "CCharacterPhysicsSupport::etBitting, this" in read("xrGame/ai/monsters/basemonster/base_monster.cpp")
    support=read("xrGame/CharacterPhysicsSupport.cpp")
    bitting=support[support.index("case etBitting:"):support.index("void CCharacterPhysicsSupport::SetRemoved")]
    assert "AllocateCharacterObject(CPHMovementControl::ai)" in bitting and "SetRestrictionType(rtMonsterMedium)" in bitting
    assert "managed_stalker_contact_native::clear();" in runtime and "managed_stalker_contact_native::refresh_owner_frame();" in runtime
    assert runtime.index("native_guest_host_runtime::update();")<runtime.index("managed_stalker_contact_native::refresh_owner_frame();")
    assert "net_Find(row.id)!=row.object" in native and "body->m_creation_step!=row.creation" in native and "body->get_body()!=row.ode" in native
    assert "row.owner->IsStalker()" in native and "CastAICharacter()" in native and "m_steps_num-bank.step>32" in native
    assert "const auto* row=HostStalkerAllowed(*bank,other);" in native and "ordinary_outer==row->space&&HostPrimaryBodyCurrent" in native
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
    assert "if(bank.pair.body==body)bank.pair.revoked=true;" in native
    assert "HostActor0PairCurrent(*managed,p)&&ordinary_outer==p.body->dSpacedGeom();" in native
    assert "if(oxrmp_current_primary_other==row->pair.body)" in native # no NPC joint counted as actor0 receipt
    assert native.index("if(!HostPrimaryPairAllowed(top,counterpart")<native.index("!c1->HostPrimaryGeom(g.g1)")
    assert "ClearHostStalkerContacts(*row);\n    row->pair={}" in native
    print("actual scoped primary actor0/stalker/boar/flesh/dog/zombie/snork/pseudodog/fracture/tushkano contact-only route and collision-checked same-foot stance, ordinary pairs unchanged")
if __name__=="__main__":main()

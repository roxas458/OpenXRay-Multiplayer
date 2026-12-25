#!/usr/bin/env python3
"""Check the exact stock dependency/dispatch blockers before admitting a CActor.

This is a low-memory pinned-source witness, not a graphics or gameplay test.
The existing native Prepared fixture establishes actual unregistered CActor
construction and absence of physics/visual. Never execute an incomplete
CActor's OnChangeVisual/net_Import/OnEvent to provoke an engine crash.
"""
from pathlib import Path
import argparse
import re
import subprocess

PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
ROOT=Path(__file__).resolve().parents[1]

def check(ok,label):
    if not ok:
        raise AssertionError(label)

def section(text, signature, next_signature):
    start=text.index(signature)
    end=text.index(next_signature,start+len(signature))
    return text[start:end]

def code(text):
    # Ignore commented-out old paths. Preserve the active stock statements.
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)

def ordered(text,*needles):
    cursor=0
    for token in needles:
        cursor=text.index(token,cursor)+len(token)

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--engine',type=Path,default=ROOT/'engines/openxray16')
a=p.parse_args()
engine=a.engine.resolve()
head=subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()
check(head==PIN,'unexpected stock source revision')
def stock(path):
    return code(subprocess.check_output(['git','-C',str(engine),'show',f'{PIN}:{path}'],encoding='utf-8-sig'))

actor_net=stock('src/xrGame/Actor_Network.cpp')
actor=stock('src/xrGame/Actor.cpp')
go=stock('src/xrGame/GameObject.cpp')
physics=stock('src/xrGame/CharacterPhysicsSupport.cpp')
objects=stock('src/xrEngine/xr_object_list.cpp')
level=stock('src/xrGame/Level.cpp')

# Generic model installation is not an isolated renderer operation for CActor.
setter=section(go,'void CGameObject::cNameVisual_set','void CGameObject::processing_activate')
ordered(setter,'renderable.visual = GEnv.Render->model_Create(N.c_str());','OnChangeVisual();')
change=section(actor_net,'void CActor::OnChangeVisual()','void CActor::ChangeVisual(')
ordered(change,'IKinematicsAnimated* V = smart_cast<IKinematicsAnimated*>(Visual());','if (V)',
        'CStepManager::reload(cNameSect().c_str());','SetCallbacks();','m_anims->Create(V);',
        'reattach_items();','m_pPhysics_support->in_ChangeVisual();')
check('if (m_pPhysics_support)' not in change,'stock animated visual physics dependency changed')
physical_change=section(physics,'void CCharacterPhysicsSupport::in_ChangeVisual()','bool CCharacterPhysicsSupport::CanRemoveObject()')
ordered(physical_change,'m_EntityAlife.Visual()','destroy_animation_collision();','destroy(m_interactive_motion);')
load=section(actor,'void CActor::Load(LPCSTR section)','void CActor::')
check('inherited::Load(section);' in load and 'character_physics_support()->movement()' in load,
      'stock Load no longer has the expected model/physics dependency')
construct=section(actor,'IFactoryObject* CActor::_construct()','bool CActor::use_center_to_aim()')
ordered(construct,'new<CCharacterPhysicsSupport>','CEntityAlive::_construct()','CInventoryOwner::_construct()','CStepManager::_construct()')

prepared=(ROOT/'adapters/openxray16/prepared_guest_actor.inc').read_text(encoding="utf-8-sig")
patch=(ROOT/'tools/patch_prepared_guest_actor.py').read_text(encoding="utf-8-sig")
check('new CActor(true)' in prepared and 'a.CEntity::_construct()' in prepared,
      'Prepared no longer constructs the actual detached actor and native condition')
# Since the matched physics stage, extra native resources may exist but only
# under the private dormant controller proof. In both branches the actor
# remains visually absent, with no physics world shell or spatial registration.
detached=section(prepared,'bool Prepared::unregistered()','std::optional<Prepared::Witness> Prepared::witness()')
ordered(detached,'!a.getReady()&&!a.is_spawned()&&!a.Local()&&!a.processing_enabled()',
        '!a.getVisible()&&!a.H_Parent()&&!a.Visual()&&!a.physics_shell()',
        '#if defined(OXRMP_PREPARED_GUEST_PHYSICS)',
        '(physics_?physics_intact():(!a.character_physics_support()&&!a.m_phSoundPlayer))',
        '#else','!physics_&&!a.character_physics_support()&&!a.m_phSoundPlayer',
        '#endif','!a.spatial.node_ptr','!a.m_memory','!Engine.Sheduler.Registered(&a)')
physics_owner=(ROOT/'adapters/openxray16/prepared_guest_physics.inc').read_text(encoding="utf-8-sig")
inert=section(physics_owner,'bool Prepared::physics_intact()','bool Prepared::prepare_physics(')
ordered(inert,'!game_.alive()||physics_world()',
        'support->Type()==CCharacterPhysicsSupport::etActor','movement->prepared_dormant_single(&a)',
        'a.prepared_material_intact()','a.CStepManager::prepared_for(&a)',
        'a.m_phSoundPlayer->prepared_empty_for(&a)','support->ph_sound_player()->prepared_empty_for(&a)',
        '!a.IsSheduled()&&!a.m_pPhysicsShell')
check('m_pPhysics_support = nullptr;' in patch,
      'detached actor constructor no longer clears physics support')
# The native fixture checks the actual object through this exact preflight,
# not a model-only fake: allocation must succeed and unregistered() must hold.
fixture=(ROOT/'tests/native_prepared_guest_actor.cpp').read_text(encoding="utf-8-sig")
check('Prepared::allocate()' in fixture and 'prepared&&prepared->unregistered()' in fixture,
      'native Prepared prerequisite fixture missing')

# A dormant net_Ready=false actor can still be found by the stock ID map.
register=section(objects,'void CObjectList::net_Register(','void CObjectList::net_Unregister(')
check('map_NETID[O->ID()] = O;' in register and 'Ready' not in register and 'objects_sleeping' not in register,
      'stock registration contract changed: re-audit exact readiness/ownership handling')
unregister=section(objects,'void CObjectList::net_Unregister(','int g_Dump_Export_Obj')
check('map_NETID[O->ID()] = NULL;' in unregister,
      'stock unregister contract changed: re-audit exact pointer removal')
# Stock event/import dispatch resolves that map without the Ready/Remote gate.
events=section(level,'void CLevel::cl_Process_Event(','void CLevel::ProcessGameEvents()')
ordered(events,'Objects.net_Find(dest)','smart_cast<CGameObject*>(O)','Game().OnDestroy(GO);','GO->OnEvent(P, type);')
check(not re.search(r'\b(?:Ready|getReady|processing_enabled|Remote)\s*\(',events),
      'stock event dispatch now has an admission guard: re-audit')
imports=section(objects,'void CObjectList::net_Import(','void CObjectList::Load()')
ordered(imports,'net_Find(ID)','if (P)','P->net_Import(*Packet);')
check(not re.search(r'\b(?:Ready|getReady|processing_enabled|Remote)\s*\(',imports),
      'stock update dispatch now has an admission guard: re-audit')

# The real actor's eventual renderer path is already present; do not create an
# extra model/proxy when an independently registered real CActor is admitted.
render=section(actor,'void CActor::renderable_Render(','bool CActor::renderable_ShadowGenerate()')
ordered(render,'inherited::renderable_Render(context_id, root);','CInventoryOwner::renderable_Render(context_id, root);')
base_render=section(go,'void CGameObject::renderable_Render(','GameObjectSavedPosition CGameObject::ps_Element(')
ordered(base_render,'MakeMeCrow();','GEnv.Render->add_Visual(context_id, root, Visual(), XFORM());')
print('NATIVE_ACTOR_VISUAL_ADMISSION_BLOCKED: actual Prepared prerequisites, stock visual physics dependency and unguarded ID dispatch witnessed')

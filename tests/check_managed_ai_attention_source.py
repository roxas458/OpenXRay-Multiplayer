"""Read-only validation of actual stock native sight and single-shot AI path, no build."""
from pathlib import Path
import argparse
import ast
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
import patch_managed_ai_attention as patch
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--engine',type=Path,required=True)
engine=p.parse_args().engine.resolve()
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
path=engine/'src/xrGame/sight_action.cpp'
before=path.read_bytes()
assert b'managed_ai_attention' not in before
out=patch.edits(engine,{})
game=engine/'src/xrGame'
assert set(out)=={path,game/'ai/stalker/ai_stalker.h',game/'ai/stalker/ai_stalker.cpp',game/'stalker_alife_actions.cpp',game/'object_actions.cpp',game/'WeaponMagazined.h',game/'WeaponMagazined.cpp',game/'ai/monsters/basemonster/base_monster.h',game/'ai/monsters/basemonster/base_monster_startup.cpp',game/'ai/monsters/basemonster/base_monster_think.cpp'}
source=out[path]
assert path.read_bytes()==before
assert source.count(b'oxrmp::managed_ai_attention_native::look(object(), oxrmp_point)')==1
old=b'    else\n        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), m_path);'
section=source.split(b'void CSightAction::execute_cover()')[1].split(b'void CSightAction::execute_search()')[0]
assert section.index(old)<section.index(b'managed_ai_attention_native::look')<section.index(b'#ifdef SIGHT_TEST')
assert b'if (m_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path)' in section
assert b'SetPointLookAngles(oxrmp_point' in section and b'SetFirePointLookAngles' not in section
new=(root/'adapters/openxray16/managed_ai_attention_native.hpp').read_text()
for inc in ['stalker_movement_manager_smart_cover.h','stalker_alife_actions.h','stalker_alife_planner.h','stalker_planner.h','visual_memory_manager.h','relation_registry.h']:
    assert '#include "'+inc+'"' in new and (engine/'src/xrGame'/inc).exists()
assert 'CStalkerActionNoALife' in new and 'eWorldOperatorALifeEmulation' in new
assert 'tfGetRelationType(&guest)' in new and 'form->_RayQuery' in new and 'ObjectSpace.RayPick' in new
assert 'GetCommunityRelation(npc.Community(),guest.Community())' in new
assert 'thread_local std::optional<Frame> hint;' in new
assert all(word not in new for word in ('force_enemy','set_enemy','net_Relcase','spatial_register'))
assert 'refresh_owner_frame();' in (root/'adapters/openxray16/runtime_impl.hpp').read_text()
action=out[game/'stalker_alife_actions.cpp']
assert b'eObjectActionFire1:eObjectActionAimReady1,oxrmp_item,1,1,300,300' in action
assert action.index(b'OXRMP_ManagedWeaponThreat(true)')<action.index(b'eObjectActionFire1:eObjectActionAimReady1')
assert b'object().OXRMP_ManagedWeaponThreat()&&object().g_Alive()' in action
assert b'object().inventory().Action(kWPN_FIRE,CMD_STOP)' in action
assert b'&& !OXRMP_ManagedWeaponThreat()' in out[game/'ai/stalker/ai_stalker.cpp']
assert b'std::atomic<bool> m_oxrmp_managed_weapon_threat{false}' in out[game/'ai/stalker/ai_stalker.h']
triggers=out[game/'object_actions.cpp'].split(b'void CObjectActionFire::initialize()')[1].split(b'void CObjectActionFireNoReload::initialize()')[0]
assert triggers.count(b'permit_trigger(object(),m_item)')==2
assert triggers.index(b'!m_object->can_kill_member()')<triggers.index(b'permit_trigger(object(),m_item)')
weapon=out[game/'WeaponMagazined.cpp']
fire=weapon.split(b'void CWeaponMagazined::state_Fire(float dt)')[1].split(b'void CWeaponMagazined::state_Misfire')[0]
assert fire.index(b'permit_stock_shot(*this')<fire.index(b'CheckForMisfire()')<fire.index(b'++m_iShotNum;')<fire.index(b'OnShot();')<fire.index(b'FireTrace(p1, d)')
assert b'current_ray?p1:m_vStartPos,current_ray?d:m_vStartDir' in fire
assert b'm_bFireSingleShot=false;StopShooting();SwitchState(eIdle);return' in fire
assert b'GetState()==eIdle&&GetNextState()==eIdle' in weapon
assert b'ShotPermit m_oxrmp_managed_fire{}' in out[game/'WeaponMagazined.h']
for fact in ('source->owns(npc,true)','stock->ID_Parent!=npc.ID()','stock->owner!=&source->local','item->m_pInventory!=&npc.inventory()',
             'typeid(*weapon)==typeid(CWeaponPM)','typeid(*weapon)==typeid(CWeaponFORT)','typeid(*weapon)==typeid(CWeaponHPSA)',
             'managed_projectile_ready(guest,pose,solved.step)','form->Owner()!=static_cast<const IGameObject*>(&guest)',
             'npc.g_fireParams(&weapon,origin,direction)','live->incarnation==permit.incarnation','hint->actor.birth!=permit.birth','u32(Device.dwTimeGlobal-permit.issued)>250',
             'if(!npc.OXRMP_ManagedWeaponThreat())return true;','if(!owned_threat(npc))return false;', 'if(!permit.active())return true;'):
    assert fact in new, fact
assert 'FireTrace(' not in new and 'u_EventSend(' not in new and 'AddBullet(' not in new
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
for gun in ('PM','FORT','HPSA'):
    assert 'ADD(CWeapon'+gun+', CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_'+gun in factory
pistol=game/'WeaponCustomPistol.cpp'
assert 'm_bFireSingleShot = true;' in pistol.read_text()
# Genuine point-only native mutant movement uses the original stock action,
# path, direction and sound control, without private enemy registration.
mutant=out[game/'ai/monsters/basemonster/base_monster_think.cpp']
assert mutant.count(b'oxrmp::managed_ai_attention_native::monster_threat(*this,oxrmp_threat)')==2
assert mutant.index(b'StateMan->update();')<mutant.index(b'set_retreat_from_point(oxrmp_threat.foot)')<mutant.index(b'TranslateActionToPathParams();')
assert b'set_target_point(ai().level_graph().vertex_position(oxrmp_threat.vertex),oxrmp_threat.vertex)' in mutant
assert b'dir().face_target(oxrmp_threat.foot)' in mutant and b'MonsterSound::eMonsterSoundPanic' in mutant
startup=out[game/'ai/monsters/basemonster/base_monster_startup.cpp']
assert startup.count(b'm_oxrmp_managed_threat_path=false;')==2
for fact in ('typeid(monster)==typeid(CAI_Boar)','typeid(monster)==typeid(CAI_Flesh)','source->owns(monster,false)',
             'managed_relation::monster_matches(guest,*seed)','monster.EnemyMan.is_enemy(&guest)',
             'monster.control().path_builder().accessible(vertex)','graph.inside(vertex,guest.Position())'):
    assert fact in new, fact
assert 'HitEntity(' not in mutant.decode() and 'EnemyMan.add_enemy' not in new
species=(root/'adapters/openxray16/managed_relation_native.hpp').read_text()
assert 'NO_MONSTER_COMMUNITY_INDEX' in species and 'MONSTER_COMMUNITY::OXRMP_IndexCount()' in species
assert 'a.id_Team=seed->team;a.id_Squad=seed->squad;a.id_Group=seed->group;' in species
assert 'a.monster_community->set(seed->species)' in species
assert 'managed_relation::prepare_monster(*actor_,*e)' in (root/'adapters/openxray16/native_host_participant.inc').read_text()
assert 'm_current_index = NO_MONSTER_COMMUNITY_INDEX' in (game/'monster_community.cpp').read_text()
assert 'monster_community->set(pSettings->r_string(section, "species"))' in (game/'entity_alive.cpp').read_text()
for name in ['patch_managed_ai_attention.py','patch_openxray.py']:ast.parse((root/'tools'/name).read_text())
print('PINNED_MANAGED_AI_NATIVE_WEAPON_SOURCE_OK (actual idle sight/stock goal and exact marked single-shot guard, no retained target)')

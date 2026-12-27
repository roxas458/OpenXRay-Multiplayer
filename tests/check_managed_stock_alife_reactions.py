#!/usr/bin/env python3
"""Actual stock ALife patrol/weapon response and bounded special-mutant expansion."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text()
def stock(p):return (engine/'src/xrGame'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
sys.path.insert(0,str(root/'tools'))
from patch_managed_ai_attention import edits
patched=edits(engine,{})
def overlay(p):return patched[engine/'src/xrGame'/p].decode('utf-8-sig').replace('\r\n','\n')
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
roam=ai[ai.index('bool stock_alife_action('):ai.index('std::uint64_t stalker_sight_incarnation(')]
ordered(roam,'!smart_only&&idle_action(npc)','brain.current_action_id()!=StalkerDecisionSpace::eWorldOperatorALifePlanner',
    'dynamic_cast<CStalkerALifePlanner*>','!alife||!alife->initialized()',
    'sight_only&&alife->current_action_id()==StalkerDecisionSpace::eWorldOperatorSmartTerrainTask',
    'typeid(alife->current_action())==typeid(CStalkerActionSmartTerrain)','if(smart_only)return false',
    'StalkerDecisionSpace::eWorldOperatorSolveZonePuzzle','typeid(alife->current_action())==typeid(CStalkerActionSolveZonePuzzle)',
    'npc.GetScriptControl()','npc.IsTalking()','npc.memory().enemy().selected()','stock_alife_action(npc,purpose==policy::Purpose::stock_sight)')
assert 'npc.OXRMP_ManagedWeaponThreat()&&!sensory_hints.empty()&&idle(npc)' in ai
planner=stock('stalker_alife_planner.cpp')
ordered(planner,'xr_new<CStalkerActionSmartTerrain>','eWorldOperatorSmartTerrainTask','xr_new<CStalkerActionSolveZonePuzzle>','eWorldOperatorSolveZonePuzzle')
original=stock('stalker_alife_task_actions.cpp')
solved=original[original.index('void CStalkerActionSolveZonePuzzle::initialize()'):original.index('void CStalkerActionSolveZonePuzzle::finalize()')]
ordered(solved,'set_path_type(MovementManager::ePathTypeGamePath)','set_movement_type(eMovementTypeWalk)','set_mental_state(eMentalStateFree)',
    'CSightAction(SightManager::eSightTypeCover, false, true)')
out=overlay('stalker_alife_task_actions.cpp')
ordered(out,'void CStalkerActionSolveZonePuzzle::initialize()','OXRMP_ManagedWeaponThreat(false)','inherited::initialize()',
    'void CStalkerActionSolveZonePuzzle::finalize()','OXRMP_ManagedWeaponThreat()','CMD_STOP','OXRMP_ManagedWeaponThreat(false)',
    'void CStalkerActionSolveZonePuzzle::execute()','inherited::execute()','#ifndef GRENADE_TEST','weapon_goal(object(),oxrmp_item)',
    'OXRMP_ManagedWeaponThreat(true)','eObjectActionFire1:eObjectActionAimReady1','return;',
    'CMD_STOP','m_stop_weapon_handling_time','eObjectActionStrapped')
# No modification of original stock SmartTerrain task implementation.
assert out[out.index('void CStalkerActionSmartTerrain::initialize()'):]==original[original.index('void CStalkerActionSmartTerrain::initialize()'):]
patrol=ai[ai.index('bool patrol_sight_look('):ai.index('WeaponGoal weapon_goal(')]
ordered(patrol,'stock_alife_action(npc,true,true)','movement_type()==MonsterSpace::eMovementTypeWalk',
    '!npc.movement().detail().path().empty()','!npc.animation_movement_controlled()','look_current(npc,point,policy::Purpose::stock_sight)','return walking()')
sight=overlay('sight_action.cpp')
path=sight[sight.index('void CSightAction::execute_path_direction()'):sight.index('void CSightAction::execute_direction()')]
ordered(path,'SetDirectionLook();','if(!m_torso_look)','patrol_sight_look','SetPointLookAngles(oxrmp_point,yaw,pitch',
    'angle_difference(yaw,body.target.yaw)<=PI_DIV_6','angle_difference(yaw,body.current.yaw)<=PI_DIV_6',
    'm_head.target.yaw=yaw','if(!m_no_pitch)object().movement().m_head.target.pitch=pitch')
for forbidden in ('m_body.target=','set_desired_position','set_goal(','SetFirePointLookAngles'):
    assert forbidden not in path,forbidden
# Exact stock ordinary Pseudogigant attack is not the special actor0 stomp.
giant=stock('ai/monsters/pseudogigant/pseudo_gigant.cpp')
assert 'AddAnim(eAnimAttack, "stand_attack_"' in giant and 'LinkAction(ACT_ATTACK, eAnimAttack)' in giant
assert 'set_threaten_data("stand_kick_0", 0.43f)' in giant
state=stock('ai/monsters/pseudogigant/pseudogigant_state_manager.cpp')
assert 'CStateMonsterAttack<CPseudoGigant>' in state and 'case eWeak: state_id = eStateAttack;' in state
assert 'AddAnim(eAnimAttack, "stand_idle_"' in stock('ai/monsters/chimera/chimera.cpp') # do not arm as melee
species=read('adapters/openxray16/managed_melee_species_native.hpp')
ordered(species,'typeid(monster)==typeid(CPseudoGigant)','CLSID_AI_GIANT','SM_GIANT','is_under_control()',
    'typeid(*monster.StateMan)!=typeid(CStateManagerGigant)','animation_movement_controlled()','has_override_animation()',
    'kind=Species::gigant','monster.com_man().is_jumping()||monster.can_attack_on_move()',
    'case Species::gigant:return {CLSID_AI_GIANT,xray::make_clsid("SM_GIANT")}',
    'expected==Species::gigant','OXRMP_MatchesScriptPair(cls,"CPseudoGigant","se_monster.se_monster","gigant_s")',
    'HostAgentSource::census_entity','body->RestrictionType()!=rtMonsterMedium','threshold<=1.f&&fis_zero(threshold)')
assert 'case MeleeSpecies::gigant:return true;' in read('core/include/oxrmp/managed_melee.hpp')
assert 'kind=Species::chimera' not in species
notice=ai[ai.index('std::uint64_t notice_incarnation('):ai.index('thread_local std::uint64_t melee_serial')]
ordered(notice,'typeid(CPsyDogPhantom)','CLSID_AI_DOG_PSY_PHANTOM','SM_DOG_F','!b.can_be_seen()','b.is_drag_anim_jump()','b.is_animated()',
    'HasUnderControl()','need_shotmark()','current_incarnation(monster,false,source,epoch)','managed_melee_species_native::ready',
    'typeid(CChimera)','SM_CHIMS','typeid(CBurer)','SM_BURER','typeid(CController)','SM_CONTR',
    'typeid(CAI_Bloodsucker)','SM_BLOOD','typeid(CPsyDog)','SM_DOG_P','configured_class(monster,cls)',
    'cse->m_bALifeControl','cse->m_bOnline','source.sim.objects().object(monster.ID(),true)!=cse',
    'HostAgentSource::census_entity','canonical_incarnation(monster,false,source,epoch)')
for forbidden in ('EnemyMan.add_enemy','EnemyMemory.add_enemy','set_action(','psy_fire(','on_threaten_execute(','monster.jump(','GE_HIT'):
    assert forbidden not in notice,forbidden
print('MANAGED_STOCK_ALIFE_REACTIONS_SOURCE_OK stock ALife weapon loop, read-only path glance, exact ordinary gigant melee, native special notices')

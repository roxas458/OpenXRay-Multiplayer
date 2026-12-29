#!/usr/bin/env python3
"""Read-only proof of actual stock alias head-only sight, not combat admission."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
def read(p):return (r/p).read_text()
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
spawner=stock('xrServerEntities/object_factory_spawner.h')
assert 'case make_clsid("AI_STL_S"):' in spawner and 'return SpawnCategory::CreaturesStalkers;' in spawner
native=read('adapters/openxray16/managed_ai_attention_native.hpp')
assert 'std::uint64_t canonical_incarnation(' in native
canon=native.split('std::uint64_t canonical_incarnation(',1)[1].split('std::uint64_t current_incarnation(',1)[0]
for token in ('scan.local_scan_complete','scan.epoch!=epoch','scan.level!=native::campaign_level()',
              'source.birth(obj,stalker)','scan.agents.same_birth(obj.ID(),witness)','AgentLife::alive',
              'row->second.story!=obj.story_id()','row->second.section!=section_id(obj.cNameSect().c_str())'):
    assert token in canon,token
direct=native.split('std::uint64_t current_incarnation(',1)[1].split('CStalkerActionNoALife* idle_action(',1)[0]
assert 'source.owns(obj,stalker)' in direct and 'canonical_incarnation(obj,stalker,source,observed_epoch)' in direct
alias=native.split('std::uint64_t stalker_sight_incarnation(',1)[1].split('bool relation_current(',1)[0]
ordered(alias,'!npc.memory().visual().enabled()||npc.memory().visual().visible_right_now(g_actor)','purpose==policy::Purpose::stock_sight&&','npc.animation_movement_controlled()||!npc.getVisible()||!npc.Visual()||!npc.GetCForm()','current_incarnation(npc,true,source,observed_epoch)','purpose!=policy::Purpose::stock_sight',
        'typeid(npc)!=typeid(CAI_Stalker)','npc.GetClassId()!=xray::make_clsid("AI_STL_S")',
        'idle(npc,purpose)',
        'dynamic_cast<const CSE_ALifeHumanStalker*>','entity->m_tClassID!=npc.GetClassId()',
        'entity->owner!=&source.local','entity->m_bALifeControl','entity->m_bOnline',
        'source.sim.objects().object(npc.ID(),true)!=entity','census_entity(*entity,AgentKind::stalker)',
        'canonical_incarnation(npc,true,source,observed_epoch)')
# Both stock factory branches preserve the same actual current host
# visibility result, before returning even the direct inherited birth.
memory=stock('xrGame/visual_memory_manager.cpp').split('bool CVisualMemoryManager::visible_right_now(',1)[1]
ordered(memory,'if (!m_objects)','should_ignore_object(game_object)','object_id(game_object)',
        'visible(mask())','m_level_time < m_last_update_time')
attention=native.split('std::optional<policy::Vec> attention(',1)[1].split('bool owned_threat(',1)[0]
assert 'stalker_sight_incarnation(npc,*source,purpose,frame.epoch)' in attention and 'IdleFacts facts{allowed_world(),incarnation!=0' in attention
look=native.split('bool cohort_stalker_sight(',1)[1].split('bool look_current(',1)[0]
ordered(look,'stalker_sight_incarnation(npc,*source,purpose,epoch)','select_sensory_point(npc','Level().Objects.net_Find(id)!=&npc',
        'HostAgentSource::bind(*g_actor)','stalker_sight_incarnation(npc,*proof,purpose,epoch)!=incarnation','point=*result')
assert 'return cohort_stalker_sight(npc,point,purpose)' in native
assert 'look_current(npc,point,policy::Purpose::stock_sight)' in native
assert 'look_current(npc,point,policy::Purpose::hostile_action)' in native
weapon=native.split('CWeaponMagazined* stock_managed_weapon(',1)[1].split('bool ordinary_cartridge(',1)[0]
assert 'managed_npc_fire_stock::weapon_source(npc,*weapon,*source)' in weapon and 'source_incarnation(npc)' in weapon
assert 'if(purpose==policy::Purpose::hostile_action)' in alias and 'managed_npc_fire_stock::source_incarnation' in alias
assert 'stalker_sight_incarnation' not in weapon
assert 'set_goal' not in alias and 'EnemyMan' not in alias and 'callback(' not in alias
patch=read('tools/patch_managed_ai_attention.py')
assert 'm_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path' in patch
assert 'sight_look(object(), oxrmp_point)' in patch and 'SetPointLookAngles(oxrmp_point' in patch
assert 'SetFirePointLookAngles(oxrmp_point' not in patch
print('MANAGED_STALKER_ALIAS_SIGHT_SOURCE_OK exact AI_STL_S stock CAI_Stalker, canonical birth/current native CSE, real head-only sight and separately exact stock firearm alias gate')

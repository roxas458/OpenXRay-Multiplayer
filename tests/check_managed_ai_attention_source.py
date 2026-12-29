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
assert set(out)=={path,game/'ai/stalker/ai_stalker.h',game/'ai/stalker/ai_stalker.cpp',game/'stalker_animation_manager.h',game/'stalker_animation_callbacks.cpp',game/'stalker_animation_torso.cpp',game/'stalker_alife_actions.cpp',game/'stalker_alife_task_actions.cpp',game/'object_actions.cpp',game/'WeaponMagazined.h',game/'WeaponMagazined.cpp',game/'ai/monsters/melee_checker.h',game/'ai/monsters/basemonster/base_monster.h',game/'ai/monsters/basemonster/base_monster_startup.cpp',game/'ai/monsters/basemonster/base_monster_think.cpp',game/'ai/monsters/basemonster/base_monster.cpp',game/'ai/monsters/control_animation.h',game/'ai/monsters/control_animation.cpp',game/'ai/monsters/control_animation_base.h',game/'ai/monsters/control_animation_base.cpp',game/'ai/monsters/control_threaten.h',game/'ai/monsters/control_threaten.cpp',game/'ai/monsters/control_manager_custom.cpp',game/'ai/monsters/pseudogigant/pseudo_gigant.h',game/'ai/monsters/pseudogigant/pseudo_gigant.cpp',game/'ai/monsters/bloodsucker/bloodsucker.cpp',game/'ai/monsters/monster_hit_memory.h',game/'ai/monsters/monster_hit_memory.cpp'}
# Original native memory lasts 50 seconds; count both genuine native
# writes from HitSignal's own sound and direct memory record. No skipped
# stock HitSignal or synthetic target/AI link.
stock=game/'ai/monsters'
assert 'HitMemory.init_external(this, 50000);' in (stock/'basemonster/base_monster.cpp').read_text()
feel=(stock/'basemonster/base_monster_feel.cpp').read_text()
assert 'HitMemory.add_hit(who, eSideFront);' in feel and 'HitMemory.add_hit(who, hit_side);' in feel
hit_h=out[stock/'monster_hit_memory.h'];hit_cpp=out[stock/'monster_hit_memory.cpp']
assert b'u64 m_oxrmp_hit_revision{};' in hit_h and b'OXRMP_ManagedHitRevision()const noexcept' in hit_h
assert hit_cpp.index(b'if(m_oxrmp_hit_revision!=u64(-1))++m_oxrmp_hit_revision;')<hit_cpp.index(b'SMonsterHit new_hit_info')
for folder in ('boar','dog','pseudodog','fracture','flesh','tushkano','pseudogigant','snork'):
    state_file=stock/folder/(folder+'_state_manager.cpp')
    state=state_file.read_text()
    assert 'add_state(eStateHitted,' in state and 'eStateAttack' in state,folder
source=out[path]
# Check the stock line boundary using the checkout's actual convention;
# do not normalize bytes here and hide a patch introducing mixed newlines.
nl=b'\r\n' if b'\r\n' in before else b'\n'
assert nl==b'\n' or b'\n' not in source.replace(nl,b'')
assert path.read_bytes()==before
assert source.count(b'oxrmp::managed_ai_attention_native::sight_look(object(), oxrmp_point)')==1
old=b'    else'+nl+b'        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), m_path);'
section=source.split(b'void CSightAction::execute_cover()')[1].split(b'void CSightAction::execute_search()')[0]
assert section.index(old)<section.index(b'managed_ai_attention_native::sight_look')<section.index(b'#ifdef SIGHT_TEST')
assert b'if (m_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path)' in section
assert b'SetPointLookAngles(oxrmp_point' in section and b'SetFirePointLookAngles' not in section
new=(root/'adapters/openxray16/managed_ai_attention_native.hpp').read_text(encoding='utf-8-sig')
for inc in ['stalker_movement_manager_smart_cover.h','stalker_alife_actions.h','stalker_alife_planner.h','stalker_planner.h','visual_memory_manager.h','relation_registry.h']:
    assert '#include "'+inc+'"' in new and (engine/'src/xrGame'/inc).exists()
assert 'CStalkerActionNoALife' in new and 'eWorldOperatorALifeEmulation' in new
assert 'tfGetRelationType(&guest)' in new and 'form->_RayQuery' in new and 'ObjectSpace.RayPick' in new
assert 'GetCommunityRelation(npc.Community(),guest.Community())' in new
assert 'thread_local std::vector<Frame> sensory_hints;' in new and 'thread_local std::optional<Frame> hint;' not in new
assert all(word not in new for word in ('force_enemy','set_enemy','net_Relcase','spatial_register'))
assert 'refresh_owner_frame();' in (root/'adapters/openxray16/runtime_impl.hpp').read_text(encoding='utf-8-sig')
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
for fact in ('managed_npc_fire_stock::weapon_source(npc,*weapon,*source)','managed_npc_fire_stock::source_incarnation','item->m_pInventory!=&npc.inventory()',
             'managed_npc_fire_stock::ordinary_mode(weapon,*cls)',
             'managed_projectile_ready(guest,pose,solved.step)','form->Owner()!=static_cast<const IGameObject*>(&guest)',
             'npc.g_fireParams(&weapon,origin,direction)','live->incarnation==permit.incarnation','live->same_source(permit)','u32(Device.dwTimeGlobal-permit.issued)>250',
             'if(!npc.OXRMP_ManagedWeaponThreat())return true;','if(!owned_threat(npc))return false;', 'if(!permit.active())return true;'):
    assert fact in new, fact
assert 'FireTrace(' not in new and 'u_EventSend(' not in new and 'AddBullet(' not in new
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
for gun in ('PM','FORT','HPSA'):
    assert 'ADD(CWeapon'+gun+', CSE_ALifeItemWeaponMagazined, CLSID_OBJECT_W_'+gun in factory
pistol=game/'WeaponCustomPistol.cpp'
assert 'm_bFireSingleShot = true;' in pistol.read_text(encoding='utf-8-sig')
# Genuine point-only native mutant movement uses the original stock action,
# path, direction and sound control, without private enemy registration.
mutant=out[game/'ai/monsters/basemonster/base_monster_think.cpp']
assert mutant.count(b'oxrmp::managed_ai_attention_native::monster_threat(*this,oxrmp_threat)')==2
assert mutant.index(b'StateMan->update();')<mutant.index(b'set_retreat_from_point(oxrmp_threat.foot)')<mutant.index(b'TranslateActionToPathParams();')
assert b'set_target_point(ai().level_graph().vertex_position(oxrmp_threat.vertex),oxrmp_threat.vertex)' in mutant
assert b'dir().face_target(oxrmp_threat.foot)' in mutant and b'MonsterSound::eMonsterSoundPanic' in mutant
startup=out[game/'ai/monsters/basemonster/base_monster_startup.cpp']
assert startup.count(b'm_oxrmp_managed_threat_path=false;')==2
for fact in ('kind==MeleeSpecies::flesh&&!attack','monster_incarnation(monster,*species,*source)',
             'managed_relation::monster_matches(guest,*seed)','monster.EnemyMan.is_enemy(&guest)',
             'monster.control().path_builder().accessible(vertex)','graph.inside(vertex,guest.Position())'):
    assert fact in new, fact
assert 'HitEntity(' not in mutant.decode() and 'EnemyMan.add_enemy' not in new
# Actual stationary native boar attack and a unique real global playback marker.
assert b'm_oxrmp_melee.arm(oxrmp_threat.melee))set_action(ACT_ATTACK)' in mutant
assert b'm_oxrmp_melee.clear()' in mutant and b'!m_attack_on_move_params.enabled || m_oxrmp_melee.active()' in out[game/'ai/monsters/basemonster/base_monster.cpp']
boar=(game/'ai/monsters/boar/boar.cpp').read_text(encoding='utf-8-sig')
assert 'anim().LinkAction(ACT_ATTACK, eAnimAttack)' in boar and 'eAnimAttack, "stand_attack_"' in boar
anim=out[game/'ai/monsters/control_animation.cpp'];base=out[game/'ai/monsters/control_animation_base.cpp']
assert anim.index(b'LL_PlayCycle(bone_or_part, part.get_motion()')<anim.index(b'OXRMP_MeleePlayback(part.get_motion(),part.time_started')
assert anim.index(b'event.time_perc < cur_perc')<anim.index(b'event.handled = true;')<anim.index(b'OXRMP_MeleeMarker(part.get_motion(),part.time_started,event.time_perc')
assert b'&part==&m_data.global&&event.event_id==eAnimationHit&&m_oxrmp_melee_playback.marked' in anim
assert b'&part!=&m_data.global&&event.event_id==eAnimationHit' in anim and b'm_oxrmp_melee_playback.intent.clear();' in anim
assert base.index(b'm_oxrmp_selected_melee=m_object->OXRMP_MeleeIntent()')<base.index(b'ctrl_data->global.set_motion(cur_anim);')
assert b'params.motion==motion&&params.time==time_perc' in base and b'count!=1||!playback.consume(match)' in base
assert b'playback.intent.same(m_object->OXRMP_MeleeIntent())' in base and b'playback.started!=started' in base
for fact in ('distance>EPS_L&&(distance<range||(focus&&previous.active()&&distance<=maximum))','registry.managed_melee_role(guest,pose,solved.step,role)',
             'current.melee.same(intent.key)','monster_incarnation(monster,key.species)!=key.incarnation','delta.magnitude()>params.dist',
             '!is_angle_between(h,hy,ty)||!is_angle_between(p,hp,tp)','rig->LL_GetBoneRoot()',
             'monster.XFORM().transform_dir(direction,params.impulse_dir)','registry.record_managed_melee(guest,pose,solved.step,++melee_serial'):
    assert fact in new, fact
assert '->Hit(' not in new and '->Die(' not in new and 'Actor()->' not in new
native=(root/'adapters/openxray16/managed_projectile_registry.inc').read_text(encoding='utf-8-sig')
assert 'r->managed->wound_known||!r->managed->melee.ready()' in native and 'r->participant->prepare_melee_damage()' in native
assert 'key.role!=r->managed->exact.managed->role' in native and 'mutant->OXRMP_MeleeIntent().same(intent)' in native
assert 'managed_melee_species_native::source_incarnation(*mutant,key.species,*source,key.epoch,native::campaign_level())!=key.incarnation' in native and 'bone!=rig->LL_GetBoneRoot()' in native and 'r->managed->melee.push(hit,step)' in native
# Additional exact stock stationary attack classes and source-owned behavior.
closed=(root/'adapters/openxray16/managed_melee_species_native.hpp').read_text(encoding='utf-8-sig')
assert 'typeid(monster)==typeid(CAI_Boar)&&host_contact_class(OXRMPHostContactKind::boar).matches(cls)' in closed
assert 'typeid(monster)==typeid(CAI_Dog)&&host_contact_class(OXRMPHostContactKind::blind_dog).matches(cls)' in closed
assert 'typeid(monster)==typeid(CZombie)&&host_contact_class(OXRMPHostContactKind::zombie).matches(cls)' in closed
assert 'dog.is_under_control()||dog.get_custom_anim_state()||!dog.Home' in closed
assert 'zombie.is_under_control()||zombie.time_dead_start!=0' in closed and 'monster.com_man().ta_is_active()' in closed
assert 'dog.Home->at_mid_home(actual_target)' in closed and 'fis_zero(threshold)||squad->squad_alife_count()>2' in closed
assert 'managed_melee_species_native::engage(*mutant,key.species,target.Position())' in native
assert 'managed_melee_species_native::engage(monster,key.species,guest.Position())' in new
assert 'current.melee.same(intent.key)' in new and '*species!=intent.key.species' in new
for unit,fact in [('dog/dog.cpp','CAI_Dog'),('zombie/zombie.cpp','CZombie')]:
    stock=(game/'ai/monsters'/unit).read_text(encoding='utf-8-sig')
    assert 'anim().LinkAction(ACT_ATTACK, eAnimAttack)' in stock and 'eAnimAttack, "stand_attack_"' in stock
    assert 'void '+fact+'::HitEntity(' not in stock
assert 'ADD(CAI_Dog, CSE_ALifeMonsterBase, CLSID_AI_DOG_RED' in factory and 'ADD(CZombie, CSE_ALifeMonsterBase, CLSID_AI_ZOMBIE' in factory
stock_dog=(game/'ai/monsters/dog/dog_state_manager.cpp').read_text(encoding='utf-8-sig')
assert 'object->Home->at_mid_home(enemy_pos)' in stock_dog and 'state_id == eStatePanic && squad->squad_alife_count() > 2' in stock_dog
stock_zombie=(game/'ai/monsters/zombie/zombie_state_manager.cpp').read_text(encoding='utf-8-sig')
assert 'object->com_man().ta_is_active()' in stock_zombie and 'if (enemy)\n        {\n            state_id = eStateAttack;' in stock_zombie
stock_danger=(game/'ai/ai_monsters_misc.cpp').read_text(encoding='utf-8-sig')
assert 'if (fis_zero(fMinProbability0))\n        return (0);' in stock_danger
assert b'set_action(zombie?ACT_WALK_FWD:ACT_RUN)' in mutant and b'path().set_target_point(oxrmp_threat.foot,oxrmp_threat.vertex)' in mutant
assert b'path().set_rebuild_time(100+u32((zombie?50.f:dog?25.f:20.f)*oxrmp_threat.distance))' in mutant
assert b'path().set_distance_to_end(zombie?2.5f:1.f)' in mutant
assert 'm_distance_to_path_end = 1.f;' in (game/'ai/monsters/control_path_builder_base_set.cpp').read_text(encoding='utf-8-sig')
assert 'set_rebuild_time(100 + u32(50.f * dist))' in (game/'ai/monsters/zombie/zombie_state_attack_run_inline.h').read_text(encoding='utf-8-sig')
assert 'set_distance_to_end(2.5f)' in (game/'ai/monsters/zombie/zombie_state_attack_run_inline.h').read_text(encoding='utf-8-sig')
assert 'return 100 + u32(25 * dist);' in (game/'ai/monsters/dog/dog.cpp').read_text(encoding='utf-8-sig')
assert 'return (100 + u32(20.f * dist));' in (game/'ai/monsters/basemonster/base_monster.cpp').read_text(encoding='utf-8-sig')
# Exact next original classes admit only the common stationary attack when
# the *actual* zero danger threshold makes stock eWeak independent of EF.
for directory,cls,factory_id,kind in (
        ('snork','CSnork','CLSID_AI_SNORK','snork'),
        ('pseudodog','CAI_PseudoDog','CLSID_AI_DOG_BLACK','pseudodog'),
        ('fracture','CFracture','CLSID_AI_FRACTURE','fracture')):
    assert 'typeid(monster)==typeid('+cls+')&&host_contact_class(OXRMPHostContactKind::'+kind+').matches(cls)' in closed
    assert 'Species::'+kind in closed
    assert 'ADD('+cls+', CSE_ALifeMonsterBase, '+factory_id in factory
    stock=(game/'ai/monsters'/directory/(directory+'.cpp')).read_text(encoding='utf-8-sig')
    state=(game/'ai/monsters'/directory/(directory+'_state_manager.cpp')).read_text(encoding='utf-8-sig')
    assert 'anim().LinkAction(ACT_ATTACK, eAnimAttack)' in stock and 'eAnimAttack, "stand_attack_"' in stock
    assert 'void '+cls+'::HitEntity(' not in stock and '::get_attack_rebuild_time(' not in stock
    assert 'case eStrong: state_id = eStatePanic;' in state and 'case eWeak: state_id = eStateAttack;' in state
assert 'static_cast<CSnork&>(monster).start_threaten' in closed
assert 'monster.m_controlled&&monster.m_controlled->is_under_control()' in closed
assert 'monster.com_man().is_jumping()||monster.can_attack_on_move()||!monster.Home' in closed
assert 'threshold<=1.f&&fis_zero(threshold)' in closed and '!monster.Morale.is_despondent()' in closed
assert 'monster.at_home()&&monster.Home->at_home()&&monster.Home->at_home(actual_target)' in closed
assert 'CLSID_AI_DOG_PSY' not in closed and 'eControlTripleAnimation' in (game/'ai/monsters/basemonster/base_monster.cpp').read_text(encoding='utf-8-sig')
assert '(kind!=MeleeSpecies::blind_dog&&kind!=MeleeSpecies::zombie&&monster.ai_location().level_vertex_id()==vertex)' in new
assert 'if (fis_zero(fMinProbability0))\n        return (0);' in stock_danger
guard=(game/'ai/monsters/monster_enemy_manager.cpp').read_text(encoding='utf-8-sig')
assert 'case 0: danger_type = eWeak;' in guard



# Common private sight now consumes the original engine's actual weather-
# adjusted native visual parameters and the same angular falloff, with no
# synthetic memory or vision-script evaluation on the private actor.
stock_view=new.split('std::optional<policy::View> stock_view(')[1].split('std::optional<policy::Vec> direct_guest_view(')[0]
for fact in ('npc.memory().visual().enabled()','npc.update_range_fov(range,fov,initial_range,initial_fov)',
             'params.m_min_view_distance','params.m_max_view_distance'):
    assert fact in stock_view, fact
assert 'direct_guest_view(npc,guest,facts,hostile?24.:8.,purpose)' in new
assert 'direct_guest_view(monster,guest,facts,8.)' in new and 'direct_guest_view(monster,guest,facts,24.)' in new
stock_custom=(game/'CustomMonster.cpp').read_text(encoding='utf-8-sig')
weather=stock_custom.split('void CCustomMonster::update_range_fov(')[1].split('void CCustomMonster::eye_pp_s1()')[0]
assert 'GamePersistent().Environment().CurrentEnv.fog_density' in weather and 'GamePersistent().Environment().CurrentEnv.far_plane' in weather
stock_vision=(game/'visual_memory_manager.cpp').read_text(encoding='utf-8-sig')
assert 'float distance = (1.f - alpha / fov) * (max_view_distance - min_view_distance) + min_view_distance;' in stock_vision
policy=(root/'core/include/oxrmp/managed_ai_attention.hpp').read_text(encoding='utf-8-sig')
assert 'allowed=(1.-angle/half_fov)*(v.range-*v.edge_range)+*v.edge_range;' in policy
assert 'allowed=(std::min)(allowed,(std::min)(v.cap,24.));' in policy
identity=new.split('std::uint64_t canonical_incarnation(')[1].split('CStalkerActionNoALife* idle_action(')[0]
for fact in ('source.owns(obj,stalker)','source.birth(obj,stalker)','scan.agents.same_birth(obj.ID(),witness)','scan.local_scan_complete'):
    assert fact in identity, fact
assert 'if((sensory_hints.empty()&&!observed_epoch)||!source.owns(obj,stalker))return 0;' in identity
assert 'return canonical_incarnation(obj,stalker,source,observed_epoch);' in identity
visible=new.split('std::optional<policy::Vec> direct_guest_view(')[1].split('std::uint64_t canonical_incarnation(')[0]
for fact in ('form->Owner()!=static_cast<const IGameObject*>(&guest)','rig->LL_GetBoneVisible(u16(hit.element))','form->_RayQuery','ObjectSpace.RayPick'):
    assert fact in visible, fact
# For all other actual direct stock native idle monsters, reuse their
# original stationary look controller AFTER the ordinary FSM decides.
notice=new.split('bool monster_notice(')[1].split('bool stock_melee_marker(')[0]
for fact in ('monster.anim().m_tAction!=ACT_STAND_IDLE','monster.anim().has_override_animation()',
             'monster.control().is_captured_pure()','monster.com_man().ta_is_active()','monster.com_man().is_jumping()',
             'monster.m_controlled&&monster.m_controlled->is_under_control()','eStateRest_Idle||state==eStateRest_LookOpenPlace',
             'notice_incarnation(monster,*source,epoch)','row->m_bALifeControl','row->m_bOnline',
             'monster.EnemyMan.is_enemy(&guest)','managed_relation::monster_matches(guest,*seed)','exact_frame_body(guest,entity,pose,solved,frame)',
             'direct_guest_view(monster,guest,facts,24.)','idle_look()'):
    assert fact in notice, fact
notice_source=new.split('std::uint64_t notice_incarnation(')[1].split('thread_local std::uint64_t melee_serial')[0]
assert 'current_incarnation(monster,false,source,epoch)' in notice_source and 'managed_melee_species_native::ready(monster)' in notice_source
assert 'managed_melee_species_native::source_incarnation(monster,*kind,source,epoch,native::campaign_level())' in notice_source
assert 'source.owns(monster,false)' in closed and 'scan.agents.same_birth(monster.ID(),birth)' in closed
for forbidden in ('ACT_ATTACK','set_target_point','record_managed_melee','set_action(','EnemyMan.add_enemy','EnemyMemory.add_enemy','script_enemy('):
    assert forbidden not in notice, forbidden
turn=b'if(oxrmp::managed_ai_attention_native::monster_notice(*this,oxrmp_guest_point))dir().face_target(oxrmp_guest_point);'
assert mutant.count(turn)==1 and mutant.index(b'StateMan->update();')<mutant.index(turn)<mutant.index(b'TranslateActionToPathParams();')
assert mutant.index(b'else if(m_oxrmp_managed_threat_path)')<mutant.index(turn)
stock_look=(game/'ai/monsters/states/state_look_point_inline.h').read_text(encoding='utf-8-sig')
stock_turn=(game/'ai/monsters/control_direction_base.cpp').read_text(encoding='utf-8-sig')
assert 'dir().face_target(data.point, data.face_delay)' in stock_look
assert 'void CControlDirectionBase::face_target(const Fvector& position' in stock_turn and 'm_heading.target = yaw;' in stock_turn

species=(root/'adapters/openxray16/managed_relation_native.hpp').read_text(encoding='utf-8-sig')
assert 'NO_MONSTER_COMMUNITY_INDEX' in species and 'MONSTER_COMMUNITY::OXRMP_IndexCount()' in species
assert 'a.id_Team=seed->team;a.id_Squad=seed->squad;a.id_Group=seed->group;' in species
assert 'a.monster_community->set(seed->species)' in species
assert 'managed_relation::prepare_monster(*actor_,*e)' in (root/'adapters/openxray16/native_host_participant.inc').read_text(encoding='utf-8-sig')
assert 'm_current_index = NO_MONSTER_COMMUNITY_INDEX' in (game/'monster_community.cpp').read_text(encoding='utf-8-sig')
assert 'monster_community->set(pSettings->r_string(section, "species"))' in (game/'entity_alive.cpp').read_text(encoding='utf-8-sig')
for name in ['patch_managed_ai_attention.py','patch_openxray.py']:ast.parse((root/'tools'/name).read_text(encoding='utf-8-sig'))
print('PINNED_MANAGED_AI_NATIVE_WEAPON_SOURCE_OK (actual stock weather-range sight, canonical native birth, idle creature look, stock goal and exact marked single-shot guard, no retained target)')

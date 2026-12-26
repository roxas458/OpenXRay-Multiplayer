"""Read-only proof of exact additional stock species and native melee focus hysteresis."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(r/'tools'))
import patch_managed_ai_attention as patch
engine=Path(sys.argv[1]).resolve();game=engine/'src/xrGame';stock=game/'ai/monsters'
out=patch.edits(engine,{})
closed=(r/'adapters/openxray16/managed_melee_species_native.hpp').read_text()
native=(r/'adapters/openxray16/managed_ai_attention_native.hpp').read_text()
policy=(r/'core/include/oxrmp/managed_melee.hpp').read_text()
checker=out[stock/'melee_checker.h'];thought=out[stock/'basemonster/base_monster_think.cpp'];header=out[stock/'basemonster/base_monster.h'];startup=out[stock/'basemonster/base_monster_startup.cpp']
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
for folder,cls,clsid,species in (('tushkano','CTushkano','CLSID_AI_TUSHKANO','tushkano'),('flesh','CAI_Flesh','CLSID_AI_FLESH','flesh')):
    cpp=(stock/folder/(folder+'.cpp')).read_text(encoding='utf-8-sig')
    state=(stock/folder/(folder+'_state_manager.cpp')).read_text(encoding='utf-8-sig')
    h=(stock/folder/(folder+'.h')).read_text(encoding='utf-8-sig')
    assert 'ADD('+cls+', CSE_ALifeMonsterBase, '+clsid in factory
    assert 'typeid(monster)==typeid('+cls+')&&host_contact_class(OXRMPHostContactKind::'+species+').matches(cls)' in closed and 'Species::'+species in closed
    assert 'case MeleeSpecies::'+species in policy
    assert 'LinkAction(ACT_ATTACK, eAnimAttack)' in cpp and 'AddAnim(eAnimAttack, "stand_attack_"' in cpp
    assert 'CStateMonsterAttack<'+cls+'>' in state and 'HitEntity(' not in h and '::HitEntity(' not in cpp
    assert '::get_attack_rebuild_time(' not in cpp and 'get_attack_rebuild_time(' not in h
    assert 'CControlledEntity<'+cls+'>' in h
assert 'case eStrong: state_id = eStatePanic;' in (stock/'tushkano/tushkano_state_manager.cpp').read_text()
assert 'case eWeak: state_id = eStateAttack;' in (stock/'tushkano/tushkano_state_manager.cpp').read_text()
assert 'get_danger_type() == eStrong && !object->HitMemory.is_hit() ? eStatePanic' in (stock/'flesh/flesh_state_manager.cpp').read_text()
assert 'threshold<=1.f&&fis_zero(threshold)' in closed and '!monster.Morale.is_despondent()' in closed
assert 'monster.com_man().is_jumping()||monster.can_attack_on_move()||!monster.Home' in closed
assert 'monster.m_controlled&&monster.m_controlled->is_under_control()' in closed
assert 'kind==MeleeSpecies::flesh&&!attack' in native and 'if(!attack&&!retreat)return;' in native
# Both novel exact species flow through the common native source/role/marker
# proof, never a fake enemy pointer or a guessed danger score.
for fact in ('monster_incarnation(monster,*species,*source)','monster_incarnation(monster,*species,*source)!=incarnation','managed_relation::monster_matches(guest,*seed)',
             'monster.EnemyMan.is_enemy(&guest)','managed_melee_species_native::engage(monster,kind,guest.Position())',
             'graph.inside(vertex,guest.Position())','native_guest_host_runtime::managed_melee_role(guest,pose,solved.step,role)',
             'current.melee.same(intent.key)','delta.magnitude()>params.dist','!is_angle_between(h,hy,ty)||!is_angle_between(p,hp,tp)'):
    assert fact in native,fact
assert 'OXRMP_ManagedInitialMin() const noexcept {return m_min_attack_distance;}' in checker.decode()
assert 'OXRMP_ManagedInitialMax() const noexcept {return m_max_attack_distance;}' in checker.decode()
assert b'OXRMP_ManagedAttackFocus(u64 epoch,u64 birth)' in header
assert b'm_oxrmp_managed_threat_path&&!m_oxrmp_managed_retreat&&epoch&&birth' in header
assert b'm_oxrmp_managed_threat_epoch==epoch&&m_oxrmp_managed_threat_birth==birth' in header
assert startup.count(b'm_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;')==2
assert thought.count(b'if(!oxrmp_threat.retreat)MeleeChecker.init_attack();')==1
assert thought.index(b'const bool same_focus=')<thought.index(b'if(!same_focus)')<thought.index(b'if(!oxrmp_threat.retreat)MeleeChecker.init_attack();')<thought.index(b'm_oxrmp_managed_threat_path=true;')
assert thought.count(b'm_oxrmp_managed_threat_epoch=0;m_oxrmp_managed_threat_birth=0;m_oxrmp_melee.clear();')==2
assert 'focus?monster.MeleeChecker.get_min_distance():monster.MeleeChecker.OXRMP_ManagedInitialMin()' in native
assert 'focus?monster.MeleeChecker.get_max_distance():monster.MeleeChecker.OXRMP_ManagedInitialMax()' in native
assert 'continuing=focus&&previous.active()&&previous.key.same(key)' in native
assert 'key.active()&&strike_reach(distance,range,maximum,continuing)' in native
assert '(continuing?distance<=maximum:distance<minimum)' in policy
actual=(stock/'melee_checker.cpp').read_text();inline=(stock/'melee_checker_inline.h').read_text();attack=(stock/'states/monster_state_attack_inline.h').read_text()
assert 'this->object->MeleeChecker.init_attack();' in attack
assert 'm_current_min_distance = m_min_attack_distance;' in inline
assert 'm_max_attack_distance - (m_min_attack_distance - m_current_min_distance)' in inline
assert 'return distance_to_enemy(enemy) < get_min_distance();' in actual
assert 'return distance_to_enemy(enemy) > get_max_distance();' in actual
assert 'stock_melee_marker(*m_object,playback.intent,m_attack_anims[match])' in out[stock/'control_animation_base.cpp'].decode()
print('MANAGED_NATIVE_MELEE_FOCUS_SOURCE_OK true Tushkano/flesh stock stationary variants, exact target focus initialization and native start/continue hysteresis')

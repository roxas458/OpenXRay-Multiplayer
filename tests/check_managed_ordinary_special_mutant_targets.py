#!/usr/bin/env python3
"""Read-only proof of original Snork/Pseudodog ordinary native target classes."""
from pathlib import Path
import re,sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
g=engine/'src/xrGame'
native=(r/'adapters/openxray16/managed_mutant_species_native.hpp').read_text()
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
for path,cls,code,manager,kind in (
    ('snork','CSnork','SNORK','CStateManagerSnork','snork'),
    ('pseudodog','CAI_PseudoDog','DOG_BLACK','CStateManagerPseudodog','pseudodog'),
):
    directory=g/'ai/monsters'/path
    h=(directory/(path+'.h')).read_text()
    cpp=(directory/(path+'.cpp')).read_text()
    state=(directory/(path+'_state_manager.h')).read_text()
    states=(directory/(path+'_state_manager.cpp')).read_text()
    assert f'class {cls} : public CBaseMonster' in h
    assert f'ADD({cls}, CSE_ALifeMonsterBase, CLSID_AI_{code},' in factory
    for meth in ('Hit','HitSignal','PHHit','CalcCondition','feel_sound_new','in_solid_state','Die','KillEntity','on_die'):
        assert not re.search(r'\b'+meth+r'\s*\(',h),(cls,meth)
        assert not re.search(r'\b'+cls+r'::'+meth+r'\s*\(',cpp),(cls,meth)
    assert 'public CMonsterStateManager<'+cls+'>' in state
    assert 'critical_finalize(' not in state and 'on_die(' not in state
    assert f'xr_new<CStateMonsterAttack<{cls}>>' in states
    for motion in ('eAnimStandIdle','eAnimStandTurnLeft','eAnimStandTurnRight','eAnimWalkFwd',
                   'eAnimRun','eAnimWalkDamaged','eAnimRunDamaged','eAnimAttack'):
        assert 'AddAnim('+motion+',' in cpp,(cls,motion)
    assert f'typeid(body)==typeid({cls})&&body.GetClassId()==CLSID_AI_{code}' in native
    assert 'typeid(*body.StateMan)==typeid('+manager+')' in native
    terminal=native.split('bool terminal(',1)[1].split('bool ordinary_controls(',1)[0]
    assert 'Species::'+kind in terminal
snork=(g/'ai/monsters/snork/snork.cpp').read_text()
pseudo=(g/'ai/monsters/pseudodog/pseudodog.cpp').read_text()
assert 'start_threaten = false;' in snork and 'eControlThreaten' in snork
assert 'ASP_PSI_ATTACK' in pseudo and 'seq_run(anim().get_motion_id(eAnimAttackPsi))' in pseudo
for path in ('control_sequencer.cpp','control_threaten.cpp','control_run_attack.cpp','control_melee_jump.cpp','control_rotation_jump.cpp'):
    assert 'capture_pure(this)' in (g/'ai/monsters'/path).read_text()
guard=native.split('bool ordinary_special_state(',1)[1].split('bool ordinary_controls(',1)[0]
for token in ('body.StateMan','body.StateMan->get_state_type()','eStateRest_Idle','eStateAttack_Melee',
              'eStateAttack_Run','eStatePanic_Run','body.anim().GetCurAnim()','eAnimStandIdle','eAnimAttack',
              'eAnimWalkFwd','eAnimRun','default:return false'):
    assert token in guard,token
for token in ('eAnimAttackPsi','eAnimThreaten','eStateAttack_Psy','eStateThreaten'):
    assert token not in guard,token
controls=native.split('bool ordinary_controls(',1)[1].split('bool ready(',1)[0]
for token in ('GetScriptControl()','is_captured_pure()','ta_is_active()','is_jumping()',
              'species==Species::snork||species==Species::pseudodog',
              'body.anim().has_override_animation()','body.animation_movement_controlled()',
              'body.m_controlled&&body.m_controlled->is_under_control()','ordinary_special_state(body,species)'):
    assert token in controls,token
assert 'static_cast<CSnork&>(body).start_threaten' in guard
assert 'CLSID_AI_DOG_PSY' not in native and 'SM_DOG_P' not in native
assert 'pair(body,xray::make_clsid("SM_SNORK"),"CSnork","snork_s")' in native
assert 'pair(body,xray::make_clsid("SM_P_DOG"),"CAI_PseudoDog","pseudodog_s")' in native
assert 'if(direct(body)!=species||species==Species::none)return false;' in native
receiver=(r/'adapters/openxray16/managed_projectile_native.hpp').read_text()
assert 'typeid(*entity)!=typeid(CSE_ALifeMonsterBase)' in receiver and 'owner->owns(*body,false)' in receiver
assert 'OXRMP_NoCombatCallbacks()' in receiver and 'on_death(local->entity,nullptr)' in receiver
print('MANAGED_ORDINARY_SPECIAL_MUTANT_TARGETS_SOURCE_OK original Snork/Pseudodog direct factory, exact quiescent ordinary state/motion and existing physical condition/death receiver')

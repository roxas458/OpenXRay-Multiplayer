#!/usr/bin/env python3
"""Read-only proof of two more exact original stock mutant condition/death classes."""
from pathlib import Path
import re,sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
game=engine/'src/xrGame'
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
native=(root/'adapters/openxray16/managed_mutant_species_native.hpp').read_text()
for path,cls,code,kind,states in (
    ('fracture','CFracture','FRACTURE','fracture',
     {'Rest','Attack','Eat','HearDangerousSound','Panic','Hitted'}),
    ('tushkano','CTushkano','TUSHKANO','tushkano',
     {'Rest','Attack','Eat','HearDangerousSound','Panic','Hitted','Controlled','HearHelpSound'}),
):
    directory=game/f'ai/monsters/{path}'
    header=(directory/f'{path}.h').read_text()
    source=(directory/f'{path}.cpp').read_text()
    manager=(directory/f'{path}_state_manager.h').read_text()
    manager_source=(directory/f'{path}_state_manager.cpp').read_text()
    assert f'class {cls} : public CBaseMonster' in header
    assert f'ADD({cls}, CSE_ALifeMonsterBase, CLSID_AI_{code},' in factory
    # Inherited exact common skin/condition, physical and terminal code is
    # required; never bypass a species-specific native combat callback.
    for method in ('Hit','HitSignal','PHHit','CalcCondition','feel_sound_new',
                   'in_solid_state','Die','KillEntity','on_die','net_Destroy','HitEntity'):
        assert not re.search(r'\b'+method+r'\s*\(',header),(cls,method)
        assert not re.search(r'\b'+cls+r'::'+method+r'\s*\(',source),(cls,method)
    assert f'public CMonsterStateManager<{cls}>' in manager
    assert 'critical_finalize(' not in manager and 'on_die(' not in manager
    assert set(re.findall(r'xr_new<CStateMonster([A-Za-z]+)<'+cls+r'>>',manager_source))==states
    assert f'typeid(body)==typeid({cls})&&body.GetClassId()==CLSID_AI_{code}' in native
    terminal=native.split('bool terminal(',1)[1].split('bool ordinary_controls(',1)[0]
    assert f'Species::{kind}' in terminal
assert 'CControlledEntity<CTushkano>' in (game/'ai/monsters/tushkano/tushkano.h').read_text()
assert 'm_man->capture_pure(this)' in (game/'ai/monsters/control_sequencer.cpp').read_text()
controls=native.split('bool ordinary_controls(',1)[1].split('bool ready(',1)[0]
for token in ('GetScriptControl()','is_captured_pure()','ta_is_active()','is_jumping()',
              'species==Species::fracture||species==Species::tushkano',
              'body.anim().has_override_animation()','body.animation_movement_controlled()',
              'body.m_controlled&&body.m_controlled->is_under_control()',
              'static_cast<CTushkano&>(body).is_under_control()'):
    assert token in controls,token
assert 'return Species::none' in native
assert 'pair(body,xray::make_clsid("SM_IZLOM"),"CFracture","fracture_s")' in native
assert 'pair(body,xray::make_clsid("SM_TUSHK"),"CTushkano","tushkano_s")' in native
assert 'if(direct(body)!=species||species==Species::none)return false;' in native
receiver=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
for token in ('typeid(*entity)!=typeid(CSE_ALifeMonsterBase)','owner->owns(*body,false)',
              'body->story_id()!=INVALID_STORY_ID','entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID',
              'OXRMP_NoCombatCallbacks()','mutant_species::terminal(*now.body)','on_death(local->entity,nullptr)'):
    assert token in receiver,token
flight=(root/'adapters/openxray16/managed_guest_flight_target.inc').read_text()
assert 'death_preflight(*now)' in flight and 'OXRMP_CommitGuestCondition' in flight
assert 'complete_native_death(i,*death)' in flight
print('MANAGED_ORDINARY_MUTANT_EXTENSION_SOURCE_OK exact Fracture/Tushkano original native condition and terminal lifecycle; no alias death, special controls or raw killer')

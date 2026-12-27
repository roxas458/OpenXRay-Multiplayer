"""Read-only proof of the additional exact ordinary native condition classes."""
from pathlib import Path
import re,sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_mutant_condition as mutant
import patch_managed_projectile as projectile
import patch_managed_ai_attention as attention
game=engine/'src/xrGame'
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
# These exact original factory classes do not override the stock incoming
# condition, FX or physical hit pathway. Derived/custom species remain closed.
for path,cls,code in (('boar','CAI_Boar','BOAR'),('flesh','CAI_Flesh','FLESH'),('dog','CAI_Dog','DOG_RED')):
    h=(game/f'ai/monsters/{path}/{path}.h').read_text()
    cpp=(game/f'ai/monsters/{path}/{path}.cpp').read_text()
    assert f'class {cls} : public CBaseMonster' in h
    assert f'ADD({cls}, CSE_ALifeMonsterBase, CLSID_AI_{code},' in factory
    for meth in ('Hit','HitSignal','PHHit','CalcCondition','feel_sound_new','in_solid_state','Die','KillEntity','on_die'):
        assert not re.search(r'\b'+meth+r'\s*\(',h), (cls,meth)
        assert not re.search(r'\b'+cls+r'::'+meth+r'\s*\(',cpp), (cls,meth)
    manager=(game/f'ai/monsters/{path}/{path}_state_manager.h').read_text()
    assert f'public CMonsterStateManager<{cls}>' in manager
    assert 'critical_finalize(' not in manager and 'on_die(' not in manager
    assert f'public CControlledEntity<{cls}>' in h

helper=(root/'adapters/openxray16/managed_mutant_species_native.hpp').read_text()
for cls,code in (('CAI_Boar','BOAR'),('CAI_Flesh','FLESH'),('CAI_Dog','DOG_RED')):
    assert f'typeid(body)==typeid({cls})&&body.GetClassId()==CLSID_AI_{code}' in helper
assert 'return Species::none' in helper
for token in ('GetScriptControl()','is_under_control()','is_captured_pure()','ta_is_active()','is_jumping()','get_custom_anim_state()'):
    assert token in helper,token
terminal=helper.split('bool terminal(',1)[1].split('bool ordinary_controls(',1)[0]
assert 'exact(body)' in terminal and 'Species::boar' in terminal and 'Species::flesh' in terminal and 'Species::dog' in terminal
controls=helper.split('bool ordinary_controls(',1)[1].split('bool ready(',1)[0]
for token in ('GetScriptControl()','is_under_control()','is_captured_pure()','ta_is_active()','is_jumping()','get_custom_anim_state()'):
    assert token in controls
prior=attention.edits(engine,{})
mb=mutant.edits(engine,prior)[game/'ai/monsters/basemonster/base_monster.cpp'].decode()
plan=mb.split('bool CBaseMonster::OXRMP_PlanGuestCondition',1)[1].split('CBaseMonster::OXRMP_CommitGuestCondition',1)[0]
assert 'mutant_species::ready(*this)' in plan and 'mutant_species::terminal(*this)&&OXRMP_ManagedFatalReady()' in plan
for token in ('OXRMP_NoCombatCallbacks()','m_critical_wound_threshold>=0.f','has_protections_sect','if (hit.add_wound) return false','OXRMP_ManagedHitFXReady()','OXRMP_PreviewMutantNoWound'):
    assert token in plan
fatal=mb.split('bool CBaseMonster::OXRMP_ManagedFatalReady()',1)[1].split('void CBaseMonster::Hit(SHit* pHDS)',1)[0]
assert 'mutant_species::terminal(*this)' in fatal and 'mutant_species::ready(*this)' in fatal and 'mutant_species::ordinary_controls(*this)' in fatal
assert 'OXRMP_StockDeathBefore();' in fatal and 'OXRMP_StockDeathAfter(false);' in fatal
pb=projectile.edits(engine,prior)[game/'Level_Bullet_Manager.cpp'].decode()
for a,b in (('CBulletManager::OXRMP_ManagedDischarge(','CBulletManager::OXRMP_ManagedFlightAttributionCurrent('),
            ('CBulletManager::OXRMP_StockTerminalMutantImpact(','CBulletManager::OXRMP_ProtectedDynamicContact(')):
    lane=pb.split(a,1)[1].split(b,1)[0]
    admission='mutant_species::ready(*body)' if 'ManagedDischarge' in a else 'mutant_species::contact_ready(*body)'
    assert 'dynamic_cast<CBaseMonster*>' in lane and admission in lane
    assert lane.index(admission)<lane.index('test_callback(')<lane.index('ObjectHit(')
    assert 'GE_HIT(' not in lane
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
receiver=native.split('class TargetReceiver final',1)[1].split('struct DeathPlan',1)[0]
assert 'Current {CBaseMonster* body' in receiver and 'mutant_species::exact(*body)' in receiver
assert 'typeid(*entity)!=typeid(CSE_ALifeMonsterBase)' in receiver and 'entity->m_tClassID!=body->GetClassId()' in receiver
assert 'phase!=Phase::living&&!mutant_species::terminal(*body)' in receiver
for token in ('owner->owns(*body,false)','entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID','row->second.id!=t.incarnation','OXRMP_NoCombatCallbacks()'):
    assert token in receiver
assert 'if(!now.body||!now.entity||!mutant_species::terminal(*now.body)' in native
world=native.split('static bool death_world(',1)[1].split('static std::optional<DeathPlan> death_preflight',1)[0]
preflight=native.split('static std::optional<DeathPlan> death_preflight',1)[1].split('static bool death_observed',1)[0]
for lane in (world,preflight):
    assert 'now.entity->m_tClassID!=now.body->GetClassId()' in lane and 'CLSID_AI_BOAR' not in lane
    assert 'typeid(*now.entity)!=typeid(CSE_ALifeMonsterBase)' in lane and 'mutant_species::terminal(*now.body)' in lane
flight=(root/'adapters/openxray16/managed_guest_flight_target.inc').read_text()
assert 'OXRMP_CommitGuestCondition' in flight and 'complete_native_death(i,*death)' in flight and 'death_preflight(*now)' in flight
assert 'expected.terminal()&&!death' in flight
print('MANAGED_MUTANT_SPECIES_SOURCE_OK exact original boar/flesh/ordinary dog, closed actual stock condition and shared exact terminal lifecycle for immediate/paid flight')

"""Source proof of shared stock corpse lifecycle; no private native killer."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_mutant_condition as mutant
import patch_managed_ai_attention as attention
game=engine/'src/xrGame'
prior=mutant.edits(engine,attention.edits(engine,{}))
base=(prior[game/'ai/monsters/basemonster/base_monster.cpp']).decode()
assert 'OXRMP_StockDeathBefore();' in base, 'stock death prefix/suffix must be shared, not copied'
assert 'OXRMP_StockDeathAfter(is_special_killer(who));' in base
entity=prior[game/'Entity.cpp'].decode()
assert 'void CEntity::OXRMP_StockDeathBody()' in entity
for token in ('set_death_time()', 'SetfHealth(-1.f)','m_registered_member = false','unregister_member(this)'):
    assert token in entity.split('void CEntity::OXRMP_StockDeathBody()',1)[1].split('//',1)[0], token
alive=prior[game/'entity_alive.cpp'].decode()
death=alive.split('void CEntityAlive::Die(IGameObject* who)',1)[1].split('void CEntityAlive::OXRMP_StockDeathPhysical()',1)[0]
assert 'GE_ASSIGN_KILLER' in death and 'callback(GameObject::eDeath)' in death and 'OXRMP_StockDeathPhysical();' in death
physical=alive.split('void CEntityAlive::OXRMP_StockDeathPhysical()',1)[1].split('float CEntityAlive::CalcCondition',1)[0]
assert 'STYPE_REACTTOSOUND' in physical and 'in_Die()' in physical
fatal=base.split('bool CBaseMonster::OXRMP_ManagedFatalReady()',1)[1].split('void CBaseMonster::Hit(SHit* pHDS)',1)[0]
for token in ('typeid(*this)!=typeid(CAI_Boar)','OXRMP_NoCombatCallbacks()','OXRMP_DeathBodyReady()','is_under_control()','OXRMP_ManagedFatalReady(this)','OXRMP_MemberState(this,true)','OXRMP_StockDeathBefore()','OXRMP_StockDeathBody()','OXRMP_StockDeathPhysical()','OXRMP_StockDeathVisibility()','OXRMP_StockDeathAfter(false)','OXRMP_DeathBodyObserved()','OXRMP_MemberState(this,false)','OXRMP_ManagedFatalObserved(this)'):
    assert token in fatal, token
for forbidden in ('KillEntity(', 'u_EventSend(', 'inherited::Die(', 'callback(', 'RELATION_REGISTRY(', 'GE_DIE'):
    assert forbidden not in fatal, forbidden
# Reconstruct the ordinary original death implementations exactly. This
# catches an accidentally removed statement or reordering of the SP path,
# rather than merely testing that one helper's name appeared.
def function_body(source, sig):
    return source.split(sig+'\n{\n',1)[1].split('\n}',1)[0].strip('\n')

for path, sig, calls in (
    ('Entity.cpp','void CEntity::Die(IGameObject* who)',
     (('OXRMP_StockDeathBody();','void CEntity::OXRMP_StockDeathBody()',None),)),
    ('entity_alive.cpp','void CEntityAlive::Die(IGameObject* who)',
     (('OXRMP_StockDeathPhysical();','void CEntityAlive::OXRMP_StockDeathPhysical()',None),)),
    ('CustomMonster.cpp','void CCustomMonster::Die(IGameObject* who)',
     (('OXRMP_StockDeathVisibility();','void CCustomMonster::OXRMP_StockDeathVisibility()',None),)),
    ('ai/monsters/basemonster/base_monster.cpp','void CBaseMonster::Die(IGameObject* who)',
     (('OXRMP_StockDeathBefore();','void CBaseMonster::OXRMP_StockDeathBefore()',None),
      ('OXRMP_StockDeathAfter(is_special_killer(who));','void CBaseMonster::OXRMP_StockDeathAfter(bool anomaly)',('if (anomaly)','if (is_special_killer(who))')))),
):
    stock=(game/path).read_text()
    composed=prior[game/path].decode().replace('\r\n','\n')
    body=function_body(composed,sig)
    for call,helper,replacement in calls:
        expansion=function_body(composed,helper)
        if replacement:expansion=expansion.replace(*replacement,1)
        body=body.replace('    '+call,expansion,1)
    assert ' '.join(body.split())==' '.join(function_body(stock,sig).split()), path

physics=prior[game/'CharacterPhysicsSupport.cpp'].decode()
for token in ('m_EntityAlife.animation_movement_controlled()','ID_Cycle_Safe("death_init")','in_Hit(h,false)','m_eState==esDead','m_pPhysicsShell->isFullActive()','!m_PhysicMovementControl->CharacterExist()'):
    assert token in physics,token
# Current target planner remains living-only until exact CSE/ALife and durable receipt are composed.
assert 'after_hp<=0.f' in prior[game/'EntityCondition.cpp'].decode()
print('Shared stock real corpse lifecycle is sealed behind native pre/post guards; terminal target still unadvertised')

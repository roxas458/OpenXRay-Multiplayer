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
for token in ('set_death_time()', 'OXRMP_StockTerminalHealth();','m_registered_member = false','unregister_member(this)'):
    assert token in entity.split('void CEntity::OXRMP_StockDeathBody()',1)[1].split('//',1)[0], token
alive=prior[game/'entity_alive.cpp'].decode()
death=alive.split('void CEntityAlive::Die(IGameObject* who)',1)[1].split('void CEntityAlive::OXRMP_StockDeathPhysical()',1)[0]
assert 'GE_ASSIGN_KILLER' in death and 'callback(GameObject::eDeath)' in death and 'OXRMP_StockDeathPhysical();' in death
physical=alive.split('void CEntityAlive::OXRMP_StockDeathPhysical()',1)[1].split('float CEntityAlive::CalcCondition',1)[0]
assert 'STYPE_REACTTOSOUND' in physical and 'in_Die()' in physical
fatal=base.split('bool CBaseMonster::OXRMP_ManagedFatalReady()',1)[1].split('void CBaseMonster::Hit(SHit* pHDS)',1)[0]
for token in ('mutant_species::terminal(*this)','mutant_species::ready(*this)','mutant_species::ordinary_controls(*this)','OXRMP_NoCombatCallbacks()','OXRMP_DeathBodyReady()','is_under_control()','OXRMP_ManagedFatalReady(this)','OXRMP_MemberState(this,true)','OXRMP_StockDeathBefore()','OXRMP_StockDeathBody()','OXRMP_StockDeathPhysical()','OXRMP_StockDeathVisibility()','OXRMP_StockDeathAfter(false)','OXRMP_DeathBodyObserved()','OXRMP_MemberState(this,false)','OXRMP_ManagedFatalObserved(this)'):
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
     (('OXRMP_StockDeathBody();','void CEntity::OXRMP_StockDeathBody()',None),('OXRMP_StockTerminalHealth();','void CEntity::OXRMP_StockTerminalHealth()',None))),
    ('Entity.cpp','void CEntity::KillEntity(u16 whoID, bool bypass_actor_check)',
     (('OXRMP_StockKillerAndTime(whoID);','void CEntity::OXRMP_StockKillerAndTime(u16 whoID)',None),)),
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
# Terminal preview uses stock last chance, not an HP-only fake death.
condition=prior[game/'EntityCondition.cpp'].decode()
for token in ('m_fKillHitTreshold','m_fLastChanceHealth','MIN_HEALTH','now.terminal()'):
    assert token in condition.split('OXRMP_PreviewMutantNoWound',1)[1],token
assert 'current.terminal()' in base and 'OXRMP_CommitGuestFatalLifecycle(hit)' in base
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
receiver=native.split('class TargetReceiver final',1)[1].split('std::optional<managed_projectile::GuestTargetProbe> probe_guest_target',1)[0]
for token in ('enum class Phase','Phase::local_dead','Phase::corpse','typeid(*now.entity)!=typeid(CSE_ALifeMonsterBase)','now.entity->m_tClassID!=now.body->GetClassId()','mutant_species::terminal(*now.body)','m_group_id','squad_members()','sim.graph().level()','level.object(','on_death(local->entity,nullptr)','NativeDeathWitness','OXRMP_ManagedFatalObserved()','m_game_death_time'):
    assert token in receiver,token
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
shared=receiver.split('static bool complete_native_death(',1)[1].split('static std::optional<managed_projectile::MutantCondition> prepare(',1)[0]
ordered(shared,'current(i,Phase::local_dead)','death_world(*local,death,false)','game->alife().on_death(local->entity,nullptr)','current(i,Phase::corpse)','death_observed(')
assert receiver.count('game->alife().on_death(local->entity,nullptr)')==1
ordered(receiver,'static managed_projectile::MutantCommit apply(','expected.terminal()','death_preflight(','enter_native_mutation(','OXRMP_CommitGuestCondition(','complete_native_death(i,*death)')

composite=(root/'adapters/openxray16/managed_guest_discharge_native.inc').read_text()
ordered(composite,'TargetReceiver::reserve(','TargetReceiver::apply(','settle(std::move(receipt))','TargetReceiver::current(','TargetReceiver::death_receipt(','managed_attribution_commit(')
for forbidden in ('KillEntity(', 'set_killer_id(', 'GE_ASSIGN_KILLER','GE_DIE','RELATION_REGISTRY('):
    assert forbidden not in receiver,forbidden
# The actual narrow stock server simulator death path does not dereference
# the killer. The ordinary network game_sv path DOES, and is forbidden here.
alife=(game/'alife_simulator_base2.cpp').read_text()
stock_cse=(engine/'src/xrServerEntities/xrServer_Objects_ALife_Monsters.cpp').read_text()
group=(game/'alife_online_offline_group.cpp').read_text()
stock_death=function_body(stock_cse,'void CSE_ALifeCreatureAbstract::on_death(CSE_Abstract* killer)')
assert 'm_game_death_time = ' in stock_death and 'fHealth = -1.f' in stock_death and 'killer' not in stock_death
stock_sim=function_body(alife,'void CALifeSimulatorBase::on_death(CSE_Abstract* killed, CSE_Abstract* killer)')
ordered(stock_sim,'creature->on_death(killer)','member->m_group_id == 0xffff','groups().object(member->m_group_id).notify_on_member_death(member)')
stock_group=function_body(group,'void CSE_ALifeOnlineOfflineGroup::unregister_member(ALife::_OBJECT_ID member_id)')
ordered(stock_group,'m_group_id = 0xffff','graph.update','scheduled().add','m_members.erase')
assert 'world->Processing()' in physics and 'psDeviceFlags.test(mtPhysics)' in physics
assert 'LL_GetBoneRoot()' in physics
assert 'OXRMP_SetManagedFatalPending(true)' in base and 'if(observed)OXRMP_SetManagedFatalPending(false)' in base
assert '!AlreadyDie() && !OXRMP_ManagedFatalPending()' in entity and '!AlreadyDie() && !OXRMP_ManagedFatalPending()' in alive
assert 'm_oxrmp_fatal_pending=false' in entity and 'roster.emplace_back(row.first,address(row.second))' in receiver
runtime=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
ordered(runtime,'managed_attribution_commit(','native_death&&after==-1.f&&native_death->matches(source,target)','managed_discharge_custody_current(source.transaction)','ledger().commit(')
print('Shared stock real corpse lifecycle, exact CSE/ALife membership and durable native death proof, no raw killer event')

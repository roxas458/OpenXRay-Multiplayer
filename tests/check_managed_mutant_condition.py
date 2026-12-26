"""Pinned native closed nonlethal mutant condition, no private shooter activation."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_mutant_condition as mutant
import patch_managed_ai_attention as attention
edits=mutant.edits(engine,attention.edits(engine,{}))
game=engine/'src/xrGame'
base=edits[game/'ai/monsters/basemonster/base_monster.cpp'].decode()
cond=edits[game/'EntityCondition.cpp'].decode()
stock=base.split('void CBaseMonster::Hit(SHit* pHDS)',1)[1].split('void CBaseMonster::OXRMP_StockSkin',1)[0]
assert stock.index('update_critical_wounded(')<stock.index('OXRMP_StockSkin(pHDS)')<stock.index('inherited::Hit(pHDS)')
skin=base.split('void CBaseMonster::OXRMP_StockSkin',1)[1].split('bool CBaseMonster::OXRMP_PlanGuestCondition',1)[0]
for token in ('hit_power *= d_hit_power','hit_power *= m_fHitFracMonster','pHDS->add_wound = false'):
    assert token in skin,token
plan=base.split('bool CBaseMonster::OXRMP_PlanGuestCondition',1)[1].split('oxrmp::managed_projectile::MutantCommit CBaseMonster::OXRMP_CommitGuestCondition',1)[0]
for token in ('mutant_species::ready(*this)','m_critical_wound_threshold>=0.f','story_id()!=INVALID_STORY_ID','OXRMP_NoCombatCallbacks()','OXRMP_StockSkin(&hit)','if (hit.add_wound) return false','CDamageManager::HitScale','OXRMP_PreviewMutantNoWound'):
    assert token in plan,token
preview=cond.split('bool CEntityCondition::OXRMP_PreviewMutantNoWound(',1)[1].split('bool CEntityCondition::OXRMP_CommitMutantNoWound',1)[0]
for token in ('typeid(*this)!=typeid(CEntityCondition)','m_pWho || m_iWhoID','!m_WoundVector.empty()','m_fDeltaHealth!=0.f','m_fDeltaPower!=0.f','m_booster_influences.empty()','ItemFromSlot(OUTFIT_SLOT)','GetHitImmunity(ALife::eHitTypeFireWound)','m_fKillHitTreshold','m_fLastChanceHealth','MIN_HEALTH'):
    assert token in preview,token
commit=cond.split('bool CEntityCondition::OXRMP_CommitMutantNoWound(',1)[1].split('CWound* CEntityCondition::ConditionHit(SHit* pHDS)',1)[0]
for token in ('OXRMP_PreviewMutantNoWound','ConditionHit(&hit)','OXRMP_CommitHealthPowerDeltas','OXRMP_ClampHealthPower','restore();return false','GetHealth()!=now.after_health'):
    assert token in commit,token
assert commit.index('ConditionHit(&hit)')<commit.index('OXRMP_CommitHealthPowerDeltas')<commit.index('GetHealth()!=now.after_health')
for forbidden in ('KillEntity(', 'u_EventSend(', 'lua_game_object(', 'RELATION_REGISTRY(', 'StartBloodDrops('):
    assert forbidden not in commit,forbidden
callbacks=edits[game/'GameObject.cpp'].decode().split('bool CGameObject::OXRMP_NoCombatCallbacks()',1)[1].split('void CGameObject::clear_callbacks()',1)[0]
assert 'm_callbacks->find(type)' in callbacks and 'eHit' in callbacks and 'eDeath' in callbacks and 'callback(' not in callbacks
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
impact=(root/'adapters/openxray16/managed_mutant_impact.hpp').read_text()
assert 'friend class ::CBulletManager;' in impact and 'friend class GuestDischargeReceiver;' in impact
receiver=native.split('class TargetReceiver final',1)[1].split('std::optional<managed_projectile::GuestTargetProbe> probe_guest_target',1)[0]
for token in ('friend class GuestDischargeReceiver;','i.attempted_','t.source','t.destroy_revision!=destroy_revision.load','owner->owns(*body,false)','entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID','row->second.id!=t.incarnation','OXRMP_PlanGuestCondition','OXRMP_CommitGuestCondition','now->entity->set_health(now->body->GetfHealth())','get_killer_id()!=UINT16_MAX','managed_attribution_begin','ledger().enter_native_mutation','managed_attribution_fault'):
    assert token in receiver,token
assert 'GE_HIT(' not in receiver and 'KillEntity(' not in receiver
assert '#include "managed_guest_discharge_native.inc"' in native
composite=(root/'adapters/openxray16/managed_guest_discharge_native.inc').read_text()
# The independent source-only flight has no target settlement. Audit the
# actual immediate stock target path specifically.
composite=composite[composite.index('static DischargeOutcome execute('):]
assert composite.index('TargetReceiver::reserve(')<composite.index('TargetReceiver::apply(')<composite.index('settle(std::move(receipt))')<composite.index('managed_attribution_commit(')
assert 'GE_HIT(' not in composite and 'KillEntity(' not in composite
print('Pinned native closed ordinary mutant condition: exact stock skin/bone/HP-power path, no wound or raw killer callback, exact composite stock receiver only')

"""Pinned private terminal stock projectile and exact native target response."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as projectile
import patch_managed_ai_attention as attention
import patch_managed_mutant_condition as mutant
prior=attention.edits(engine,{})
patched=projectile.edits(engine,prior)
path=engine/'src/xrGame/Level_Bullet_Manager.cpp'
body=patched[path].decode()
header=patched[engine/'src/xrGame/Level_Bullet_Manager.h'].decode()
issuer=body.split('CBulletManager::OXRMP_ManagedDischarge(',1)[1].split('bool CBulletManager::OXRMP_ManagedFirstContact(',1)[0]
for token in ('guest_transaction_current(source,tx)','probe_guest_target(source,actual)','OXRMP_ManagedFirstContactTrial(trial','typeid(*body)!=typeid(CAI_Boar)','in_solid_state()','LL_GetBoneInstance(target->bone).mTransform','test_callback(ray,hit.O,&data)','ObjectHit(&stock_hit,&trial','trial.speed!=0.f','trial.flags.ricochet_was','rechecked->same(*target)','SHit impact(stock_hit.power,direction,nullptr','stock_hit.impulse','oxrmp_next_guest_discharge_serial()','new mp::MutantImpact(*target,impact,serial,tx)'):
    assert token in issuer,token
order=('OXRMP_ManagedFirstContactTrial(trial','test_callback(ray,hit.O,&data)','ObjectHit(&stock_hit,&trial','trial.speed!=0.f','rechecked->same(*target)','new mp::MutantImpact')
assert list(map(issuer.index,order))==sorted(map(issuer.index,order))
for forbidden in ('RegisterEvent(', 'u_EventSend(', 'm_Bullets.emplace', 'm_Events.emplace', 'GE_HIT('):
    assert forbidden not in issuer,forbidden
assert 'friend class oxrmp::managed_projectile_native::GuestDischargeReceiver;' in header
assert 'compare_exchange_weak' in body.split('oxrmp_next_guest_discharge_serial()',1)[1].split('OXRMP_ProtectedFlightReady',1)[0]
trial=body.split('bool CBulletManager::OXRMP_ManagedFirstContactTrial(',1)[1].split('bool CBulletManager::trajectory_check_error',1)[0]
assert 'trajectory_select_pick_time(trial' in trial and 'ObjectSpace.RayQuery(' in trial and 'update_bullet(trial' in trial and 'ObjectHit(' not in trial
seal=(root/'adapters/openxray16/managed_mutant_impact.hpp').read_text()
assert 'friend class ::CBulletManager' in seal and 'transaction_' in seal and 'MutantImpact(const MutantImpact&)=delete' in seal
out=mutant.edits(engine,prior)
base=out[engine/'src/xrGame/ai/monsters/basemonster/base_monster.cpp'].decode()
commit=base.split('CBaseMonster::OXRMP_CommitGuestCondition(',1)[1].split('void CBaseMonster::PHHit',1)[0]
assert commit.index('OXRMP_CommitMutantNoWound')<commit.index('HitSignal(current.health_loss,local,nullptr')<commit.index('PHHit(hit)')<commit.index('OXRMP_ManagedNonlethalObserved')
fx=out[engine/'src/xrGame/ai/monsters/control_animation_base.cpp'].decode()
assert 'OXRMP_ManagedHitFXReady() const' in fx and 'index>=m_anim_storage.size()' in fx and 'rig->ID_FX_Safe(name).valid()' in fx
assert 'anim().OXRMP_ManagedHitFXReady()' in base
physics=out[engine/'src/xrGame/CharacterPhysicsSupport.cpp'].decode()
assert 'm_eType==etBitting' in physics and 'm_eState==esAlive' in physics and 'm_PhysicMovementControl->CharacterExist()' in physics and 'a.impulse==h.impulse' in physics and 'm_sv_hit = H' in physics
print('Actual private terminal stock projectile uses native trajectory/ObjectHit, consumes only exact sealed physics/condition; no ordinary deferred private hit')

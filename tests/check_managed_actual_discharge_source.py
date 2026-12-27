"""Read-only actual source owner transaction, separately gated experimental transport."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
stock=(engine/'src/xrGame/ShootingObject.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'void CShootingObject::FireBullet(', 'random_dir(dir, shot_dir, fire_disp)', 'm_vCurrentShootDir = dir', 'm_vCurrentShootPos = pos', 'm_iCurrentParentID = parent_id', 'm_fPredBulletTime = Device.fTimeGlobal', 'BulletManager().AddBullet(')
weapon=(engine/'src/xrGame/Weapon.cpp').read_text(encoding='utf-8-sig');ordered(weapon,'BOOL CWeapon::CheckForMisfire()', 'Random.randF(0.f, 1.f)', 'GetConditionMisfireProbability()', 'if (rnd < mp)', 'FireEnd()', 'SwitchState(eMisfire)')
pm=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
actual=pm[pm.index('std::optional<ActualStockProjectile> actual_stock_projectile(const CActor& owner'):pm.index('return ActualStockProjectile')]
ordered(actual,'inspect_stock_projectile(owner,base,source,current_accuracy)','stock_pop_ready(base,proof)','stock_shot_clock_ready(at,prior)','GetConditionMisfireProbability()','probability!=0.f','Random.randF(0.f,1.f)','::random_dir(direction,initial,preview->dispersion)','m_magazine.back()','ParentMayHaveAimBullet()','at-prior>=this->m_fTimeToAim','SBullet bullet(', 'false,proof.prior.rounds','bullet.flags.aim_bullet=aimed','stock_pop_ready(base,proof)','stock_shot_clock_ready(at,prior)')
diagnostic=pm[pm.index('inspect_stock_projectile(const CActor& owner'):pm.index('// Called exactly once from a live source transaction')]
for forbidden in ('Random.randF(', 'random_dir(', 'OXRMP_StockTracePop(', 'SetAmmoElapsed('):assert forbidden not in diagnostic
commit=pm[pm.index('bool stock_shot_clock_ready('):pm.index('// StockRuck must prove the current owned bag')]
ordered(commit,'prior==this->m_fPredBulletTime','at==Device.fTimeGlobal','at-prior>=this->fOneShotTime','commit_stock_pop(','stock_shot_clock_ready(at,prior)','OXRMP_StockTracePrepare','OXRMP_StockTracePop','m_vCurrentShootDir=sampled','m_vCurrentShootPos=shot.start_position','m_iCurrentParentID=shot.parent_id','m_fPredBulletTime=at','mirror_stock_pop(base,proof)')
for forbidden in ('AddBullet(', 'FireTrace(', 'FireStart(', 'CheckForMisfire(', 'SwitchState(', 'SetAmmoElapsed('):assert forbidden not in '\n'.join(l.split('//',1)[0] for l in actual.splitlines())
registry=(root/'adapters/openxray16/managed_medkit_registry.inc').read_text();dispatch=registry[registry.index('consume_managed_discharge('):registry.index('void managed_action_frame(')]
ordered(dispatch,'accepted.lease().same_lifetime(lease)','accepted.live(managed_action_now())','managed_action_context()','native_guest_only_party_member(lease)','solved_body_observation(h,lease,binding,admitted)','current_row=','verified_managed_motion_scope','acknowledged_motion','complete_supply_scene(*r)','bag->visit_held_pm','proof_before=bag->capture(exact)','prepare_stock_pm_mirror(*source,*accuracy,exact,owned)','managed_discharge_custody_current(tx)','stock_pm_mirror_current','settle_stock_pm_mirror','execute_guest_discharge','DischargeStatus::denied','cancel_stock_pm_mirror','DischargeStatus::applied','managed_attribution_postcommit_fault','finish_stock_pm_mirror','applied.native_discharge=result.serial','weapon_follows(accepted.request().verb')
caps=registry[registry.index('managed_supply_caps('):registry.index('world_drop_outcome(')]
assert 'managed_combat_ready' in caps and 'managed_attribution_ready(binding,lease)' in caps and 'visit_held_pm' in caps and 'inspect_stock_projectile' in caps
assert 'set_native_guest_combat_host' in registry and 'caps|=na::fire_pm_cap' in registry
assert 'if(!(caps&na::capability(verb)))return denied' in registry and 'caps|=na::flight_pm_cap' in registry
print('MANAGED_ACTUAL_DISCHARGE_SOURCE_OK real stock RNG, exact private owner/step, one native pop and stable receiver/ledger receipt; experimental fire permission requires exact current provider')

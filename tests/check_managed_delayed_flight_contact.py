"""Read-only composition regression for a genuine post-settlement native flight hit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as projectile
import patch_managed_ai_attention as attention
patched=projectile.edits(engine,attention.edits(engine,{}))
body=patched[engine/'src/xrGame/Level_Bullet_Manager.cpp'].decode()
header=patched[engine/'src/xrGame/Level_Bullet_Manager.h'].decode()
assert 'OXRMP_ProtectedDynamicContact(' in body, 'native continuing projectile never attempts a genuine dynamic impact'
contact=body.split('CBulletManager::OXRMP_ProtectedDynamicContact(',1)[1].split('bool CBulletManager::trajectory_check_error',1)[0]
for token in ('probe_guest_flight_contact(', 'OXRMP_StockTerminalMutantImpact(', 'oxrmp_next_guest_discharge_serial()', 'flight.contact_serial=', 'resolve_guest_flight_contact(', 'flight.identity.mark()', 'flight.serial'):
    assert token in contact,token
assert 'RegisterEvent(' not in contact and 'u_EventSend(' not in contact
assert 'OXRMP_ManagedFlightAttributionCurrent(' in header
native=(root/'adapters/openxray16/managed_projectile_native.hpp').read_text()
resolver=(root/'adapters/openxray16/managed_guest_flight_contact.inc').read_text()
for token in ('managed_attribution_begin_flight(', 'apply_flight_condition(', 'managed_attribution_commit_flight(', 'managed_attribution_fault('):
    assert token in resolver,token
assert resolver.index('managed_attribution_begin_flight(')<resolver.index('apply_flight_condition(')<resolver.index('managed_attribution_commit_flight(')
target=(root/'adapters/openxray16/managed_guest_flight_target.inc').read_text()
assert target.index('OXRMP_ManagedFlightAttributionCurrent(')<target.index('enter_native_mutation(')<target.index('OXRMP_CommitGuestCondition(')<target.index('now->entity->set_health(')
assert 'SourceDomain::flight' in target and 'expected.after_health<=0.f' not in target
# Both actual stock terminal paths use one native corpse operation. The
# paid-flight contact reserves first, revalidates the actual source/target,
# and commits the exact sealed native witness with no second source pop.
def ordered(text,*needles):
    at=-1
    for needle in needles: at=text.index(needle,at+1)
ordered(target,'target_stamp(i,*now)','death_preflight(*now)','expected.terminal()&&!death',
    'OXRMP_ManagedFlightAttributionCurrent(source)','enter_native_mutation(','OXRMP_CommitGuestCondition(',
    'if(death)','OXRMP_ManagedFlightAttributionCurrent(source)','complete_native_death(i,*death)',
    'OXRMP_ManagedFlightAttributionCurrent(source)','terminal=std::move(death)')
ordered(resolver,'target_stamp(impact,*now)','managed_attribution_begin_flight(','apply_flight_condition(',
    'plan->terminal()!=death.has_value()','TargetReceiver::Phase::corpse','OXRMP_ManagedFlightAttributionCurrent(stamp)',
    'TargetReceiver::death_receipt(','managed_attribution_commit_flight(')
assert 'observed->body->GetfHealth(),observed->body->g_Alive()' in resolver and 'witnessed?&*witnessed:nullptr' in resolver
for forbidden in ('prepare_stock_pm','settle_stock_pm','finish_stock_pm','GuestDischargeReceipt','managed_discharge_custody_current','u_EventSend(','GE_DIE('):
    assert forbidden not in target+resolver,forbidden
shared=native.split('static bool complete_native_death(',1)[1].split('static std::optional<managed_projectile::MutantCondition> prepare(',1)[0]
ordered(shared,'current(i,Phase::local_dead)','death_world(*local,death,false)','game->alife().on_death(local->entity,nullptr)',
    'current(i,Phase::corpse)','death_observed(*corpse,death)')
witness=native.split('static std::optional<managed_guest_attribution::NativeDeathWitness> death_receipt(',1)[1].split('static std::optional<AttributionStamp> attribution_stamp(',1)[0]
ordered(witness,'current(i,Phase::corpse)','death_observed(*corpse,death)','target_stamp(i,*corpse)','*actual==stamp.target',
    'SourceDomain::flight','OXRMP_ManagedFlightAttributionCurrent(stamp.source)','NativeDeathWitness(')

stock=body.split('CBulletManager::OXRMP_StockTerminalMutantImpact(',1)[1].split('void CBulletManager::OXRMP_ProtectedDynamicContact(',1)[0]
assert stock.index('test_callback(')<stock.index('ObjectHit(')<stock.index('bullet.speed!=0.f')<stock.index('actual=SHit(')
assert 'nullptr,target.bone' in stock and 'RegisterEvent(' not in stock
assert 'GuestTargetProbe' in native and 'guest_flight_target_snapshot(' in native
# ObjectHit is local native work, but the prior comparison-only target
# receipt still must defeat destruction/reuse BEFORE a second raw borrow.
assert 'recheck_guest_flight_contact(' in native, 'later borrowed stock target is not revalidated against its prior native incarnation'
recheck=native.split('recheck_guest_flight_contact(',1)[1].split('class TargetReceiver final',1)[0]
assert recheck.index('expected.destroy_revision!=destroy_revision.load')<recheck.index('Level().Objects.net_Find(expected.target)')<recheck.index('object!=hit.O')<recheck.index('guest_flight_target_snapshot(')
assert 'recheck_guest_flight_contact(*target,hit,point,direction,time,speed)' in contact
segment=body.split('bool CBulletManager::trajectory_check_error',1)[1].split('bool CBulletManager::process_bullet',1)[0]
ordered(segment,'Level().ObjectSpace.RayQuery(storage,RD,nullptr','auto hit=*storage.r_begin()','storage.r_clear();',
    'OXRMP_ProtectedDynamicContact(*flight,hit,','hit.O=nullptr')

ledger=(root/'adapters/openxray16/managed_guest_attribution.hpp').read_text()
assert 'enum class SourceDomain' in ledger and 'domain==x.domain' in ledger
recovery=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
assert 'managed_attribution_begin_flight(' in recovery and 'managed_attribution_commit_flight(' in recovery and 'OXRMP_ManagedFlightAttributionCurrent(' in recovery
commit=recovery.split('std::optional<managed_guest_attribution::Receipt> managed_attribution_commit_flight(',1)[1].split('void managed_attribution_fault(',1)[0]
ordered(commit,'native_death&&after==-1.f&&native_death->matches(source,target)',
    'source.domain==SourceDomain::flight','OXRMP_ManagedFlightAttributionCurrent(source)','ledger().commit(attempt,*context,source,target,after,alive,death)')
assert 'managed_discharge_custody_current' not in commit
fixture=(root/'tests/managed_guest_attribution.cpp').read_text()
assert 'ga::SourceDomain::flight' in fixture and 'paid_flight' in fixture and 'flight_death' in fixture

print('MANAGED_DELAYED_FLIGHT_CONTACT_SOURCE_OK actual paid flight identity, stock dynamic impact, one native durable target transaction')

assert "source.domain!=managed_guest_attribution::SourceDomain::gear" in recovery
assert "source.domain==managed_guest_attribution::SourceDomain::gear" in recovery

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
assert 'expected.after_health<=0.f' in target and 'SourceDomain::flight' in target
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
ledger=(root/'adapters/openxray16/managed_guest_attribution.hpp').read_text()
assert 'enum class SourceDomain' in ledger and 'domain==x.domain' in ledger
recovery=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
assert 'managed_attribution_begin_flight(' in recovery and 'managed_attribution_commit_flight(' in recovery and 'OXRMP_ManagedFlightAttributionCurrent(' in recovery
print('MANAGED_DELAYED_FLIGHT_CONTACT_SOURCE_OK actual paid flight identity, stock dynamic impact, one native durable target transaction')

assert "source.domain!=managed_guest_attribution::SourceDomain::gear" in recovery
assert "source.domain==managed_guest_attribution::SourceDomain::gear" in recovery

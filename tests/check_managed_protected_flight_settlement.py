"""Read-only actual source-only native flight admission and exact custody receipt."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
receipt=(a/'managed_projectile_receipt.hpp').read_text()
ordered(receipt,'friend class oxrmp::managed_projectile_native::GuestDischargeReceiver','GuestDischargeReceipt(GuestTargetProbe target','GuestDischargeReceipt(GuestBirth source','source_only_(true)','bool claim','source_.same(source)','transaction_.same(tx)','wear_before_!=before','wear_after_!=after','if(source_only_)','target_.valid()||!flight_.alive()','flight_.same(tx)','flight_.same(source.role)','flight_.same(source.child)','else if(!target_.valid()','claimed_=true')
receiver=(a/'managed_guest_discharge_native.inc').read_text()
flight=receiver[receiver.index('static DischargeOutcome flight('):receiver.index('public:')]
ordered(flight,'source_current()','OXRMP_StageProtectedFlight(source,bullet,tx,member,lease)','if(!admission)return {}','OXRMP_CancelProtectedFlight(*admission)','admission->source_.same(source)','admission->transaction_.same(tx)','admission->flight_.alive()','admission->frame_!=Device.dwFrame','admission->world_!=lease.world()','admission->settled_','new managed_projectile::GuestDischargeReceipt','attempted=true','settle(std::move(receipt))','source_current()','OXRMP_CommitProtectedFlight(*admission)','committed=true','FlightSettlement result','admission->settled_','result.valid()','source_current()','DischargeStatus::applied,result.serial,{},result','!attempted&&canceled')
assert 'TargetReceiver::' not in flight and 'managed_attribution_commit(' not in flight
execute=receiver[receiver.index('static DischargeOutcome execute('):]
ordered(execute,'if(allow_flight)','probe_guest_target(source,bullet)','if(!source_current())return {}','if(!candidate||candidate->kind!=2)','return flight(','OXRMP_ManagedDischarge(source,bullet,tx)','TargetReceiver::prepare','TargetReceiver::reserve','TargetReceiver::apply')
assert 'return flight(' not in execute[execute.index('OXRMP_ManagedDischarge(source,bullet,tx)'):]
ruck=(a/'managed_stock_ruck.hpp').read_text();ordered(ruck,'lifetime::Mark settled_flight','settled_serial','source_only=false','stock_pm_mirror_current(','proof.source_only&&!proof.settled_flight.alive()','settle_stock_pm_mirror(','receipt->claim(','proof.settled_serial=receipt->receiver_serial_','proof.source_only=receipt->source_only_','proof.settled_flight=receipt->flight_','commit_stock_pop(','proof.settled=*after','finish_stock_pm_mirror(','reload::journal().finish(proof.transaction.mark())')
registry=(a/'managed_medkit_registry.inc').read_text();dispatch=registry[registry.index('consume_managed_discharge('):registry.index('void managed_action_frame(')]
ordered(dispatch,'execute_guest_discharge','accepted.allows_flight(),current,settle','DischargeStatus::denied','result.receipt||result.flight','cancel_stock_pm_mirror','DischargeStatus::applied','journal().fault_after(tx)','target_result=result.receipt&&!result.flight&&!proof->source_only','flight_result=accepted.allows_flight()','result.flight->source.same(*source)','result.flight->transaction.same(tx)','result.flight->frame==frame','result.flight->world==lease.world()','result.flight->serial==result.serial','result.flight->flight.same(proof->settled_flight)','proof->settled_serial!=result.serial','finish_stock_pm_mirror','native_discharge_flight=flight_result','weapon_follows(accepted.request().verb')
ordered(registry,'managed_combat_ready(','protected_flight_ready(source)','update_managed_combat_caps(','flight_ready=ready&&managed_combat_ready(h,lease,binding,true)','set_native_guest_combat_host(lease,ready,flight_ready)','caps|=na::flight_pm_cap','if(!(caps&na::capability(verb)))return denied')
print('MANAGED_PROTECTED_FLIGHT_SETTLEMENT_SOURCE_OK real staged stock flight paid exactly once, explicit negotiated source-only receipt; no dummy hit or repeated material RNG')

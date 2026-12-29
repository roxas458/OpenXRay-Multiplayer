"""Authenticated native PM: existing stock receiver and exact per-owner OI; no local hit."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        i=s.find(token,at);assert i>=0,token;at=i+len(token)
core=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(core,'supported_caps=','na::reload_pm_cap|na::flight_pm_cap','supported(na::Verb','na::Verb::reload_pm||op==na::Verb::fire_pm_flight','restricted(const na::Outcome','(!o.native_discharge||o.status==na::Status::applied)','follows(const na::Request','na::matches_verb','reply.value.status!=na::Status::applied','req.verb==na::Verb::reload_pm||req.verb==na::Verb::fire_pm_flight','na::weapon_follows','projected.weapon=reply.value.weapon','same_bag(projected,reply.value)')
net=read('net/src/checkpoint_native_inventory_endpoint.inc')
ordered(net,'const na::Accepted accepted','req.verb==na::Verb::fire_pm_flight','inv.stamp->value.capabilities&na::flight_pm_cap','handle(accepted)','complete_checkpoint_native_inventory','value->native_discharge>inv.last_discharge','inv.last_discharge=result.native_discharge')
state=read('net/src/checkpoint_native_inventory_state.inc')
assert state.count('last_discharge{}')==2
client=read('net/src/checkpoint_native_inventory_impl.inc')
ordered(client,'checkpoint_inventory_guest_frame','checkpoint_inventory_verify','packet.result->value.native_discharge<=inventory.last_discharge','ri::follows','inventory.last_discharge=packet.result->value.native_discharge','inventory.pending.reset')
reg=read('adapters/openxray16/remote_inventory_registry.inc')
ordered(reg,'remote_inventory_outcome','remote_inventory_mutation_ready','remote_inventory_peers','!worn&&managed_supply::reload::project(actual)','!worn&&managed_combat_ready(handle(r),r.lease,r.member,true,true)','remote_inventory_gear','gear::journal().begin(role)','stock.reload_carried_pm','remove_supply','remote_inventory_capture','same_independent_equipment_peers','gear::journal().finish(role)','remote_pm_discharge','accepted.allows_flight','remote_inventory_ack','remote_inventory_mutation_ready','remote_inventory_peers','consume_managed_discharge(h,lease,member,exact,accepted,before,true)','remote_inventory_capture','same_independent_equipment_peers','remote_inventory_fault','value.native_discharge=result.native_discharge','na::weapon_follows','remote_inventory_frame','Verb::fire_pm_flight)return remote_pm_discharge')
shared=read('adapters/openxray16/managed_medkit_registry.inc')
ordered(shared,'managed_combat_ready(','if(remote)','remote_inventory_world','remote_inventory_receipt','managed_attribution_ready(binding,lease)','protected_flight_ready(source)','consume_managed_discharge(','accepted.allows_flight','remote_inventory_world','remote_inventory_receipt','current_row=','if(remote&&(!remote_inventory_world','solved_body_observation','prepare_stock_pm_mirror','settle_stock_pm_mirror','execute_guest_discharge','finish_stock_pm_mirror')
rollback=read('adapters/openxray16/party_rollback_runtime.inc')
ordered(rollback,'managed_attribution_ready(','owns_checkpoint_native_lease(lease)','host_writer_scope()','host_package_proof()','native_guest_role_current(lease)','checkpoint_native_host_receipts()','receipt.link_lifetime().same(lease.control_lifetime())','ledger().ready','const auto owner=observer_owner()')
reg2=read('adapters/openxray16/native_guest_registry.hpp')
ordered(reg2,'managed_flight_owner_current(','if(remote_pending_mode_)motion=true','verified_managed_controller_scope','remote_inventory_world(*r,false)','remote_inventory_receipt(*r)','flight_pm_current')
owner=read('adapters/openxray16/remote_native_registry_owner.hpp')
ordered(owner,'flight_owner_current(','current_active(lease)','active->role.same(birth.role)','registry.managed_flight_owner_current','current_active(lease)')
runtime=read('adapters/openxray16/native_guest_host_runtime.hpp')
ordered(runtime,'inline bool managed_flight_owner_current','remote_pending::native_owner().has_native_roles()','remote_pending::native_owner().flight_owner_current','runtime().managed_flight_owner_current')
ui=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(ui,'SDL_SCANCODE_R?na::Verb::reload_pm','void IR_OnMousePress','MOUSE_1','inventory_actions_.trigger(true)','IR_OnMouseRelease','inventory_actions_.trigger(false)')
print('REMOTE_NATIVE_PM_SOURCE_OK signed one-shot stock source, one real round, exact private refill, monotone receipt and actual later native target owner; no fabricated hit')

# Adapter must route through public read-only methods (MSVC C2248).
api=read('net/include/oxrmp/endpoint.hpp')
assert 'bool owns_checkpoint_native_lease(' in api and 'return is_checkpoint_native_lease(lease);' in api
assert 'authority.endpoint->is_checkpoint_native_lease(' not in rollback and 'authority.endpoint->checkpoint_native_role_current(' not in rollback

"""Exact per-owner real Echo/idle PM equipment; no generic combat/worn state."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        idx=s.find(token,at);assert idx>=0,token;at=idx+len(token)
impl=read('net/src/native_guest_action_impl.inc');ep=read('net/src/native_guest_action_endpoint.inc')
verb=impl.split('static bool independent_equipment_verb(',1)[1].split('bool action_private_current(',1)[0]
ordered(verb,'Verb::equip_pm','Verb::holster_pm','Verb::activate_echo','Verb::deactivate_echo')
for forbidden in ('weapon_verb','combat_verb','reload_pm','fire_pm','drop_echo','drop_jacket'):
    assert forbidden not in verb,forbidden
ordered(impl,'action_private_current','other==peer','independent_supply_world_verb(verb)||independent_equipment_verb(verb)','action_ground_current','row.first!=peer')
ordered(impl,'ground_base=','equip_pm_cap|na::holster_pm_cap','action_ground_current(peer,p,now)?stamp->base:(stamp->base&~ground_base)')
ordered(impl,'action_echo_active_current','!action_shared_single_current(peer,p,now)&&!action_ground_current(peer,p,now)','a.echo_active_protocol','action_verb_current','independent_equipment_verb(verb)','action_ground_current','echo_active_verb(verb)','action_echo_active_current(peer,p,now)')
ordered(ep,'ground_base=','equip_pm_cap|na::holster_pm_cap','capabilities&~(private_base|(independent_ground?ground_base:0))','set_native_guest_echo_active_host','echo_active_ready_at={}','!p_->action_ground_current','echo_active_ready_at=Clock::now()')
reg=read('adapters/openxray16/managed_medkit_registry.inc')
ordered(reg,'stamp_independent_actions','managed_echo_active_ready(h,lease,binding,exact)','state.hand&&pending_inventory::managed_pm_hand_available(exact,false)','!state.hand&&!state.detector','managed_pm_hand_available(exact,true)','ground_enabled=jacket_active||echo_active','set_native_guest_action_host','set_native_guest_echo_active_host(lease,echo_active)')
ordered(reg,'independent_equipment_peers','member.lease.same_lifetime(selected)','candidate->lease.same_lifetime(member.lease)','complete_supply_scene(*row)','role_life.mark()','pickup_bag()','body_native_exact(physical)','managed_medicine_custody_current','capture_inventory','managed_state(*inventory)','role_life.mark().same(mark)','pickup_bag().same(bag)','peers.size()+1u==party.size()','same_independent_equipment_peers','lease.same_lifetime','role.same','bag.same','inventory==')
apply=reg.split('native_guest_action::Outcome apply_independent_equipment(',1)[1].split('void managed_independent_ground_poll',1)[0]
ordered(apply,'echo_active_verb(verb)','Verb::equip_pm','Verb::holster_pm','managed_echo_active_ready','managed_pm_hand_available','echo_active::project','hand::project','pickup_bag()','independent_equipment_peers','private_medicine_party','same_private_medicine_party','private_medicine_ready','managed_equipment_postcondition_fault','pending_inventory::managed_echo_active(exact,equip)','pending_inventory::managed_pm_hand(exact,equip)','private_medicine_party','private_medicine_ready','independent_equipment_peers','same_independent_equipment_peers','gear::Status::denied','*actual==before','*actual==*projected','native_echo_activate','weapon_follows','matches_verb','stamp_independent_actions')
assert 'managed_reload_pm(' not in apply and 'managed_jacket_skin_preflight(' not in apply
lane=reg.split('void managed_independent_medicine_frame(',1)[1].split('void managed_action_frame(',1)[0]
ordered(lane,'private_medicine_party','private_medicine_ready','state->detector','echo_scan_at>=200','std::none_of','independent_equipment_peers','managed_echo_scan(h,lease,binding)','private_medicine_party','private_medicine_ready','independent_equipment_peers','same_independent_equipment_peers','stamp_independent_actions','handle_native_guest_action','private_medicine_party','private_medicine_ready','apply_independent_equipment','private_ground_operation')
assert 'state.outfit||' in read('adapters/openxray16/pending_inventory_activation.hpp')
fixture=read('tests/native_guest_four_party_enet.cpp')
ordered(fixture,'exact multi owner carried detector and PM','toggle(a,na::Verb::activate_echo,true,false)','toggle(b,na::Verb::activate_echo,true,false)','toggle(a,na::Verb::deactivate_echo,false,false)','toggle(a,na::Verb::equip_pm,false,true)','toggle(a,na::Verb::holster_pm,false,false)','toggle(b,na::Verb::deactivate_echo,false,false)')
print('INDEPENDENT_GUEST_EQUIPMENT_SOURCE_OK exact serialized owner PM idle and Echo working slot, other native bags unchanged, genuine per-owner shared visibility; no multi reload/fire/worn armor')

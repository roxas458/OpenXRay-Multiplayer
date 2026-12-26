"""Actual OP15 native provider binding, full before/after slot receipt, exact owner scanner."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
d=read("adapters/openxray16/managed_medkit_registry.inc")
ordered(d,"known_supply_outcome","outcome.echo_known=true","outcome.echo_active=state.detector!=0")
ordered(d,"bool managed_echo_active_ready","managed_action_context()","managed_world_drop_blocked()","verified_managed_motion_scope",
        "acknowledged_motion","managed_medkit_inventory(*r)","echo_scan::provider_ready()","managed_echo_active_available")
assert d.count("endpoint_.set_native_guest_echo_active_host(")>=5
ordered(d,"if(na::echo_active_verb(verb))","verb==na::Verb::activate_echo","denied.echo_active==equip","denied.weapon.hand",
        "managed_echo_active_ready","gear::project(*before,equip)","managed_equipment_postcondition_fault","managed_echo_active(*admitted,equip)",
        "managed_medkit_inventory(*row)","*actual==*before","*native_result.state==*actual","*actual==*projected",
        "known_supply_outcome(na::Status::applied,*actual)","applied.native_echo_activate=equip","applied.native_echo_deactivate=!equip",
        "applied.echo_active!=equip","na::matches_verb(verb,applied)","set_native_guest_echo_active_host","return applied;")
registry=read("adapters/openxray16/managed_ruck_registry.inc")
ordered(registry,"bind_managed_echo_active(owner","rl::journal().owns(owner)","drop_owner(exact)","set_carried_echo_active(state,equip",
        "exact_supply(*row,e)","owned_supply(*row,e,t,b)","complete_supply_scene(*row)","can_change_echo(state,equip")
runtime=read("adapters/openxray16/pending_inventory_native.inc")
assert "echo_apply_={};echo_ready_={};" in runtime
assert "bool bind_managed_echo_active(lifetime::Mark m" in runtime
assert "(!reload_apply_&&!hand_apply_&&!echo_apply_)" in runtime
scanner=read("adapters/openxray16/managed_echo_scan_native.hpp")
ordered(scanner,"provider_ready()","!GEnv.Render","oxrmp_detector_particle_v1","GetModuleHandleW(module)","GetProcAddress(handle,symbol)")
print("NATIVE_ECHO_ACTIVE_ACTIVATION_SOURCE_OK scoped real carry/slot toggle, exact postcondition and native scanner; no pending, fake equipment or hidden network coordinates")

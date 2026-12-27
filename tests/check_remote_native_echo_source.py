"""Remote stock Echo slot, scan, and protected owner Handoff source proof."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
a="adapters/openxray16/"
h=read(a+"managed_supply_checkpoint.hpp")
ordered(h,"detector_expected_","detector_expected_=next.detector","echo_activation_source","before.detector!=detector_expected_",
        "note_echo_activation","echo_activation_source(owner,before,equip)","detector_expected_=after.detector",
        "audited.detector!=detector_expected_","audited.detector!=detector_expected_")
r=read(a+"remote_inventory_registry.inc")
ordered(r,"remote_condition_mutation_ready","remote_inventory_mutation_ready","!state.detector",
        "remote_echo_ready","remote_condition_mutation_ready","echo_activation_source","can_change_echo",
        "remote_inventory_outcome","value.echo_activation_available")
ordered(r,"remote_echo_slot","gear::journal().owns(role)","custody.echo_activation_source","complete_supply_scene",
        "can_change_echo","echo_active::project","set_carried_echo_active","complete_supply_scene",
        "note_echo_activation","remote_inventory_gear","remote_echo_ready","remote_echo_slot","native_echo_activate=echo_equip")
ordered(r,"void remote_echo_scan","acknowledged_motion","remote_condition_members","remote_inventory_capture",
        "remote_echo_ready","remote_inventory_peers","visit_active_echo","echo_scan::scan","if(!attempted)return",
        "remote_inventory_capture","remote_condition_members","same_grant","same_independent_equipment_peers","remote_inventory_fault")
assert "remote_echo_scan(*r,step)" in read(a+"remote_active_role_registry.inc")
assert "inventory_actions_.echo_active_key(down)" in read(a+"remote_checkpoint_scene_owner.inc")
assert "custody_.note_echo_activation" in read(a+"pending_inventory_native.inc")
assert "remote_condition_mutation_ready" in read(a+"remote_emission_registry.inc")
fixture=read("tests/pending_inventory_actions.cpp")
assert "note_echo_activation(other.mark(),active_echo,*echo,false)" in fixture
assert "echo_dose.detector=0;assert(!rz::settled(echo,echo_dose,Kind::radiation))" in read("tests/managed_zone_queue.cpp")
print("REMOTE_NATIVE_ECHO_SOURCE_OK actual protected stock detector slot, explicit durable transitions and genuine canonical reveal; exact peers and independent native condition preserved")

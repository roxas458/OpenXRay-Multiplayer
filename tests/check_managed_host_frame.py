"""Actual Registry/Runtime managed host bootstrap wiring; no fake role grant."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
runtime=(root/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
pending=(root/'adapters/openxray16/pending_resident_actor.hpp').read_text()
start=frame[frame.index('bool begin_managed('):frame.index('bool frame_managed(')]
assert start.index('claim_managed(')<start.index('managed_hooks_.begin(')<start.index('activate_body(role)')<start.index('controller.open(')<start.index('controller.drive(')
assert 'ManagedEvidence(scope,role,*controller,owner_current,witness,{})' in start
active=frame[frame.index('bool frame_managed('):frame.index('bool close_managed_participant(')]
assert active.index('controller.observe(')<active.index('observe_body()')<active.index('actor->apply(')<active.index('managed_hooks_.feedback(')<active.index('publish_guest_actor(')<active.index('controller.drive(')
assert 'advanced!=bool(solved)' in active and 'actual->step!=solved->step' in active and 'still!=current_step' in active
assert 'publish_native_guest_role(' not in frame # no actual dynamic role proof yet
assert 'if(auto* r=find(h);r&&r->managed)return frame_managed(h,lease,binding);' in registry
assert registry.index('if(auto* r=find(h);r&&r->managed)return frame_managed')<registry.index('const auto seed=pose_(lease);',registry.index('bool refresh_prepared('))
close=frame[frame.index('bool close_managed_participant('):]
assert close.index('disable_native_guest_role_host(')<close.index('managed_hooks_.retire(')<close.index('role_life.retire()')<close.index('participant->close()')<close.index('controller.retire_after_detach()')<close.index('native::release(')
assert runtime.index('registry->has_managed_role()')<runtime.index('fresh_.same_sample(')
assert 'OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE' in runtime
held=pending[pending.index('if(managed_.held(*lease)){\n                        // Arm'):]
assert held.index('observer_stop_control(*lease)')<held.index('Result::denied')<held.index('b.drive(')
print('actual managed native frame bootstrap: exclusive old-authority handoff, zero input, real solved host readback and inverse, no gameplay grant')
